#include "harmonia/audio/fluidsynth_engine.hpp"

#include <fluidsynth.h>

#include <cmath>
#include <pthread.h>
#include <sched.h>

namespace harmonia::audio {

namespace {

const char* driver_mode_to_str(AudioDriverMode mode) noexcept {
    switch (mode) {
        case AudioDriverMode::Alsa:
            return "alsa";
        case AudioDriverMode::PulseAudio:
            return "pulseaudio";
        case AudioDriverMode::PipeWire:
            return "pipewire";
        case AudioDriverMode::File:
            return "file";
        case AudioDriverMode::Headless:
        default:
            return nullptr;
    }
}

} // namespace

FluidSynthEngine::~FluidSynthEngine() {
    shutdown();
}

bool FluidSynthEngine::init(const AudioEngineConfig& config) {
    shutdown();

    if (config.sample_rate <= 0.0 || config.period_size <= 0 || config.periods <= 0 || config.polyphony < 1) {
        return false;
    }

    settings_ = new_fluid_settings();
    if (settings_ == nullptr) {
        return false;
    }

    fluid_settings_setnum(settings_, "synth.sample-rate", config.sample_rate);
    fluid_settings_setint(settings_, "synth.polyphony", config.polyphony);
    fluid_settings_setint(settings_, "audio.period-size", config.period_size);
    fluid_settings_setint(settings_, "audio.periods", config.periods);

    const char* drv_str = driver_mode_to_str(config.driver);
    if (drv_str != nullptr) {
        fluid_settings_setstr(settings_, "audio.driver", drv_str);
        if (config.driver == AudioDriverMode::File && !config.wav_output_path.empty()) {
            fluid_settings_setstr(settings_, "audio.file.name", config.wav_output_path.c_str());
            fluid_settings_setstr(settings_, "audio.file.type", "wav");
        }
    }

    synth_ = new_fluid_synth(settings_);
    if (synth_ == nullptr) {
        shutdown();
        return false;
    }

    if (!config.soundfont_path.empty()) {
        if (!load_soundfont(config.soundfont_path.c_str())) {
            shutdown();
            return false;
        }
    }

    if (drv_str != nullptr) {
        if (config.try_realtime_priority) {
            sched_fifo_active_ = try_enable_sched_fifo(10);
        }
        driver_ = new_fluid_audio_driver(settings_, synth_);
        if (driver_ == nullptr) {
            shutdown();
            return false;
        }
    }

    commands_processed_ = 0;
    return true;
}

void FluidSynthEngine::shutdown() noexcept {
    if (driver_ != nullptr) {
        delete_fluid_audio_driver(driver_);
        driver_ = nullptr;
    }
    if (synth_ != nullptr) {
        delete_fluid_synth(synth_);
        synth_ = nullptr;
    }
    if (settings_ != nullptr) {
        delete_fluid_settings(settings_);
        settings_ = nullptr;
    }
    sched_fifo_active_ = false;
}

bool FluidSynthEngine::load_soundfont(const char* path) noexcept {
    if (synth_ == nullptr || path == nullptr) {
        return false;
    }
    return fluid_synth_sfload(synth_, path, 1) != FLUID_FAILED;
}

bool FluidSynthEngine::process_command(const harmonia::core::AudioCommand& cmd) noexcept {
    if (synth_ == nullptr) {
        return false;
    }

    int rc = FLUID_OK;
    const int ch = static_cast<int>(cmd.channel);
    const int d1 = static_cast<int>(cmd.data1);
    const int d2 = static_cast<int>(cmd.data2);

    switch (cmd.type) {
        case harmonia::core::AudioCommandType::NoteOn:
            rc = fluid_synth_noteon(synth_, ch, d1, d2);
            break;
        case harmonia::core::AudioCommandType::NoteOff:
            rc = fluid_synth_noteoff(synth_, ch, d1);
            break;
        case harmonia::core::AudioCommandType::ControlChange:
            rc = fluid_synth_cc(synth_, ch, d1, d2);
            break;
        case harmonia::core::AudioCommandType::ProgramChange:
            rc = fluid_synth_program_change(synth_, ch, d1);
            break;
        case harmonia::core::AudioCommandType::AllNotesOff:
            rc = fluid_synth_all_notes_off(synth_, ch);
            break;
        default:
            return false;
    }

    if (rc == FLUID_OK) {
        ++commands_processed_;
        return true;
    }
    return false;
}

std::size_t FluidSynthEngine::drain_queue(AudioCommandQueue& queue, std::size_t max_commands) noexcept {
    std::size_t count = 0;
    harmonia::core::AudioCommand cmd{};
    while (count < max_commands && queue.pop(cmd)) {
        (void)process_command(cmd);
        ++count;
    }
    return count;
}

AudioRenderStats FluidSynthEngine::render_block(
    float* left_out,
    float* right_out,
    std::size_t frames
) noexcept {
    AudioRenderStats stats{};
    if (synth_ == nullptr || left_out == nullptr || right_out == nullptr || frames == 0u) {
        return stats;
    }

    const int rc = fluid_synth_write_float(
        synth_,
        static_cast<int>(frames),
        left_out, 0, 1,
        right_out, 0, 1
    );
    if (rc != FLUID_OK) {
        return stats;
    }

    double sum_sq = 0.0;
    float peak = 0.0f;
    for (std::size_t i = 0; i < frames; ++i) {
        const float l = left_out[i];
        const float r = right_out[i];
        if (!std::isfinite(l) || !std::isfinite(r)) {
            stats.has_non_finite = true;
            continue;
        }
        const float al = std::fabs(l);
        const float ar = std::fabs(r);
        if (al > peak) peak = al;
        if (ar > peak) peak = ar;
        sum_sq += static_cast<double>(l) * static_cast<double>(l) +
                  static_cast<double>(r) * static_cast<double>(r);
    }

    stats.peak = peak;
    stats.rms = static_cast<float>(std::sqrt(sum_sq / static_cast<double>(frames * 2u)));
    stats.frames_rendered = frames;
    return stats;
}

double FluidSynthEngine::cpu_load() const noexcept {
    if (synth_ == nullptr) {
        return 0.0;
    }
    return fluid_synth_get_cpu_load(synth_);
}

bool FluidSynthEngine::try_enable_sched_fifo(int priority) noexcept {
    const int min_prio = ::sched_get_priority_min(SCHED_FIFO);
    const int max_prio = ::sched_get_priority_max(SCHED_FIFO);
    if (min_prio < 0 || max_prio < 0) {
        return false;
    }
    int clamped = priority;
    if (clamped < min_prio) clamped = min_prio;
    if (clamped > max_prio) clamped = max_prio;

    struct sched_param param{};
    param.sched_priority = clamped;
    return ::pthread_setschedparam(::pthread_self(), SCHED_FIFO, &param) == 0;
}

} // namespace harmonia::audio