#include "DaisyDuino.h"
#include <SPI.h>
#include <cmath>

// System configuration (centralized)
#include "Config.h"
#include "shared_protocol.h"
#include "Renderer.h" // New core component

// Controller includes
#include "EncoderController.h"
#include "InputController.h"

// ============================================================================
// NEW RT-SAFE ARCHITECTURE GLOBALS
// ============================================================================
static Renderer renderer;

// Keep controllers global as they represent hardware state
EncoderController encoder_engine;      // Equation selector (D24/D25)
InputController input_controller;

// SPI state
static unsigned long last_spi_send_time = 0;
static SpiVisualizationMode spi_mode = SpiVisualizationMode::VISUAL_TAP;

// Button debounce state
static unsigned long button_last_press_time = 0;
static bool button_last_state = HIGH;
static bool button_debounced_state = HIGH;
static const unsigned long DEBOUNCE_DELAY_MS = 50;

static EquationId EquationFromIndex(uint8_t index) {
    switch (index) {
        case 1:  return EquationId::ROSE_POLAR;
        case 2:  return EquationId::SUPERFORMULA;
        case 3:  return EquationId::HARMONIC_XY;
        case 4:  return EquationId::CLIFFORD_ATTRACTOR;
        case 5:  return EquationId::TINKERBELL_MAP;
        case 0:
        default: return EquationId::TROCHOIDE;
    }
}

// ============================================================================
// AUDIO CALLBACK (96 kHz, Zero-Work ISR)
// ============================================================================
void AudioCallback(float **in, float **out, size_t size) {
    // This ISR's only job is to copy a finished block of audio to the DAC.
    // All DSP calculation happens in the non-real-time main loop.
    const AudioBuffer* buffer = renderer.GetNextAudioBlock();
    for (size_t i = 0; i < size; i++) {
        out[0][i] = buffer->x[i];
        out[1][i] = buffer->y[i];
    }
}

// ============================================================================
// SETUP
// ============================================================================

void setup() {
    // Initialize Daisy hardware with audio enabled at 96 kHz
    DAISY.init(DAISY_SEED, AUDIO_SR_96K);
    
    // CRITICAL: Check that hardware block size matches firmware block size.
    if (DAISY.AudioBlockSize() != kAudioBlockSize) {
        // This is a fatal configuration error.
        while(1) {}
    }

    // Enable DWT cycle counter for performance monitoring
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;

    // Prepare the new Renderer
    renderer.Prepare(DAISY.AudioSampleRate(), DAISY.AudioBlockSize());
    
    // CRITICAL: Force 12-bit ADC resolution
    analogReadResolution(12);
    
    // Initialize hardware controllers
    encoder_engine.Init(ENCODER_1_PIN_A, ENCODER_1_PIN_B, 6); // 6 equations
    renderer.SetEquation(EquationFromIndex(encoder_engine.GetCurrentEngine()));
    input_controller.Init();
    
    pinMode(MODE_SWITCH_BUTTON, INPUT_PULLUP);
    SPI.begin();
    
    // CRITICAL: Pre-render initial buffer before starting audio callback
    // This prevents race condition where AudioCallback reads uninitialized buffers
    ParameterSnapshot initial_targets{};
    for(int i = 0; i < 8; ++i) {
        initial_targets.p[i] = input_controller.GetParameter(i);
    }
    renderer.SetTargetParameters(initial_targets);
    renderer.RenderBlock(); // Pre-render first buffer with initial parameters
    
    // Start audio processing (now safe - buffers are initialized)
    DAISY.begin(AudioCallback);
}

// ============================================================================
// MAIN LOOP ("RENDER THREAD")
// ============================================================================

void loop() {
    // Performance monitoring start
    uint32_t start_cycles = DWT->CYCCNT;

    // 1. Process Hardware Inputs
    encoder_engine.Process();
    input_controller.Process();

    // Handle SPI mode switch button (non-blocking debounce)
    bool current_button_state = digitalRead(MODE_SWITCH_BUTTON);
    unsigned long current_time = millis();

    // Detect button state change
    if (current_button_state != button_last_state) {
        button_last_press_time = current_time;
        button_last_state = current_button_state;
    }

    // Check if button state is stable
    if ((current_time - button_last_press_time) > DEBOUNCE_DELAY_MS) {
        if (current_button_state == LOW && button_debounced_state == HIGH) {
            // Button just pressed (transition from HIGH to LOW)
            spi_mode = (spi_mode == SpiVisualizationMode::VISUAL_TAP) 
                       ? SpiVisualizationMode::DAC_TAP 
                       : SpiVisualizationMode::VISUAL_TAP;
            renderer.SetSPIMode(spi_mode);
        }
        button_debounced_state = current_button_state;
    }

    // 2. Update State from Inputs
    if (encoder_engine.HasChanged()) {
        renderer.SetEquation(EquationFromIndex(encoder_engine.GetCurrentEngine()));
    }
    
    // 3. Populate the Target Parameter Snapshot from hardware
    ParameterSnapshot targets{};
    for(int i = 0; i < 8; ++i) { // Simple 1-to-1 mapping for now
        targets.p[i] = input_controller.GetParameter(i);
    }
    renderer.SetTargetParameters(targets);

    // 4. Render the next audio block
    renderer.RenderBlock();

    // 5. Handle SPI Visualization Output
    if (micros() - last_spi_send_time >= SPI_SEND_INTERVAL_US) {
        last_spi_send_time = micros();

        PhysicsPoint point = renderer.GetSPIPoint();

        // Map normalized coordinates [-1.0, 1.0] to screen coordinates
        float normalized_x = (point.x + 1.0f) / 2.0f;
        float normalized_y = (point.y + 1.0f) / 2.0f;
        
        // Clamp to prevent overflow
        if (normalized_x < 0.0f) normalized_x = 0.0f;
        if (normalized_x > 1.0f) normalized_x = 1.0f;
        if (normalized_y < 0.0f) normalized_y = 0.0f;
        if (normalized_y > 1.0f) normalized_y = 1.0f;

        // Build and send packet
        PlotterPacket packet;
        packet.x = SCREEN_MIN + (uint16_t)(normalized_x * (SCREEN_MAX - SCREEN_MIN));
        packet.y = SCREEN_MIN + (uint16_t)(normalized_y * (SCREEN_MAX - SCREEN_MIN));

        SPISettings spi_settings(SPI_CLOCK_SPEED, MSBFIRST, SPI_MODE0);
        SPI.beginTransaction(spi_settings);
        digitalWrite(CS_PIN, LOW);
        SPI.transfer((uint8_t*)&packet, sizeof(packet));
        digitalWrite(CS_PIN, HIGH);
        SPI.endTransaction();
    }

    // 6. Calculate and report performance
    uint32_t end_cycles = DWT->CYCCNT;
    uint32_t render_cycles = end_cycles - start_cycles;
    // ... (performance reporting logic can be added here) ...

    // 7. Handle other non-RT tasks (e.g., SPI for visualization)
    // ...

    // Small delay to yield time to other low-priority tasks if any.
    delay(1); 
}
