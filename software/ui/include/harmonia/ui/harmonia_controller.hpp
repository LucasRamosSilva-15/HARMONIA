#pragma once

#include "harmonia/audio/synth_session.hpp"
#include "harmonia/ui/preset_list_model.hpp"

#include <QObject>
#include <QString>
#include <QTimer>

namespace harmonia::ui {

class HarmoniaController : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString currentPresetName READ currentPresetName NOTIFY presetChanged)
    Q_PROPERTY(int currentBank READ currentBank NOTIFY presetChanged)
    Q_PROPERTY(int currentProgram READ currentProgram NOTIFY presetChanged)
    Q_PROPERTY(PresetListModel* presetModel READ presetModel CONSTANT)

    Q_PROPERTY(int activeVoices READ activeVoices NOTIFY telemetryChanged)
    Q_PROPERTY(double cpuLoadPercent READ cpuLoadPercent NOTIFY telemetryChanged)
    Q_PROPERTY(int xrunCount READ xrunCount NOTIFY telemetryChanged)
    Q_PROPERTY(bool linkConnected READ linkConnected NOTIFY telemetryChanged)
    Q_PROPERTY(quint32 linkFramesOk READ linkFramesOk NOTIFY telemetryChanged)
    Q_PROPERTY(quint32 linkCrcErrors READ linkCrcErrors NOTIFY telemetryChanged)
    Q_PROPERTY(quint32 linkSeqGaps READ linkSeqGaps NOTIFY telemetryChanged)
    Q_PROPERTY(quint64 hwQueueDrops READ hwQueueDrops NOTIFY telemetryChanged)
    Q_PROPERTY(quint64 uiQueueDrops READ uiQueueDrops NOTIFY telemetryChanged)
    Q_PROPERTY(double pitchBendNormalized READ pitchBendNormalized NOTIFY telemetryChanged)
    Q_PROPERTY(int cc7Volume READ cc7Volume NOTIFY telemetryChanged)
    Q_PROPERTY(int cc11Expression READ cc11Expression NOTIFY telemetryChanged)
    Q_PROPERTY(QString lastNoteName READ lastNoteName NOTIFY telemetryChanged)
    Q_PROPERTY(bool schedFifoActive READ schedFifoActive NOTIFY telemetryChanged)

    Q_PROPERTY(double masterGain READ masterGain NOTIFY mixerChanged)
    Q_PROPERTY(double reverbLevel READ reverbLevel NOTIFY mixerChanged)
    Q_PROPERTY(double chorusLevel READ chorusLevel NOTIFY mixerChanged)

    Q_PROPERTY(QString audioDriverName READ audioDriverName CONSTANT)
    Q_PROPERTY(int sampleRate READ sampleRate CONSTANT)
    Q_PROPERTY(int periodSize READ periodSize CONSTANT)
    Q_PROPERTY(QString appVersion READ appVersion CONSTANT)

public:
    explicit HarmoniaController(harmonia::audio::SynthSession& session, QObject* parent = nullptr);

    void reloadPresetsFromSession();

    [[nodiscard]] QString currentPresetName() const { return current_preset_name_; }
    [[nodiscard]] int currentBank() const { return current_bank_; }
    [[nodiscard]] int currentProgram() const { return current_program_; }
    [[nodiscard]] PresetListModel* presetModel() { return &preset_model_; }

    [[nodiscard]] int activeVoices() const { return telemetry_.active_voices; }
    [[nodiscard]] double cpuLoadPercent() const { return telemetry_.cpu_load_percent; }
    [[nodiscard]] int xrunCount() const { return static_cast<int>(telemetry_.xrun_count); }
    [[nodiscard]] bool linkConnected() const { return telemetry_.link_connected; }
    [[nodiscard]] quint32 linkFramesOk() const { return telemetry_.link_frames_ok; }
    [[nodiscard]] quint32 linkCrcErrors() const { return telemetry_.link_crc_errors; }
    [[nodiscard]] quint32 linkSeqGaps() const { return telemetry_.link_seq_gaps; }
    [[nodiscard]] quint64 hwQueueDrops() const { return telemetry_.hw_queue_drops; }
    [[nodiscard]] quint64 uiQueueDrops() const { return telemetry_.ui_queue_drops; }
    [[nodiscard]] double pitchBendNormalized() const { return telemetry_.pitch_bend_normalized; }
    [[nodiscard]] int cc7Volume() const { return telemetry_.cc7_volume; }
    [[nodiscard]] int cc11Expression() const { return telemetry_.cc11_expression; }
    [[nodiscard]] QString lastNoteName() const;
    [[nodiscard]] bool schedFifoActive() const { return telemetry_.sched_fifo; }

    [[nodiscard]] double masterGain() const { return master_gain_; }
    [[nodiscard]] double reverbLevel() const { return reverb_level_; }
    [[nodiscard]] double chorusLevel() const { return chorus_level_; }

    [[nodiscard]] QString audioDriverName() const;
    [[nodiscard]] int sampleRate() const { return static_cast<int>(session_.config().sample_rate); }
    [[nodiscard]] int periodSize() const { return session_.config().period_size; }
    [[nodiscard]] QString appVersion() const { return QStringLiteral("HARMONIA v0.9 (MVP)"); }

    Q_INVOKABLE void noteOnVirtual(int note, int velocity = 100);
    Q_INVOKABLE void noteOffVirtual(int note);
    Q_INVOKABLE void selectPreset(int bank, int program);
    Q_INVOKABLE void nextPreset();
    Q_INVOKABLE void prevPreset();
    Q_INVOKABLE void setMasterGain(double gain);
    Q_INVOKABLE void setReverbLevel(double level);
    Q_INVOKABLE void setChorusLevel(double level);
    Q_INVOKABLE void panicAllNotesOff();
    Q_INVOKABLE void refreshTelemetry();

signals:
    void presetChanged();
    void telemetryChanged();
    void mixerChanged();

private:
    harmonia::audio::SynthSession& session_;
    PresetListModel preset_model_;
    std::vector<harmonia::audio::PresetInfo> cached_presets_;
    harmonia::audio::SessionTelemetry telemetry_{};

    QString current_preset_name_{QStringLiteral("Yamaha Grand Piano")};
    int current_bank_{0};
    int current_program_{0};
    double master_gain_{0.8};
    double reverb_level_{0.25};
    double chorus_level_{0.15};
    QTimer telemetry_timer_;
};

} // namespace harmonia::ui