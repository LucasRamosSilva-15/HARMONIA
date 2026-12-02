#pragma once

#include "harmonia/audio/fluidsynth_engine.hpp"
#include "harmonia/core/link_protocol.hpp"

#include <atomic>
#include <cstdint>
#include <string>
#include <thread>
#include <vector>

namespace harmonia::audio {

struct SessionTelemetry {
    int active_voices{0};
    double cpu_load_percent{0.0};
    std::uint32_t xrun_count{0};
    bool link_connected{false};
    std::uint32_t link_frames_ok{0};
    std::uint32_t link_crc_errors{0};
    std::uint32_t link_seq_gaps{0};
    std::uint64_t hw_queue_drops{0};
    std::uint64_t ui_queue_drops{0};
    double pitch_bend_normalized{0.0};
    int cc7_volume{100};
    int cc11_expression{127};
    int last_note{-1};
    bool sched_fifo{false};
};

/// Orquestrador Dual-SPSC (ADR-004 Opcao A):
/// - hw_queue_: alimentada exclusivamente pela thread de I/O serial (RP2350 UART1)
/// - ui_queue_: alimentada exclusivamente pela thread Qt/GUI
/// - Thread de audio/sessao drena hw_queue_ antes de ui_queue_ sem mutexes nem alocacao.
class SynthSession {
public:
    SynthSession() noexcept = default;
    ~SynthSession();

    SynthSession(const SynthSession&) = delete;
    SynthSession& operator=(const SynthSession&) = delete;

    [[nodiscard]] bool start(const AudioEngineConfig& config, const std::string& serial_device = {});
    void stop() noexcept;

    /// Enfileira comando vindo da GUI na fila ui_queue_ (chamado apenas na thread GUI).
    bool push_ui_command(const harmonia::core::AudioCommand& cmd) noexcept;

    /// Enfileira comando vindo do hardware na fila hw_queue_ (usado pela thread I/O ou testes).
    bool push_hw_command(const harmonia::core::AudioCommand& cmd) noexcept;

    /// Drena ambas as filas e renderiza 1 bloco em modo Headless (deterministico para testes).
    [[nodiscard]] AudioRenderStats step_headless(float* left_out, float* right_out, std::size_t frames) noexcept;

    [[nodiscard]] std::vector<PresetInfo> presets() const;
    [[nodiscard]] SessionTelemetry telemetry() const noexcept;
    [[nodiscard]] const AudioEngineConfig& config() const noexcept { return config_; }
    [[nodiscard]] FluidSynthEngine& engine() noexcept { return engine_; }

private:
    void io_loop();
    void pump_loop();

    AudioEngineConfig config_{};
    FluidSynthEngine engine_{};
    AudioCommandQueue hw_queue_{};
    AudioCommandQueue ui_queue_{};

    int serial_fd_{-1};
    std::atomic<bool> running_{false};
    std::thread io_thread_{};
    std::thread pump_thread_{};

    std::atomic<bool> link_connected_{false};
    std::atomic<std::uint32_t> link_frames_ok_{0};
    std::atomic<std::uint32_t> link_crc_errors_{0};
    std::atomic<std::uint32_t> link_seq_gaps_{0};
    std::atomic<std::uint64_t> hw_queue_drops_{0};
    std::atomic<std::uint64_t> ui_queue_drops_{0};
    std::atomic<std::uint32_t> xrun_count_{0};
    std::atomic<int> cc7_volume_{100};
    std::atomic<int> cc11_expression_{127};
    std::atomic<int> last_note_{-1};
    std::atomic<double> pitch_bend_normalized_{0.0};
};

} // namespace harmonia::audio