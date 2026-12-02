#include "harmonia/ui/harmonia_controller.hpp"

#include <QDir>
#include <algorithm>

static void init_harmonia_qml_resources() {
    Q_INIT_RESOURCE(harmonia_qml);
}

namespace harmonia::ui {

HarmoniaController::HarmoniaController(harmonia::audio::SynthSession& session, QObject* parent)
    : QObject(parent), session_(session), preset_model_(this), telemetry_timer_(this) {
    init_harmonia_qml_resources();
    reloadPresetsFromSession();
    telemetry_timer_.setInterval(33); // ~30 Hz
    connect(&telemetry_timer_, &QTimer::timeout, this, &HarmoniaController::refreshTelemetry);
    telemetry_timer_.start();
}

void HarmoniaController::reloadPresetsFromSession() {
    cached_presets_ = session_.presets();
    preset_model_.setPresets(cached_presets_);
    if (!cached_presets_.empty()) {
        current_bank_ = cached_presets_[0].bank;
        current_program_ = cached_presets_[0].program;
        current_preset_name_ = QString::fromStdString(cached_presets_[0].name);
        emit presetChanged();
    }
}

QString HarmoniaController::lastNoteName() const {
    const int note = telemetry_.last_note;
    if (note < 0 || note > 127) {
        return QStringLiteral("--");
    }
    static constexpr const char* kNames[] = {
        "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"
    };
    const int octave = (note / 12) - 1;
    return QStringLiteral("%1%2 (%3)").arg(kNames[note % 12]).arg(octave).arg(note);
}

QString HarmoniaController::audioDriverName() const {
    switch (session_.config().driver) {
        case harmonia::audio::AudioDriverMode::Alsa: return QStringLiteral("ALSA");
        case harmonia::audio::AudioDriverMode::PipeWire: return QStringLiteral("PipeWire");
        case harmonia::audio::AudioDriverMode::PulseAudio: return QStringLiteral("PulseAudio");
        case harmonia::audio::AudioDriverMode::File: return QStringLiteral("WAV File");
        case harmonia::audio::AudioDriverMode::Headless:
        default: return QStringLiteral("Headless");
    }
}

void HarmoniaController::noteOnVirtual(int note, int velocity) {
    if (note < 0 || note > 127) return;
    const int vel = std::clamp(velocity, 1, 127);
    (void)session_.push_ui_command(harmonia::core::AudioCommand{
        harmonia::core::AudioCommandType::NoteOn,
        0,
        static_cast<std::uint8_t>(note),
        static_cast<std::uint8_t>(vel)
    });
}

void HarmoniaController::noteOffVirtual(int note) {
    if (note < 0 || note > 127) return;
    (void)session_.push_ui_command(harmonia::core::AudioCommand{
        harmonia::core::AudioCommandType::NoteOff,
        0,
        static_cast<std::uint8_t>(note),
        0
    });
}

void HarmoniaController::selectPreset(int bank, int program) {
    if (bank < 0 || bank > 128 || program < 0 || program > 127) return;
    (void)session_.push_ui_command(harmonia::core::AudioCommand{
        harmonia::core::AudioCommandType::BankSelect,
        0,
        static_cast<std::uint8_t>(bank & 0x7F),
        0
    });
    (void)session_.push_ui_command(harmonia::core::AudioCommand{
        harmonia::core::AudioCommandType::ProgramChange,
        0,
        static_cast<std::uint8_t>(program),
        0
    });

    current_bank_ = bank;
    current_program_ = program;
    for (const auto& p : cached_presets_) {
        if (p.bank == bank && p.program == program) {
            current_preset_name_ = QString::fromStdString(p.name);
            break;
        }
    }
    emit presetChanged();
}

void HarmoniaController::nextPreset() {
    if (cached_presets_.empty()) return;
    for (std::size_t i = 0; i < cached_presets_.size(); ++i) {
        if (cached_presets_[i].bank == current_bank_ && cached_presets_[i].program == current_program_) {
            const auto& next = cached_presets_[(i + 1u) % cached_presets_.size()];
            selectPreset(next.bank, next.program);
            return;
        }
    }
    selectPreset(cached_presets_[0].bank, cached_presets_[0].program);
}

void HarmoniaController::prevPreset() {
    if (cached_presets_.empty()) return;
    for (std::size_t i = 0; i < cached_presets_.size(); ++i) {
        if (cached_presets_[i].bank == current_bank_ && cached_presets_[i].program == current_program_) {
            const std::size_t prev_idx = (i == 0u) ? (cached_presets_.size() - 1u) : (i - 1u);
            const auto& prev = cached_presets_[prev_idx];
            selectPreset(prev.bank, prev.program);
            return;
        }
    }
    selectPreset(cached_presets_[0].bank, cached_presets_[0].program);
}

void HarmoniaController::setMasterGain(double gain) {
    master_gain_ = std::clamp(gain, 0.0, 1.0);
    const std::uint8_t val7 = static_cast<std::uint8_t>(master_gain_ * 127.0 + 0.5);
    (void)session_.push_ui_command(harmonia::core::AudioCommand{
        harmonia::core::AudioCommandType::MasterVolume, 0, 0, val7
    });
    emit mixerChanged();
}

void HarmoniaController::setReverbLevel(double level) {
    reverb_level_ = std::clamp(level, 0.0, 1.0);
    const std::uint8_t val7 = static_cast<std::uint8_t>(reverb_level_ * 127.0 + 0.5);
    (void)session_.push_ui_command(harmonia::core::AudioCommand{
        harmonia::core::AudioCommandType::SetReverbLevel, 0, 0, val7
    });
    emit mixerChanged();
}

void HarmoniaController::setChorusLevel(double level) {
    chorus_level_ = std::clamp(level, 0.0, 1.0);
    const std::uint8_t val7 = static_cast<std::uint8_t>(chorus_level_ * 127.0 + 0.5);
    (void)session_.push_ui_command(harmonia::core::AudioCommand{
        harmonia::core::AudioCommandType::SetChorusLevel, 0, 0, val7
    });
    emit mixerChanged();
}

void HarmoniaController::panicAllNotesOff() {
    for (std::uint8_t ch = 0; ch < 16; ++ch) {
        (void)session_.push_ui_command(harmonia::core::AudioCommand{
            harmonia::core::AudioCommandType::AllNotesOff, ch, 0, 0
        });
    }
}

void HarmoniaController::refreshTelemetry() {
    telemetry_ = session_.telemetry();
    emit telemetryChanged();
}

} // namespace harmonia::ui