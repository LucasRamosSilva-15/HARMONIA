#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
WOKWI_DIR="$ROOT_DIR/hardware/simulation/wokwi"
WOKWI_CLI="${WOKWI_CLI:-/home/lucasramos/bin/wokwi-cli}"
ENV_FILE="${WOKWI_ENV_FILE:-$HOME/.config/harmonia/wokwi.env}"

ELF_PATH="$ROOT_DIR/firmware/rp2350/build/harmonia_diag.elf"
UI_BIN="$ROOT_DIR/build/software/ui/harmonia_ui"

PTY_APP="/tmp/harmonia_uart1_pty"
PTY_BRIDGE="/tmp/harmonia_uart1_bridge_pty"
RFC_PORT="${HARMONIA_RFC2217_PORT:-4000}"

AUDIO_DRIVER="${HARMONIA_AUDIO_DRIVER:-pipewire}"
SOUNDFONT="${HARMONIA_SOUNDFONT:-/usr/share/soundfonts/FluidR3_GM.sf2}"
PERIOD_SIZE="${HARMONIA_PERIOD_SIZE:-128}"

HEADLESS_SMOKE=0
if [[ "${1:-}" == "--headless-smoke" ]]; then
    HEADLESS_SMOKE=1
fi

if [[ ! -f "$ENV_FILE" ]]; then
    echo "[ERRO] Arquivo de credencial Wokwi nao encontrado: $ENV_FILE" >&2
    exit 1
fi
# shellcheck source=/dev/null
source "$ENV_FILE"
if [[ -z "${WOKWI_CLI_TOKEN:-}" ]]; then
    echo "[ERRO] WOKWI_CLI_TOKEN nao definido em $ENV_FILE" >&2
    exit 1
fi

for cmd in "$WOKWI_CLI" socat python3; do
    if ! command -v "$cmd" >/dev/null 2>&1; then
        echo "[ERRO] Ferramenta obrigatoria ausente: $cmd" >&2
        exit 1
    fi
done

if [[ ! -f "$ELF_PATH" ]]; then
    echo "[ERRO] Firmware RP2350 nao encontrado em $ELF_PATH. Compile firmware/rp2350 primeiro." >&2
    exit 1
fi
if [[ ! -x "$UI_BIN" ]]; then
    echo "[ERRO] Binario harmonia_ui nao encontrado em $UI_BIN. Execute cmake --build build -j." >&2
    exit 1
fi

SOCAT_PID=""
BRIDGE_PID=""
WOKWI_PID=""
UI_PID=""

cleanup() {
    local rc=$?
    for pid in "$UI_PID" "$BRIDGE_PID" "$WOKWI_PID" "$SOCAT_PID"; do
        if [[ -n "$pid" ]] && kill -0 "$pid" 2>/dev/null; then
            kill "$pid" 2>/dev/null || true
            wait "$pid" 2>/dev/null || true
        fi
    done
    rm -f "$PTY_APP" "$PTY_BRIDGE"
    exit "$rc"
}
trap cleanup EXIT INT TERM

rm -f "$PTY_APP" "$PTY_BRIDGE"
socat -d -d "pty,raw,echo=0,link=$PTY_APP" "pty,raw,echo=0,link=$PTY_BRIDGE" >/tmp/harmonia_socat.log 2>&1 &
SOCAT_PID=$!

for _ in $(seq 1 40); do
    if [[ -e "$PTY_APP" && -e "$PTY_BRIDGE" ]]; then
        break
    fi
    sleep 0.05
done

if [[ ! -e "$PTY_APP" || ! -e "$PTY_BRIDGE" ]]; then
    echo "[ERRO] Falha ao criar PTY via socat." >&2
    exit 1
fi

if [[ "$HEADLESS_SMOKE" -eq 1 ]]; then
    "$WOKWI_CLI" "$WOKWI_DIR" \
        --diagram-file diagram.uart1_bridge.json \
        --scenario scenario_uart1_smoke.yaml \
        --timeout 25000 >/tmp/harmonia_wokwi_uart1.log 2>&1 &
    WOKWI_PID=$!

    python3 "$ROOT_DIR/scripts/rfc2217_pty_bridge.py" "$PTY_BRIDGE" "$RFC_PORT" >/tmp/harmonia_rfc_bridge.log 2>&1 &
    BRIDGE_PID=$!

    QT_QPA_PLATFORM=offscreen "$UI_BIN" \
        --device "$PTY_APP" \
        --soundfont "$SOUNDFONT" \
        --driver headless \
        --period "$PERIOD_SIZE" \
        --smoke-ms 12000 | tee /tmp/harmonia_ui_smoke.log

    if ! grep -q "\[UI_SMOKE\]" /tmp/harmonia_ui_smoke.log; then
        echo "[FAIL] harmonia_ui nao emitiu [UI_SMOKE]." >&2
        exit 1
    fi

    FRAMES_OK=$(sed -n 's/.*link_frames_ok=\([0-9]*\).*/\1/p' /tmp/harmonia_ui_smoke.log | tail -n1)
    CRC_ERR=$(sed -n 's/.*link_crc_err=\([0-9]*\).*/\1/p' /tmp/harmonia_ui_smoke.log | tail -n1)
    if [[ -z "$FRAMES_OK" || "$FRAMES_OK" -le 0 || "$CRC_ERR" -ne 0 ]]; then
        echo "[FAIL] Validacao falhou: link_frames_ok=$FRAMES_OK link_crc_err=$CRC_ERR" >&2
        exit 1
    fi
    echo "[PASS] Ponte Wokwi UART1 <-> PTY <-> harmonia_ui validada: frames_ok=$FRAMES_OK crc_err=$CRC_ERR"
else
    echo "[INFO] Iniciando Wokwi RP2350 (UART1 GP4/GP5 -> RFC2217:$RFC_PORT -> $PTY_APP)..."
    "$WOKWI_CLI" "$WOKWI_DIR" \
        --diagram-file diagram.uart1_bridge.json \
        --timeout 3600000 >/tmp/harmonia_wokwi_uart1.log 2>&1 &
    WOKWI_PID=$!

    python3 "$ROOT_DIR/scripts/rfc2217_pty_bridge.py" "$PTY_BRIDGE" "$RFC_PORT" >/tmp/harmonia_rfc_bridge.log 2>&1 &
    BRIDGE_PID=$!

    "$UI_BIN" \
        --device "$PTY_APP" \
        --soundfont "$SOUNDFONT" \
        --driver "$AUDIO_DRIVER" \
        --period "$PERIOD_SIZE"
fi