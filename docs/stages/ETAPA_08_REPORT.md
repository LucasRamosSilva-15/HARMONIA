# Relatório da Etapa 08 — Motor de Áudio Polifônico (FluidSynth) e Roteamento Lock-Free (ADR-004 e ADR-005)

## 1. Arquitetura do Subsistema de Áudio e Isolamento Lock-Free
- **Camada A (`harmonia_core`, C++17, zero heap):**
  - `software/core/include/harmonia/core/audio_command.hpp` e `software/core/src/audio_command.cpp`
  - Define `AudioCommand` (`AudioCommandType`: `NoteOn`, `NoteOff`, `ControlChange`, `ProgramChange`, `AllNotesOff`), `static_assert(std::is_trivially_copyable_v<AudioCommand>)`, e tradutores determinísticos `to_audio_command()` para `NoteEvent`, `ControlEvent` e `DecodedUmpMessage`.
- **Camada B (`harmonia_audio`, C++23, `software/audio/`):**
  - `software/audio/CMakeLists.txt`, `software/audio/include/harmonia/audio/fluidsynth_engine.hpp`, `software/audio/src/fluidsynth_engine.cpp`.
  - Encapsula toda a API C do **FluidSynth `2.6.1`** (`new_fluid_settings`, `new_fluid_synth`, `fluid_synth_sfload`, `fluid_synth_noteon`, `fluid_synth_noteoff`, `fluid_synth_cc`, `fluid_synth_program_change`, `fluid_synth_all_notes_off`, `fluid_synth_write_float`, `new_fluid_audio_driver`, `fluid_synth_get_cpu_load`).
  - **Isolamento ADR-004:** O carregamento de SoundFonts (`.sf2`/`.sf3`) ocorre exclusivamente em `init()` / `load_soundfont()` fora da thread de áudio. O consumo da fila (`drain_queue` sobre `AudioCommandQueue = SpscRingBuffer<AudioCommand, 1024>`) e `process_command()` / `render_block()` não usam `std::mutex`, alocação dinâmica nem I/O de disco.
- **Camada C (`harmonia_synth_host`, `software/tools/harmonia_synth_host.cpp`):**
  - Thread de I/O dedicada abre o dispositivo serial/PTY (`921600` bps raw), executa `LinkFrameDecoder`, converte `DecodedUmpMessage -> AudioCommand` e publica na fila `SpscRingBuffer` consumida pelo `FluidSynthEngine` (suportando drivers `alsa`, `pipewire`, `pulseaudio`, `file` WAV e `headless`).

## 2. Parâmetros de Configuração do FluidSynth
- **Taxa de amostragem (`synth.sample-rate`):** `48.000 Hz`.
- **Tamanho de período (`audio.period-size`):** padrão `128` frames (`2,67 ms`), com suporte e teste em `64` frames (`1,33 ms`).
- **Períodos (`audio.periods`):** `2`.
- **Polifonia (`synth.polyphony`):** `64` vozes simultâneas (meta `>= 64` da `OVERVIEW.md`).
- **Drivers suportados:** `Headless` (renderização PCM direta via `fluid_synth_write_float`), `Alsa` (padrão para RPi 5), `PipeWire`, `PulseAudio` e `File` (WAV).
- **Prioridade tempo real:** `FluidSynthEngine::try_enable_sched_fifo(10)` tenta elevar para `SCHED_FIFO` com fallback gracioso sem falha fatal caso falte `CAP_SYS_NICE`.

## 3. Mapeamento UMP (`MT=0x4` e `MT=0x2`) → Comandos do Sintetizador
- `NoteOn` (`velocity > 0`): `vel16 >> 9`, saturado em mínimo `1` para notas muito suaves (`1..511`) a fim de evitar interpretação como `NoteOff`.
- `NoteOn` (`velocity == 0`): convertido para `AudioCommandType::NoteOff`.
- `NoteOff`: `AudioCommandType::NoteOff` (`channel`, `note`).
- `ControlChange` (`CC 7`, `CC 11`, `CC 64`, etc.): `value_32 >> 25` (`0..127`, preservando `0` e `0xFFFFFFFF -> 127`).

