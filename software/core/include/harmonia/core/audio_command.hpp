#pragma once

#include "harmonia/core/ump.hpp"

#include <cstdint>
#include <optional>
#include <type_traits>

namespace harmonia::core {

enum class AudioCommandType : std::uint8_t {
    NoteOn = 1,
    NoteOff = 2,
    ControlChange = 3,
    ProgramChange = 4,
    AllNotesOff = 5,
    BankSelect = 6,
    MasterVolume = 7,
    SetReverbLevel = 8,
    SetChorusLevel = 9
};

/// Comando estatico e trivialmente copiavel para a thread de audio (ADR-004).
struct AudioCommand {
    AudioCommandType type{AudioCommandType::NoteOn};
    std::uint8_t channel{0};
    std::uint8_t data1{0}; // Note (0..127), CC (0..127) ou Program (0..127)
    std::uint8_t data2{0}; // Velocity (0..127) ou CC Value (0..127)

    constexpr bool operator==(const AudioCommand& other) const noexcept {
        return type == other.type &&
               channel == other.channel &&
               data1 == other.data1 &&
               data2 == other.data2;
    }

    constexpr bool operator!=(const AudioCommand& other) const noexcept {
        return !(*this == other);
    }
};

static_assert(std::is_trivially_copyable_v<AudioCommand>,
              "AudioCommand must be trivially copyable for lock-free SPSC queues");

/// Converte NoteEvent (velocity 16 bits) em AudioCommand (7 bits).
/// - NoteOn com velocity == 0 e convertido para NoteOff.
/// - NoteOn com velocity > 0 que quantize para 0 satura em 1.
[[nodiscard]] std::optional<AudioCommand> to_audio_command(const NoteEvent& ev) noexcept;

/// Converte ControlEvent (32 bits) em AudioCommand (7 bits).
[[nodiscard]] std::optional<AudioCommand> to_audio_command(const ControlEvent& ev) noexcept;

/// Converte DecodedUmpMessage em AudioCommand.
[[nodiscard]] std::optional<AudioCommand> to_audio_command(const DecodedUmpMessage& msg) noexcept;

} // namespace harmonia::core