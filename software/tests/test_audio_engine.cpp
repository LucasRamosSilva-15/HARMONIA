#include <catch2/catch_test_macros.hpp>
#include "harmonia/audio/fluidsynth_engine.hpp"
#include "harmonia/core/audio_command.hpp"
#include "harmonia/core/link_protocol.hpp"

#include <array>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <thread>
#include <vector>

#ifdef __linux__
#include <fcntl.h>
#include <pty.h>
#include <termios.h>
#include <unistd.h>
#endif

using namespace harmonia::core;
using namespace harmonia::audio;

namespace {

std::string find_system_soundfont() {
    const char* candidates[] = {
        "/usr/share/soundfonts/FluidR3_GM.sf2",
        "/usr/share/soundfonts/default.sf2",
        "/usr/share/sounds/sf2/default.sf2"
    };
    for (const char* path : candidates) {
        if (std::filesystem::exists(path)) {
            return std::string(path);
        }
    }
    return {};
}

} // namespace

TEST_CASE("AudioCommand translates UMP Note and CC events accurately", "[core][audio]") {
    // NoteOn vel=40000 -> vel7 = 78
    const auto on_ev = *make_note_on(0, 60, 40000);
    const auto cmd_on = to_audio_command(on_ev);
    REQUIRE(cmd_on.has_value());
    REQUIRE(cmd_on->type == AudioCommandType::NoteOn);
    REQUIRE(cmd_on->data1 == 60);
    REQUIRE(cmd_on->data2 == 78);

    // Soft NoteOn vel=1 -> saturado em 1 (nao vira NoteOff)
    const auto soft_on = to_audio_command(*make_note_on(0, 61, 1));
    REQUIRE(soft_on.has_value());
    REQUIRE(soft_on->type == AudioCommandType::NoteOn);
    REQUIRE(soft_on->data2 == 1);

    // NoteOn vel=0 -> NoteOff
    const auto vel0 = to_audio_command(*make_note_on(0, 62, 0));
    REQUIRE(vel0.has_value());
    REQUIRE(vel0->type == AudioCommandType::NoteOff);

    // ControlChange extremos (0 e 0xFFFFFFFF)
    const auto cc_min = to_audio_command(ControlEvent{0, 7, 0u, 0});
    const auto cc_max = to_audio_command(ControlEvent{0, 64, 0xFFFFFFFFu, 4095});
    REQUIRE(cc_min.has_value());
    REQUIRE(cc_min->type == AudioCommandType::ControlChange);
    REQUIRE(cc_min->data1 == 7);
    REQUIRE(cc_min->data2 == 0);
    REQUIRE(cc_max.has_value());
    REQUIRE(cc_max->data1 == 64);
    REQUIRE(cc_max->data2 == 127);

    // DecodedUmpMessage -> AudioCommand
    const auto enc = encode_midi2_control(ControlEvent{2, 11, 0x80000000u, 0}, 0);
    const auto dec = decode_ump_packet(enc.packet);
    REQUIRE(dec.ok);
    const auto cmd_cc = to_audio_command(dec.message);
    REQUIRE(cmd_cc.has_value());
    REQUIRE(cmd_cc->channel == 2);
    REQUIRE(cmd_cc->data1 == 11);
    REQUIRE(cmd_cc->data2 == 64);
}