## 4. Resultados dos Testes e Síntese Headless
1. **Compilação estrita C++17 (`g++ -std=c++17 -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion -Werror`):** `audio_command.cpp` compilado com **0 warnings / 0 erros**.
2. **Host C++23 (`ctest --test-dir build --output-on-failure`):** **51/51 testes aprovados** em `0.83 sec` (48 anteriores + 3 novos casos em `test_audio_engine.cpp`).
3. **Métricas de síntese headless (`FluidR3_GM.sf2` @ `48 kHz`, `period=128`, `polyphony=64`):**
   - Silêncio inicial: `peak = 0.000000`, `rms = 0.000000` (zero NaN/Inf).
   - `NoteOn` (nota 60, vel 100): `note_peak = 0.0470`, `note_rms = 0.0193`.
   - Acorde polifônico (4 notas + `CC 7 = 100`): `chord_peak = 0.0955` (sem clipping).
   - `NoteOff` + decaimento completo: `tail_rms = 0.000000`.
4. **Loopback PTY ponta a ponta (`openpty` → `LinkFrameDecoder` → `SpscRingBuffer` → `FluidSynthEngine` @ `64` frames):** aprovado, gerando sinal PCM válido a partir de frames COBS + CRC-16.
5. **Sanitizers (`ASan` + `UBSan` + LeakSanitizer, `/tmp/harmonia_san_build`):** **51/51 testes aprovados** em `1.49 sec`, zero vazamentos de memória na criação/destruição do FluidSynth.
6. **Regressão RP2350 (`pico2`, Ninja):** `harmonia_diag.elf` recompilado sem erros ou alterações regressivas.

## 5. Orçamento de Latência Estimado e Carga de CPU
- **Carga de CPU medida no host (FluidSynth headless):** `cpu = 0.388%` (`fluid_synth_get_cpu_load`).
- **Orçamento de latência ponta a ponta estimado (`FEASIBILITY.md` < `10 ms`):**
  - Varredura RP2350 (`1 kHz`): `~0,5–1,0 ms`.
  - Enlace `UART1` (`921.600` bps): `~0,195 ms`.
  - Buffer ALSA/FluidSynth (`2 × 128` @ `48 kHz`): `5,33 ms` (ou `2,67 ms` com `2 × 64` frames).
  - **Total estimado:** `~3,4–6,5 ms` (dentro da meta `< 10 ms`).

## 6. Limitações do Ambiente Host vs. Hardware Físico
- Os testes automatizados no host validam o caminho completo até a geração PCM determinística (sem placa de som ALSA física nem DAC I²S).
- Medições reais de XRUNs no ALSA, comportamento de `SCHED_FIFO` sob carga de UI Qt/QML e latência física tecla → DAC dependem do Raspberry Pi 5 + DAC I²S.

## 7. Checklist de Validação Física em Bancada (Raspberry Pi 5 + DAC I²S)
- [ ] Configurar DAC I²S (ex.: `dtoverlay=hifiberry-dac` ou `pcm5102a`) em `/boot/firmware/config.txt` e confirmar saída em `aplay -l`.
- [ ] Conceder permissão `rtprio` / `memlock` ao usuário em `/etc/security/limits.d/audio.conf` para ativar `SCHED_FIFO`.
- [ ] Executar `./harmonia_synth_host --device /dev/serial0 --driver alsa --period 128` (e testar `--period 64`) conectado ao RP2350.
- [ ] Monitorar `xruns` e medir latência real tecla → saída analógica do DAC com osciloscópio.

## 8. Preparação para a Etapa 09 (Interface Gráfica Qt 6 Quick / QML sobre EGLFS)
- O subsistema `harmonia_audio` já isola a thread de áudio do restante da aplicação. Na Etapa 09, a interface Qt 6 Quick / QML (ADR-005) enviará comandos (`ProgramChange`, `ControlChange` de mixer, seleção de presets/instrumentos) para a mesma arquitetura assíncrona, sem jamais bloquear a thread de áudio.
