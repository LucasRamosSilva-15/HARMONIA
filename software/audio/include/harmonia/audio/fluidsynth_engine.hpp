#pragma once

#include "harmonia/core/audio_command.hpp"
#include "harmonia/core/spsc_ring_buffer.hpp"

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

struct _fluid_hashtable_t;
using fluid_settings_t = _fluid_hashtable_t;
struct _fluid_synth_t;
using fluid_synth_t = _fluid_synth_t;
struct _fluid_audio_driver_t;
using fluid_audio_driver_t = _fluid_audio_driver_t;

namespace harmonia::audio {

enum class AudioDriverMode : std::uint8_t {
    Headless = 0,
    Alsa,
    PulseAudio,
    PipeWire,
    File
};

struct AudioEngineConfig {
    AudioDriverMode driver{AudioDriverMode::Headless};
    double sample_rate{48000.0};
    int period_size{128};
    int periods{2};
    int polyphony{64};
    std::string soundfont_path{};
    std::string wav_output_path{};
    bool try_realtime_priority{true};
};

struct AudioRenderStats {
    float peak{0.0f};
    float rms{0.0f};
    bool has_non_finite{false};
    std::size_t frames_rendered{0};
};

struct PresetInfo {
    int bank{0};
    int program{0};
    std::string name{};
};

using AudioCommandQueue = harmonia::core::SpscRingBuffer<harmonia::core::AudioCommand, 1024>;

/// Encapsulamento do FluidSynth (ADR-004 e ADR-005).
/// Carregamento de SoundFont ocorre apenas em init()/load_soundfont() fora do caminho critico.
/// process_command(), drain_queue(), drain_dual_queues() e render_block() sao livres de alocacao e mutex.
class FluidSynthEngine {
public:
    FluidSynthEngine() noexcept = default;
    ~FluidSynthEngine();

    FluidSynthEngine(const FluidSynthEngine&) = delete;
    FluidSynthEngine& operator=(const FluidSynthEngine&) = delete;

    [[nodiscard]] bool init(const AudioEngineConfig& config);
    void shutdown() noexcept;

    /// Carrega um SoundFont (.sf2 / .sf3). Deve ser chamado apenas fora da thread de audio.
    [[nodiscard]] bool load_soundfont(const char* path) noexcept;

    /// Enumera os presets do SoundFont carregado (chamar apenas na inicializacao/UI, nunca na thread de audio).
    [[nodiscard]] std::vector<PresetInfo> enumerate_presets() const;

    /// Executa 1 comando de audio diretamente no sintetizador (lock-free, zero heap).
    bool process_command(const harmonia::core::AudioCommand& cmd) noexcept;

    /// Drena ate `max_commands` da fila SPSC e aplica ao sintetizador (zero heap, zero mutex).
    std::size_t drain_queue(AudioCommandQueue& queue, std::size_t max_commands = 256) noexcept;

    /// Drena duas filas SPSC independentes priorizando `hw_queue` antes de `ui_queue` (ADR-004 Opcao A).
    std::size_t drain_dual_queues(
        AudioCommandQueue& hw_queue,
        AudioCommandQueue& ui_queue,
        std::size_t max_hw = 256,
        std::size_t max_ui = 128
    ) noexcept;

    /// Renderiza `frames` estereo em modo headless (planar float32) e retorna metricas RMS/pico.
    [[nodiscard]] AudioRenderStats render_block(
        float* left_out,
        float* right_out,
        std::size_t frames
    ) noexcept;

    [[nodiscard]] bool is_initialized() const noexcept { return synth_ != nullptr; }
    [[nodiscard]] bool sched_fifo_active() const noexcept { return sched_fifo_active_; }
    [[nodiscard]] double cpu_load() const noexcept;
    [[nodiscard]] int active_voices() const noexcept;
    [[nodiscard]] std::uint64_t commands_processed() const noexcept { return commands_processed_; }

    /// Tenta elevar a thread atual para SCHED_FIFO (retorna false sem falha fatal se EPERM).
    [[nodiscard]] static bool try_enable_sched_fifo(int priority = 10) noexcept;

private:
    fluid_settings_t* settings_{nullptr};
    fluid_synth_t* synth_{nullptr};
    fluid_audio_driver_t* driver_{nullptr};
    int sfont_id_{-1};
    bool sched_fifo_active_{false};
    std::uint64_t commands_processed_{0};
};

} // namespace harmonia::audio