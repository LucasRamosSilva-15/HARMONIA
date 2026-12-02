#include "harmonia/audio/fluidsynth_engine.hpp"
#include "harmonia/core/link_protocol.hpp"

#include <array>
#include <atomic>
#include <cerrno>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fcntl.h>
#include <string>
#include <termios.h>
#include <thread>
#include <unistd.h>

namespace {

bool configure_raw_serial(int fd) {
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

harmonia::audio::AudioDriverMode parse_driver(const char* name) {
    if (std::strcmp(name, "alsa") == 0) return harmonia::audio::AudioDriverMode::Alsa;
    if (std::strcmp(name, "pipewire") == 0) return harmonia::audio::AudioDriverMode::PipeWire;
    if (std::strcmp(name, "pulseaudio") == 0) return harmonia::audio::AudioDriverMode::PulseAudio;
    if (std::strcmp(name, "file") == 0) return harmonia::audio::AudioDriverMode::File;
    return harmonia::audio::AudioDriverMode::Headless;
}

} // namespace

int main(int argc, char** argv) {
    std::string device_path;
    harmonia::audio::AudioEngineConfig cfg{};
    cfg.driver = harmonia::audio::AudioDriverMode::Alsa;
    cfg.soundfont_path = "/usr/share/soundfonts/FluidR3_GM.sf2";
    int duration_ms = 0;

    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "--device") == 0 && i + 1 < argc) {
            device_path = argv[++i];
        } else if (std::strcmp(argv[i], "--sf2") == 0 && i + 1 < argc) {
            cfg.soundfont_path = argv[++i];
        } else if (std::strcmp(argv[i], "--driver") == 0 && i + 1 < argc) {
            cfg.driver = parse_driver(argv[++i]);
        } else if (std::strcmp(argv[i], "--wav") == 0 && i + 1 < argc) {
            cfg.wav_output_path = argv[++i];
        } else if (std::strcmp(argv[i], "--period") == 0 && i + 1 < argc) {
            cfg.period_size = std::atoi(argv[++i]);
        } else if (std::strcmp(argv[i], "--duration-ms") == 0 && i + 1 < argc) {
            duration_ms = std::atoi(argv[++i]);
        }
    }

    if (device_path.empty()) {
        std::fprintf(stderr,
                     "Uso: %s --device <serial_ou_pty> [--sf2 <arquivo.sf2>] "
                     "[--driver alsa|pipewire|pulseaudio|file|headless] [--wav <out.wav>] "
                     "[--period 64|128] [--duration-ms N]\n",
                     argv[0]);
        return 2;
    }

    const int fd = ::open(device_path.c_str(), O_RDWR | O_NOCTTY);
    if (fd < 0) {
        std::fprintf(stderr, "Erro ao abrir %s: %s\n", device_path.c_str(), std::strerror(errno));
        return 1;
    }
    (void)configure_raw_serial(fd);

    harmonia::audio::FluidSynthEngine engine;
    if (!engine.init(cfg)) {
        std::fprintf(stderr, "Falha ao inicializar FluidSynthEngine (sf2=%s)\n", cfg.soundfont_path.c_str());
        ::close(fd);
        return 1;
    }

    harmonia::audio::AudioCommandQueue queue;
    std::atomic<bool> running{true};
    std::atomic<std::uint64_t> queue_drops{0};
    std::atomic<std::uint32_t> crc_errors{0};

    std::thread io_thread([&]() {
        harmonia::core::LinkFrameDecoder decoder;
        std::array<std::uint8_t, 256> rx_buf{};
        while (running.load(std::memory_order_relaxed)) {
            const ssize_t n = ::read(fd, rx_buf.data(), rx_buf.size());
            if (n <= 0) {
                break;
            }
            decoder.feed(rx_buf.data(), static_cast<std::size_t>(n), [&](const harmonia::core::LinkDecodedFrame& frame) {
                if (frame.msg_type == harmonia::core::LinkMessageType::UmpData) {
                    const auto cmd = harmonia::core::to_audio_command(frame.decoded_ump);
                    if (cmd.has_value() && !queue.push(*cmd)) {
                        queue_drops.fetch_add(1, std::memory_order_relaxed);
                    }
                }
            });
            crc_errors.store(decoder.stats().crc_errors, std::memory_order_relaxed);
        }
        running.store(false, std::memory_order_relaxed);
    });

    const auto start = std::chrono::steady_clock::now();
    std::array<float, 256> left_buf{};
    std::array<float, 256> right_buf{};
    const std::size_t render_frames = static_cast<std::size_t>(
        cfg.period_size <= 256 ? cfg.period_size : 128
    );

    while (running.load(std::memory_order_relaxed)) {
        (void)engine.drain_queue(queue);
        if (cfg.driver == harmonia::audio::AudioDriverMode::Headless) {
            (void)engine.render_block(left_buf.data(), right_buf.data(), render_frames);
        } else {
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }

        if (duration_ms > 0) {
            const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
                std::chrono::steady_clock::now() - start
            ).count();
            if (elapsed >= duration_ms) {
                running.store(false, std::memory_order_relaxed);
            }
        }
    }

    ::close(fd);
    io_thread.join();

    std::printf("[SYNTH_HOST] cmds=%llu queue_drops=%llu crc_err=%u cpu=%.3f%% sched_fifo=%d\n",
                static_cast<unsigned long long>(engine.commands_processed()),
                static_cast<unsigned long long>(queue_drops.load()),
                crc_errors.load(),
                engine.cpu_load(),
                engine.sched_fifo_active() ? 1 : 0);
    return 0;
}