TEST_CASE("FluidSynthEngine headless renders silence, NoteOn, polyphony and NoteOff decay", "[audio][fluidsynth]") {
    const std::string sf2 = find_system_soundfont();
    REQUIRE_FALSE(sf2.empty());

    AudioEngineConfig cfg{};
    cfg.driver = AudioDriverMode::Headless;
    cfg.sample_rate = 48000.0;
    cfg.period_size = 128;
    cfg.periods = 2;
    cfg.polyphony = 64;
    cfg.soundfont_path = sf2;

    FluidSynthEngine engine;
    REQUIRE(engine.init(cfg));

    AudioCommandQueue queue;
    std::array<float, 128> left{};
    std::array<float, 128> right{};

    // 1. Silencio antes de qualquer nota
    const auto silence_stats = engine.render_block(left.data(), right.data(), 128);
    REQUIRE_FALSE(silence_stats.has_non_finite);
    REQUIRE(silence_stats.peak == 0.0f);
    REQUIRE(silence_stats.rms == 0.0f);

    // 2. NoteOn via SpscRingBuffer -> gera energia mensuravel
    REQUIRE(queue.push(AudioCommand{AudioCommandType::NoteOn, 0, 60, 100}));
    REQUIRE(engine.drain_queue(queue) == 1);

    float max_note_peak = 0.0f;
    float max_note_rms = 0.0f;
    for (int blk = 0; blk < 20; ++blk) { // ~53 ms
        const auto st = engine.render_block(left.data(), right.data(), 128);
        REQUIRE_FALSE(st.has_non_finite);
        if (st.peak > max_note_peak) max_note_peak = st.peak;
        if (st.rms > max_note_rms) max_note_rms = st.rms;
    }
    REQUIRE(max_note_peak > 0.001f);
    REQUIRE(max_note_rms > 0.0005f);

    // 3. Polifonia de acorde (4 notas) + CC7 Volume
    REQUIRE(queue.push(AudioCommand{AudioCommandType::ControlChange, 0, 7, 100}));
    REQUIRE(queue.push(AudioCommand{AudioCommandType::NoteOn, 0, 64, 96}));
    REQUIRE(queue.push(AudioCommand{AudioCommandType::NoteOn, 0, 67, 96}));
    REQUIRE(queue.push(AudioCommand{AudioCommandType::NoteOn, 0, 72, 96}));
    REQUIRE(engine.drain_queue(queue) == 4);

    float chord_peak = 0.0f;
    for (int blk = 0; blk < 16; ++blk) {
        const auto st = engine.render_block(left.data(), right.data(), 128);
        REQUIRE_FALSE(st.has_non_finite);
        if (st.peak > chord_peak) chord_peak = st.peak;
    }
    REQUIRE(chord_peak > 0.001f);
    REQUIRE(chord_peak <= 1.5f); // Sem clipping severo

    // 4. NoteOff em todas as notas -> decaimento da energia
    for (std::uint8_t n : {std::uint8_t{60}, std::uint8_t{64}, std::uint8_t{67}, std::uint8_t{72}}) {
        REQUIRE(queue.push(AudioCommand{AudioCommandType::NoteOff, 0, n, 0}));
    }
    REQUIRE(engine.drain_queue(queue) == 4);

    float tail_rms = 0.0f;
    for (int blk = 0; blk < 1500; ++blk) { // ~4 s para release completo do piano
        const auto st = engine.render_block(left.data(), right.data(), 128);
        REQUIRE_FALSE(st.has_non_finite);
        tail_rms = st.rms;
    }
    REQUIRE(tail_rms < max_note_rms);
    REQUIRE(engine.commands_processed() == 9);

    std::printf("\n[FLUID_TEST] sf2=%s silence_peak=%.6f note_peak=%.4f note_rms=%.4f chord_peak=%.4f tail_rms=%.6f cpu=%.3f%%\n",
                sf2.c_str(), silence_stats.peak, max_note_peak, max_note_rms, chord_peak, tail_rms, engine.cpu_load());
}

