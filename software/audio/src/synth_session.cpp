#include "harmonia/audio/synth_session.hpp"

#include <array>
#include <chrono>
#include <fcntl.h>
#include <termios.h>
#include <unistd.h>

namespace harmonia::audio {

namespace {

bool configure_raw_serial(int fd) noexcept {
    struct termios tio{};
    if (::tcgetattr(fd, &tio) != 0) {
        return false;
    }
    ::cfmakeraw(&tio);
#ifdef B921600
    ::cfsetispeed(&tio, B921600);
    ::cfsetospeed(&tio, B921600);
#endif
    tio.c_cflag |= (CLOCAL | CREAD);
    return ::tcsetattr(fd, TCSANOW, &tio) == 0;
}

} // namespace

SynthSession::~SynthSession() {
    stop();
}

bool SynthSession::start(const AudioEngineConfig& config, const std::string& serial_device) {
    stop();
    config_ = config;

    if (!engine_.init(config_)) {
        return false;
    }

    hw_queue_.reset();
    ui_queue_.reset();
    link_connected_.store(false, std::memory_order_relaxed);
    link_frames_ok_.store(0, std::memory_order_relaxed);
    link_crc_errors_.store(0, std::memory_order_relaxed);
    link_seq_gaps_.store(0, std::memory_order_relaxed);
    hw_queue_drops_.store(0, std::memory_order_relaxed);
    ui_queue_drops_.store(0, std::memory_order_relaxed);

    if (!serial_device.empty()) {
        serial_fd_ = ::open(serial_device.c_str(), O_RDWR | O_NOCTTY);
        if (serial_fd_ >= 0) {
            (void)configure_raw_serial(serial_fd_);
            link_connected_.store(true, std::memory_order_relaxed);
        }
    }

    running_.store(true, std::memory_order_release);

    if (serial_fd_ >= 0) {
        io_thread_ = std::thread(&SynthSession::io_loop, this);
    }

    if (config_.driver != AudioDriverMode::Headless) {
        pump_thread_ = std::thread(&SynthSession::pump_loop, this);
    }

    return true;
}

void SynthSession::stop() noexcept {
    running_.store(false, std::memory_order_release);
    if (serial_fd_ >= 0) {
        ::close(serial_fd_);
        serial_fd_ = -1;
    }
    if (io_thread_.joinable()) {
        io_thread_.join();
    }
    if (pump_thread_.joinable()) {
        pump_thread_.join();
    }
    engine_.shutdown();
    link_connected_.store(false, std::memory_order_relaxed);
}

bool SynthSession::push_ui_command(const harmonia::core::AudioCommand& cmd) noexcept {
    if (cmd.type == harmonia::core::AudioCommandType::ControlChange) {
        if (cmd.data1 == 7u) cc7_volume_.store(static_cast<int>(cmd.data2), std::memory_order_relaxed);
        if (cmd.data1 == 11u) cc11_expression_.store(static_cast<int>(cmd.data2), std::memory_order_relaxed);
    } else if (cmd.type == harmonia::core::AudioCommandType::NoteOn) {
        last_note_.store(static_cast<int>(cmd.data1), std::memory_order_relaxed);
    }
    if (!ui_queue_.push(cmd)) {
        ui_queue_drops_.fetch_add(1, std::memory_order_relaxed);
        return false;
    }
    return true;
}

bool SynthSession::push_hw_command(const harmonia::core::AudioCommand& cmd) noexcept {
    if (cmd.type == harmonia::core::AudioCommandType::ControlChange) {
        if (cmd.data1 == 7u) cc7_volume_.store(static_cast<int>(cmd.data2), std::memory_order_relaxed);
        if (cmd.data1 == 11u) cc11_expression_.store(static_cast<int>(cmd.data2), std::memory_order_relaxed);
    } else if (cmd.type == harmonia::core::AudioCommandType::NoteOn) {
        last_note_.store(static_cast<int>(cmd.data1), std::memory_order_relaxed);
    }
    if (!hw_queue_.push(cmd)) {
        hw_queue_drops_.fetch_add(1, std::memory_order_relaxed);
        return false;
    }
    return true;
}

AudioRenderStats SynthSession::step_headless(
    float* left_out,
    float* right_out,
    std::size_t frames
) noexcept {
    (void)engine_.drain_dual_queues(hw_queue_, ui_queue_);
    return engine_.render_block(left_out, right_out, frames);
}

std::vector<PresetInfo> SynthSession::presets() const {
    return engine_.enumerate_presets();
}

SessionTelemetry SynthSession::telemetry() const noexcept {
    SessionTelemetry t{};
    t.active_voices = engine_.active_voices();
    t.cpu_load_percent = engine_.cpu_load();
    t.xrun_count = xrun_count_.load(std::memory_order_relaxed);
    t.link_connected = link_connected_.load(std::memory_order_relaxed);
    t.link_frames_ok = link_frames_ok_.load(std::memory_order_relaxed);
    t.link_crc_errors = link_crc_errors_.load(std::memory_order_relaxed);
    t.link_seq_gaps = link_seq_gaps_.load(std::memory_order_relaxed);
    t.hw_queue_drops = hw_queue_drops_.load(std::memory_order_relaxed);
    t.ui_queue_drops = ui_queue_drops_.load(std::memory_order_relaxed);
    t.pitch_bend_normalized = pitch_bend_normalized_.load(std::memory_order_relaxed);
    t.cc7_volume = cc7_volume_.load(std::memory_order_relaxed);
    t.cc11_expression = cc11_expression_.load(std::memory_order_relaxed);
    t.last_note = last_note_.load(std::memory_order_relaxed);
    t.sched_fifo = engine_.sched_fifo_active();
    return t;
}

void SynthSession::io_loop() {
    harmonia::core::LinkFrameDecoder decoder;
    std::array<std::uint8_t, 256> rx_buf{};

    while (running_.load(std::memory_order_acquire)) {
        const ssize_t n = ::read(serial_fd_, rx_buf.data(), rx_buf.size());
        if (n <= 0) {
            break;
        }
        decoder.feed(rx_buf.data(), static_cast<std::size_t>(n), [&](const harmonia::core::LinkDecodedFrame& frame) {
            if (frame.msg_type == harmonia::core::LinkMessageType::UmpData) {
                const auto cmd = harmonia::core::to_audio_command(frame.decoded_ump);
                if (cmd.has_value()) {
                    (void)push_hw_command(*cmd);
                }
            }
        });
        const auto& st = decoder.stats();
        link_frames_ok_.store(st.frames_ok, std::memory_order_relaxed);
        link_crc_errors_.store(st.crc_errors, std::memory_order_relaxed);
        link_seq_gaps_.store(st.seq_gaps, std::memory_order_relaxed);
    }

    link_connected_.store(false, std::memory_order_relaxed);
}

void SynthSession::pump_loop() {
    while (running_.load(std::memory_order_acquire)) {
        (void)engine_.drain_dual_queues(hw_queue_, ui_queue_);
        std::this_thread::sleep_for(std::chrono::microseconds(500));
    }
}

} // namespace harmonia::audio