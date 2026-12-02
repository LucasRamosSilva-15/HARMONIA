# Relatório da Etapa 09.1 — Ponte de Simulação Integrada no Fedora (Wokwi RP2350 UART1 ↔ PTY ↔ harmonia_ui)

## 1. Mecanismo de Roteamento Exclusivo da `UART1` (`GP4`/`GP5`) no Wokwi
- **`hardware/simulation/wokwi/wokwi.toml`:** configurado `rfc2217ServerPort = 4000` para expor o canal `$serialMonitor` via servidor TCP RFC2217 do `wokwi-cli v0.29.1`.
- **`hardware/simulation/wokwi/diagram.uart1_bridge.json`:** cópia exata de `diagram.json` substituindo apenas a ligação de `$serialMonitor` de `GP0`/`GP1` (`UART0`) para **`GP4`/`GP5` (`UART1`)**.
  - Dessa forma, os cenários padrão (`diagram.json`) continuam recebendo exclusivamente os logs textuais da `UART0`, enquanto a simulação integrada (`--diagram-file diagram.uart1_bridge.json`) encaminha **exclusivamente** os quadros binários COBS + CRC-16 da `UART1` sem contaminação por texto de diagnóstico.
- **`scripts/rfc2217_pty_bridge.py` + `socat`:** o `socat` cria o par de pseudoterminais POSIX (`/tmp/harmonia_uart1_pty` ↔ `/tmp/harmonia_uart1_bridge_pty`), e `rfc2217_pty_bridge.py` (usando `pyserial 3.5` `rfc2217://127.0.0.1:4000`) decodifica o protocolo Telnet/RFC2217 (`0xFF`) mantendo transparência binária bit-a-bit até o `harmonia_ui`.

## 2. Uso Interativo no Fedora 44 (`scripts/run_integrated_sim.sh`)
```bash
./scripts/run_integrated_sim.sh
```
- Carrega `WOKWI_CLI_TOKEN` de `$HOME/.config/harmonia/wokwi.env`, cria o PTY `/tmp/harmonia_uart1_pty`, inicia o `wokwi-cli` em `UART1` e abre o `harmonia_ui` conectado via `--device /tmp/harmonia_uart1_pty` (driver `pipewire` por padrão, ajustável via `HARMONIA_AUDIO_DRIVER` e `HARMONIA_SOUNDFONT`).
- **O que observar nas telas:**
  - **`DiagnosticsView`:** indicador `CONECTADO`, incremento contínuo de `Frames OK`, `Erros CRC-16: 0`, `Descartes Hardware: 0`.
  - **`PerformanceView`:** indicador `UART1 OK` na barra superior, atualização de `Ultima Nota`, barras `CC7 VOL` e `CC11 EXP` ao girar `pot1`/`pot2`, além do teclado virtual funcional.

## 3. Resultados dos Testes e Regressões
1. **Teste integrado automatizado (`./scripts/run_integrated_sim.sh --headless-smoke`):**
   - Executou `wokwi-cli` com `diagram.uart1_bridge.json` + `scenario_uart1_smoke.yaml`, ponte `rfc2217_pty_bridge.py` + `socat` e `harmonia_ui` (`QT_QPA_PLATFORM=offscreen --driver headless --smoke-ms 12000`):
   - Saída comprovada:
     `[UI_SMOKE] link_connected=1 link_frames_ok=6 link_crc_err=0 link_seq_gaps=2 hw_drops=0 ui_drops=0`
     `[PASS] Ponte Wokwi UART1 <-> PTY <-> harmonia_ui validada: frames_ok=6 crc_err=0`
2. **Wokwi Lint:** `diagram.json` e `diagram.uart1_bridge.json` retornaram `✓ No issues found`.
3. **Regressões Wokwi (`UART0`):**
   - `scenario_ump.yaml` + `verify_ump_log.py`: `Scenario completed successfully` (`exit 0`, `[PASS]`).
   - `scenario.yaml` + `verify_wokwi_log.py`: `Scenario completed successfully` (`exit 0`, `Fases=20/20`, `[PASS]`).
4. **Host CTest (`ctest --test-dir build --output-on-failure`):** **53/53 testes aprovados** em `0.84 sec`.

## 4. Limitações Conhecidas
- A simulação em nuvem do Wokwi executa mais lenta que o tempo real em *wall-clock* (~10–15×), o que aumenta a latência percebida no uso interativo em comparação ao hardware físico RP2350 ↔ RPi 5.
- Os 2 frames iniciais de ADC emitidos logo no boot do RP2350 podem ocorrer antes da conclusão do handshake TCP RFC2217 (`link_seq_gaps=2` observado no smoke test), sem impacto nos frames subsequentes (`crc_err=0`).

## 5. Revisão Etapa 09.2 — Correção de Layout Responsivo (`PerformanceView.qml` @ 800×480)
- **Problema corrigido:** Em `800×480`, o bloco superior de `PerformanceView.qml` não tinha `Layout.maximumHeight` e os textos sem `elide` comprimiam o teclado virtual na borda inferior.
- **Solução aplicada (`software/ui/qml/PerformanceView.qml`):** Bloco superior limitado a `142 px` (`maximumHeight: 152`), painel do teclado com `Layout.minimumHeight: 185` e `Layout.fillHeight: true`, adicionando teclas pretas (`#14181F`) e brancas (`#E6EBF2`) com estado pressionado em ciano/âmbar.
- **Validação (`test_ui_controller.cpp` + `QQuickWindow::grabWindow()`):** `53/53` testes aprovados no CTest (`0` warnings QML), coordenadas verificadas (`y + height <= 480.0`, `kb_keys->height() >= 150.0`) e captura `/tmp/harmonia_perf_800x480.png` inspecionada visualmente sem cortes.