#ifdef __linux__
TEST_CASE("End-to-end PTY loopback feeds LinkFrameDecoder -> SpscRingBuffer -> FluidSynthEngine", "[audio][fluidsynth][pty]") {
    const std::string sf2 = find_system_soundfont();
    REQUIRE_FALSE(sf2.empty());

    int master_fd = -1;
    int slave_fd = -1;
    REQUIRE(::openpty(&master_fd, &slave_fd, nullptr, nullptr, nullptr) == 0);

    struct termios tio{};
    REQUIRE(::tcgetattr(master_fd, &tio) == 0);
    ::cfmakeraw(&tio);
    REQUIRE(::tcsetattr(master_fd, TCSANOW, &tio) == 0);
    REQUIRE(::tcgetattr(slave_fd, &tio) == 0);
    ::cfmakeraw(&tio);
    REQUIRE(::tcsetattr(slave_fd, TCSANOW, &tio) == 0);

    const int flags = ::fcntl(slave_fd, F_GETFL, 0);
    REQUIRE(::fcntl(slave_fd, F_SETFL, flags | O_NONBLOCK) == 0);

    AudioEngineConfig cfg{};
    cfg.driver = AudioDriverMode::Headless;
    cfg.sample_rate = 48000.0;
    cfg.period_size = 64; // testa tambem 64 frames (1.33 ms)
    cfg.periods = 2;
    cfg.polyphony = 64;
    cfg.soundfont_path = sf2;

    FluidSynthEngine engine;
    REQUIRE(engine.init(cfg));

    AudioCommandQueue queue;
    LinkFrameDecoder decoder;

    // Envia CC7=110 e NoteOn ch=0 note=60 vel=50000 via PTY master
    const auto ump_cc = encode_midi2_control(ControlEvent{0, 7, 0xDC000000u, 0}, 0);
    const auto ump_on = encode_midi2_note(*make_note_on(0, 60, 50000), 0);
    std::array<std::uint8_t, kLinkMaxEncodedFrameBytes> f1{}, f2{};
    const std::size_t n1 = encode_ump_frame(ump_cc.packet, 0, f1.data(), f1.size());
    const std::size_t n2 = encode_ump_frame(ump_on.packet, 1, f2.data(), f2.size());
    REQUIRE(::write(master_fd, f1.data(), n1) == static_cast<ssize_t>(n1));
    REQUIRE(::write(master_fd, f2.data(), n2) == static_cast<ssize_t>(n2));

    std::array<std::uint8_t, 128> rx_buf{};
    for (int tries = 0; tries < 50 && decoder.stats().frames_ok < 2; ++tries) {
        const ssize_t r = ::read(slave_fd, rx_buf.data(), rx_buf.size());
        if (r > 0) {
            decoder.feed(rx_buf.data(), static_cast<std::size_t>(r), [&](const LinkDecodedFrame& frame) {
                if (frame.msg_type == LinkMessageType::UmpData) {
                    const auto cmd = to_audio_command(frame.decoded_ump);
                    if (cmd.has_value()) {
                        REQUIRE(queue.push(*cmd));
                    }
                }
            });
        } else {
            usleep(1000);
        }
    }

    ::close(slave_fd);
    ::close(master_fd);

    REQUIRE(decoder.stats().frames_ok == 2);
    REQUIRE(engine.drain_queue(queue) == 2);

    std::array<float, 64> left{};
    std::array<float, 64> right{};
    float peak = 0.0f;
    for (int blk = 0; blk < 30; ++blk) {
        const auto st = engine.render_block(left.data(), right.data(), 64);
        REQUIRE_FALSE(st.has_non_finite);
        if (st.peak > peak) peak = st.peak;
    }
    REQUIRE(peak > 0.001f);
}
#endif

TEST_CASE("Dual-SPSC concurrent producers (hw_queue + ui_queue) drain without loss", "[audio][dual_spsc]") {
    const std::string sf2 = find_system_soundfont();
    REQUIRE_FALSE(sf2.empty());

    AudioEngineConfig cfg{};
    cfg.driver = AudioDriverMode::Headless;
    cfg.sample_rate = 48000.0;
    cfg.period_size = 128;
    cfg.polyphony = 64;
    cfg.soundfont_path = sf2;

    FluidSynthEngine engine;
    REQUIRE(engine.init(cfg));

    AudioCommandQueue hw_queue;
    AudioCommandQueue ui_queue;

    constexpr int kCountPerProducer = 300;
    std::thread hw_prod([&]() {
        for (int i = 0; i < kCountPerProducer; ++i) {
            const std::uint8_t note = static_cast<std::uint8_t>(60 + ((i / 2) % 12));
            const AudioCommand cmd = (i % 2 == 0)
                ? AudioCommand{AudioCommandType::NoteOn, 0, note, 90}
                : AudioCommand{AudioCommandType::NoteOff, 0, note, 0};
            while (!hw_queue.push(cmd)) {
                std::this_thread::yield();
            }
        }
    });

    std::thread ui_prod([&]() {
        for (int i = 0; i < kCountPerProducer; ++i) {
            const AudioCommand cmd{AudioCommandType::ControlChange, 0, 7, static_cast<std::uint8_t>(i % 128)};
            while (!ui_queue.push(cmd)) {
                std::this_thread::yield();
            }
        }
    });

    std::array<float, 64> l{}, r{};
    std::size_t drained_total = 0;
    while (drained_total < static_cast<std::size_t>(kCountPerProducer * 2)) {
        drained_total += engine.drain_dual_queues(hw_queue, ui_queue, 32, 32);
        (void)engine.render_block(l.data(), r.data(), 64);
        std::this_thread::yield();
    }

    hw_prod.join();
    ui_prod.join();

    REQUIRE(drained_total == static_cast<std::size_t>(kCountPerProducer * 2));
    REQUIRE(engine.commands_processed() == static_cast<std::uint64_t>(kCountPerProducer * 2));
}