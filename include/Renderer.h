 #pragma once

#include "AudioBuffer.h"
#include "ParameterSnapshot.h"
#include "IGenerator2D.h"
#include "EquationId.h"
#include <atomic>
#include <memory>
#include "curves/ICurve.h"
#include "curves/TrochoideCurve.h"
#include "curves/RosePolarCurve.h"
#include "curves/SuperformulaCurve.h"
#include "curves/HarmonicXYCurve.h"

enum class CurveType {
    TROCHOIDE,
    ROSE_POLAR,
    SUPERFORMULA,
    HARMONIC_XY
};

enum class SpiVisualizationMode { // Renamed from SPIMode
    VISUAL_TAP,
    DAC_TAP
};

class Renderer {
public:
    Renderer() = default;
    ~Renderer() = default;

    void Prepare(float sample_rate, size_t block_size);
    void RenderBlock();
    const AudioBuffer* GetNextAudioBlock();
    void SetTargetParameters(const ParameterSnapshot& targets);
    void SetCurve(CurveType type);
    void SetEquation(EquationId equation);
    void SetSPIMode(SpiVisualizationMode mode); // Use new name
    PhysicsPoint GetSPIPoint();

private:
    void SmoothParameters(); // New private method
    void EnsureEngineForEquation(EquationId equation);
    void ConfigurePhaseEquation(EquationId equation);

    AudioBuffer ping_pong_buffers_[2];
    AudioBufferControl buffer_control_;

    ParameterSnapshot target_params_;
    ParameterSnapshot smoothed_params_;

    std::unique_ptr<IGenerator2D> current_engine_;
    SpiVisualizationMode spi_mode_ = SpiVisualizationMode::VISUAL_TAP; // Use new name
    EngineFamily current_engine_family_ = EngineFamily::NONE;
    EquationId current_equation_ = EquationId::TROCHOIDE;
    
    float sample_rate_;
    size_t block_size_;
    bool params_initialized_ = false;
};
