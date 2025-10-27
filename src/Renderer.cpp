#include "Renderer.h"
#include "PhaseEngine.h"
#include "IterativeEngine.h"
#include "curves/TrochoideCurve.h"
#include "curves/RosePolarCurve.h"
#include "curves/SuperformulaCurve.h"
#include "curves/HarmonicXYCurve.h"
#include <algorithm>
#include <iterator>

namespace {

EngineFamily RequiredFamilyForEquation(EquationId equation) {
    switch (equation) {
        case EquationId::CLIFFORD_ATTRACTOR:
        case EquationId::TINKERBELL_MAP:
            return EngineFamily::ITERATIVE;
        case EquationId::TROCHOIDE:
        case EquationId::ROSE_POLAR:
        case EquationId::SUPERFORMULA:
        case EquationId::HARMONIC_XY:
        default:
            return EngineFamily::PHASE;
    }
}

IterativeAlgorithm EquationToIterativeAlgorithm(EquationId equation) {
    switch (equation) {
        case EquationId::TINKERBELL_MAP:
            return IterativeAlgorithm::TINKERBELL;
        case EquationId::CLIFFORD_ATTRACTOR:
        default:
            return IterativeAlgorithm::CLIFFORD;
    }
}

EquationId CurveToEquationId(CurveType curve) {
    switch (curve) {
        case CurveType::ROSE_POLAR:
            return EquationId::ROSE_POLAR;
        case CurveType::SUPERFORMULA:
            return EquationId::SUPERFORMULA;
        case CurveType::HARMONIC_XY:
            return EquationId::HARMONIC_XY;
        case CurveType::TROCHOIDE:
        default:
            return EquationId::TROCHOIDE;
    }
}

} // namespace

void Renderer::Prepare(float sample_rate, size_t block_size) {
    sample_rate_ = sample_rate;
    block_size_ = block_size;

    target_params_ = {};
    smoothed_params_ = {};
    buffer_control_.active_buffer_idx.store(0, std::memory_order_relaxed);
    buffer_control_.sequence_num.store(0, std::memory_order_relaxed);
    params_initialized_ = false;
    for (auto& buffer : ping_pong_buffers_) {
        std::fill(std::begin(buffer.x), std::end(buffer.x), 0.0f);
        std::fill(std::begin(buffer.y), std::end(buffer.y), 0.0f);
    }

    current_engine_.reset();
    current_engine_family_ = EngineFamily::NONE;
    SetEquation(current_equation_);
}

void Renderer::SmoothParameters() {
    // A simple smoothing factor, can be made more sophisticated later.
    constexpr float kDefaultSmoothCoeff = 0.001f; 
    for (int i = 0; i < 16; ++i) {
        smoothed_params_.p[i] += (target_params_.p[i] - smoothed_params_.p[i]) * kDefaultSmoothCoeff;
    }
}

void Renderer::RenderBlock() {
    // This is the main entry point from the non-RT loop.
    
    // 1. Smooth parameters
    SmoothParameters();
    
    // 2. Render the block
    int inactive_idx = 1 - buffer_control_.active_buffer_idx.load(std::memory_order_relaxed);
    
    AudioBuffer& buffer_to_render = ping_pong_buffers_[inactive_idx];

    if (current_engine_) {
        // Pass the renderer's smoothed parameters to the engine.
        current_engine_->SetParameters(smoothed_params_);
        current_engine_->Process(buffer_to_render.x, buffer_to_render.y, block_size_);
    } else {
        // Fallback to silence if no engine is loaded
        for(size_t i = 0; i < block_size_; ++i) {
             buffer_to_render.x[i] = 0.0f;
             buffer_to_render.y[i] = 0.0f;
        }
    }
    
    // 3. Publish the newly rendered buffer.
    uint32_t current_seq = buffer_control_.sequence_num.load(std::memory_order_relaxed);
    buffer_control_.sequence_num.store(current_seq + 1, std::memory_order_relaxed);
    buffer_control_.active_buffer_idx.store(inactive_idx, std::memory_order_release);
}

