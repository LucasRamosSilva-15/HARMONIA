# Relatório da Etapa 09 — Interface Gráfica Embarcada Qt 6 Quick / QML (EGLFS) e Roteamento Dual-SPSC (ADR-004 e ADR-005)

## 1. Arquitetura Dual-SPSC (Opção A) e Isolamento de Threads
- **Orquestrador `SynthSession` (`software/audio/include/harmonia/audio/synth_session.hpp` e `src/synth_session.cpp`):**
  - Mantém duas filas lock-free `SpscRingBuffer<AudioCommand, 1024>` completamente independentes:
    1. **`hw_queue_` (Alta Prioridade — Hardware RP2350):** alimentada exclusivamente pela thread de I/O serial (`UART1` / PTY via `LinkFrameDecoder`), drenada primeiro (`drain_dual_queues`) para garantir latência mínima às teclas físicas.
    2. **`ui_queue_` (Interface Gráfica):** alimentada exclusivamente pela thread principal Qt/QML (`HarmoniaController`), drenada em seguida sem mutexes nem alocação dinâmica.
  - **Telemetria atômica:** `QTimer` a `30 Hz` (`33 ms`) lê contadores `std::atomic` (`activeVoices`, `cpuLoadPercent`, `xrunCount`, `linkConnected`, `linkFramesOk`, `linkCrcErrors`, `linkSeqGaps`, `hwQueueDrops`, `uiQueueDrops`, `cc7Volume`, `cc11Expression`) sem jamais bloquear a thread de áudio.
  - **`AudioCommand` estendido (`software/core/include/harmonia/core/audio_command.hpp`):** adicionados `BankSelect`, `MasterVolume`, `SetReverbLevel` e `SetChorusLevel` mapeados para `fluid_synth_bank_select`, `fluid_synth_set_gain`, `fluid_synth_set_reverb_group_level` e `fluid_synth_set_chorus_group_level`, preservando `std::is_trivially_copyable_v<AudioCommand> == true`.

## 2. Estrutura das Telas QML e Design Tátil (EGLFS Ready)
- **Backend Qt (`software/ui/`):**
  - `HarmoniaController` (`include/harmonia/ui/harmonia_controller.hpp`, `src/harmonia_controller.cpp`)
  - `PresetListModel` (`include/harmonia/ui/preset_list_model.hpp`, `src/preset_list_model.cpp`) com filtro por nome/categoria em tempo real.
  - Executável `harmonia_ui` (`src/main.cpp`) compatível com `QT_QPA_PLATFORM=eglfs` e desktop (`xcb`/`wayland`).
- **Interface QML (`software/ui/qml/`):**
  - Resolução base `800×480` responsiva (5"–7"), tema escuro fosco (`#121519` / `#1A1F26`), bordas `1px`, acentos de alto contraste (âmbar/ciano/esmeralda/vermelho) e alvos de toque `>= 48×48 px`. Sem *blur* dinâmico em tela cheia para manter 60 FPS no EGLFS.
  - **Barra Superior (`Main.qml`):** logotipo `HARMONIA`, timbre ativo, status `UART1 OK` / `SEM LINK`, carga `DSP %`, vozes ativas `X/64` e botão `PANIC` (`All Notes Off`).
  - **Barra Lateral Esquerda (`Main.qml`):** alterna via `StackLayout` entre 4 telas separadas:
    1. `PerformanceView.qml`: seleção rápida `< / >`, indicadores em tempo real (`CC7`, `CC11`, `Pitch Bend`) e teclado virtual tátil com controle de oitava `OCT- / OCT+`.
    2. `InstrumentsView.qml`: lista rolável de bancos/presets do SoundFont com busca e destaque do timbre ativo.
    3. `MixerView.qml`: faders verticais largos para `Master Vol`, `Reverb` e `Chorus`.
    4. `DiagnosticsView.qml`: painel completo **RF08** (`UART1` frames/CRC/gaps, filas `hw_queue`/`ui_queue`, driver/taxa/período/XRUNs do FluidSynth, `SCHED_FIFO` e versões).

## 3. Resultados dos Testes Automatizados (`Catch2`, `Qt6::Test`, QML `offscreen` e Sanitizers)
- **Host C++23 (`ctest --test-dir build --output-on-failure`):** **53/53 testes aprovados** (51 anteriores + `Dual-SPSC concurrent producers` + `harmonia_ui_tests`).
- **`harmonia_ui_tests` (`Qt6::Test` em `QT_QPA_PLATFORM=offscreen`):**
  - `test_controller_presets_mixer_and_audio_generation`: carregou presets de `FluidR3_GM.sf2`, alternou preset, ajustou mixer e disparou `noteOnVirtual(60, 110)` gerando áudio PCM real com zero descartes nas filas.
  - `test_qml_main_loads_and_navigates_without_errors`: carregou `qrc:/harmonia/qml/Main.qml` com **0 warnings/erros QML** e validou navegação nas 4 telas (`navIndex = 0..3`) e teclado virtual.
- **Sanitizers (`ASan` + `UBSan` + LeakSanitizer, `/tmp/harmonia_san_build`):** **53/53 testes aprovados** em `2.08 sec`, zero vazamentos de memória.
- **Regressão RP2350 (`pico2`, Ninja):** `harmonia_diag.elf` compilado sem erros.

## 4. Guia Rápido de Execução (Fedora 44 & EGLFS no Raspberry Pi 5)
- **Desktop Fedora 44 (teclado virtual autônomo):**
  ```bash
  ./build/software/ui/harmonia_ui --soundfont /usr/share/soundfonts/FluidR3_GM.sf2 --driver pipewire --period 128
  ```
- **Raspberry Pi 5 (EGLFS direto no touchscreen + UART1 conectado ao RP2350):**
  ```bash
  QT_QPA_PLATFORM=eglfs QT_QPA_EGLFS_WIDTH=800 QT_QPA_EGLFS_HEIGHT=480 \
    ./build/software/ui/harmonia_ui --device /dev/serial0 --driver alsa --period 128 --soundfont /usr/share/soundfonts/FluidR3_GM.sf2
  ```

## 5. Conclusão do MVP (Etapas 01 a 09) e Próximos Passos (Bancada Física)
- Com a Etapa 09, todo o pipeline de software do MVP do **HARMONIA** está implementado e verificado ponta a ponta:
  - **RP2350:** varredura matricial com anti-ghosting (`1 kHz`), ADC (`100 Hz/ch`, EMA `α=1/4`), codificação UMP (`MT=0x4` / `MT=0x2`), USB MIDI (TinyUSB `0.17.0` Alt 0) e enlace binário `UART1` (`921.600` bps, COBS + CRC-16).
  - **Linux / RPi 5:** receptor `LinkFrameDecoder`, arquitetura lock-free Dual-SPSC, síntese polifônica FluidSynth (`48 kHz`, 64 vozes) e interface touchscreen Qt 6 Quick / QML pronta para EGLFS.
- **Próximos passos em bancada física:** validação elétrica da matriz 1N4148, pedais de expressão em `ADC0/1`, enlace físico `GP4/GP5 ↔ GPIO15/14`, DAC I²S no RPi 5 e tela touchscreen via `EGLFS`.
