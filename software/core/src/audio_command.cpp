#include "harmonia/core/audio_command.hpp"

#include <variant>

namespace harmonia::core {

std::optional<AudioCommand> to_audio_command(const NoteEvent& ev) noexcept {
    if (!is_valid_channel(ev.channel) || !is_valid_note(ev.note)) {
        return std::nullopt;
    }

    if (ev.type == EventType::NoteOn) {
        if (ev.velocity == 0u) {
            return AudioCommand{AudioCommandType::NoteOff, ev.channel, ev.note, 0u};
        }
        std::uint8_t vel7 = velocity_16_to_7(ev.velocity);
        if (vel7 == 0u) {
            vel7 = 1u;
        }
        return AudioCommand{AudioCommandType::NoteOn, ev.channel, ev.note, vel7};
    }

    if (ev.type == EventType::NoteOff) {
        return AudioCommand{AudioCommandType::NoteOff, ev.channel, ev.note, 0u};
    }

    return std::nullopt;
}

std::optional<AudioCommand> to_audio_command(const ControlEvent& ev) noexcept {
    if (!is_valid_channel(ev.channel) || !is_valid_controller(ev.cc_number)) {
        return std::nullopt;
    }
    const std::uint8_t val7 = to_midi1_7bit(ev.value_32);
    return AudioCommand{AudioCommandType::ControlChange, ev.channel, ev.cc_number, val7};
}

std::optional<AudioCommand> to_audio_command(const DecodedUmpMessage& msg) noexcept {
    if (std::holds_alternative<NoteEvent>(msg.event)) {
        return to_audio_command(std::get<NoteEvent>(msg.event));
    }
    if (std::holds_alternative<ControlEvent>(msg.event)) {
        return to_audio_command(std::get<ControlEvent>(msg.event));
    }
    return std::nullopt;
}

} // namespace harmonia::core