const AudioBuffer* Renderer::GetNextAudioBlock() {
    // This is called from the high-priority audio callback.
    return &ping_pong_buffers_[buffer_control_.active_buffer_idx.load(std::memory_order_acquire)];
}

void Renderer::SetTargetParameters(const ParameterSnapshot& targets) {
    // This is called from the main loop to provide the latest raw hardware values.
    target_params_ = targets;
    if (!params_initialized_) {
        smoothed_params_ = target_params_;
        params_initialized_ = true;
    }
}

void Renderer::SetCurve(CurveType type) {
    SetEquation(CurveToEquationId(type));
}

void Renderer::SetEquation(EquationId equation) {
    current_equation_ = equation;
    EnsureEngineForEquation(equation);
}

void Renderer::SetSPIMode(SpiVisualizationMode mode) { // Use new name
    spi_mode_ = mode;
}

PhysicsPoint Renderer::GetSPIPoint() {
    if (spi_mode_ == SpiVisualizationMode::VISUAL_TAP) { // Use new name
        if (current_engine_) {
            switch (current_engine_family_) {
                case EngineFamily::PHASE: {
                    PhaseEngine* engine = static_cast<PhaseEngine*>(current_engine_.get());
                    return engine->ProcessVisualSample();
                }
                case EngineFamily::ITERATIVE: {
                    IterativeEngine* engine = static_cast<IterativeEngine*>(current_engine_.get());
                    return engine->ProcessVisualSample();
                }
                default:
                    break;
            }
        }
    } else { // DAC_TAP
        // Return the last sample from the currently active audio buffer.
        const AudioBuffer* active_buffer =
            &ping_pong_buffers_[buffer_control_.active_buffer_idx.load(std::memory_order_acquire)];
        return {active_buffer->x[block_size_ - 1], active_buffer->y[block_size_ - 1]};
    }
    return {0.f, 0.f}; // Default case
}

void Renderer::EnsureEngineForEquation(EquationId equation) {
    EngineFamily required_family = RequiredFamilyForEquation(equation);
    if (required_family != current_engine_family_ || !current_engine_) {
        switch (required_family) {
            case EngineFamily::PHASE: {
                auto engine = std::make_unique<PhaseEngine>();
                engine->Prepare(sample_rate_);
                current_engine_ = std::move(engine);
                current_engine_family_ = EngineFamily::PHASE;
                break;
            }
            case EngineFamily::ITERATIVE: {
                auto engine = std::make_unique<IterativeEngine>();
                engine->Prepare(sample_rate_);
                current_engine_ = std::move(engine);
                current_engine_family_ = EngineFamily::ITERATIVE;
                break;
            }
            default:
                current_engine_.reset();
                current_engine_family_ = EngineFamily::NONE;
                break;
        }
    }

    if (!current_engine_) {
        return;
    }

    switch (current_engine_family_) {
        case EngineFamily::PHASE:
            ConfigurePhaseEquation(equation);
            break;
        case EngineFamily::ITERATIVE: {
            auto* engine = static_cast<IterativeEngine*>(current_engine_.get());
            engine->SelectAlgorithm(EquationToIterativeAlgorithm(equation));
            break;
        }
        default:
            break;
    }
}

void Renderer::ConfigurePhaseEquation(EquationId equation) {
    if (!current_engine_) {
        return;
    }
    auto* engine = static_cast<PhaseEngine*>(current_engine_.get());
    switch (equation) {
        case EquationId::ROSE_POLAR:
            engine->SetCurve(std::make_unique<RosePolarCurve>());
            break;
        case EquationId::SUPERFORMULA:
            engine->SetCurve(std::make_unique<SuperformulaCurve>());
            break;
        case EquationId::HARMONIC_XY:
            engine->SetCurve(std::make_unique<HarmonicXYCurve>());
            break;
        case EquationId::CLIFFORD_ATTRACTOR:
        case EquationId::TINKERBELL_MAP:
        case EquationId::TROCHOIDE:
        default:
            engine->SetCurve(std::make_unique<TrochoideCurve>());
            break;
    }
}
