import QtQuick
import QtQuick.Layouts

Item {
    GridLayout {
        anchors.fill: parent
        anchors.margins: 14
        columns: 2
        rowSpacing: 12
        columnSpacing: 12

        // Bloco 1: Enlace Serial RP2350 (UART1)
        Rectangle {
            Layout.fillWidth: true; Layout.fillHeight: true; radius: 8
            color: "#1A1F26"; border.color: "#2D3542"; border.width: 1
            ColumnLayout {
                anchors.fill: parent; anchors.margins: 14; spacing: 6
                Text { text: "ENLACE INTERNO RP2350 (UART1 921.600 bps)"; color: "#F59E0B"; font.pixelSize: 12; font.bold: true }
                Text { text: "Status: " + ((harmoniaCtrl && harmoniaCtrl.linkConnected) ? "CONECTADO" : "DESCONECTADO"); color: "#F3F4F6"; font.pixelSize: 14 }
                Text { text: "Frames OK: " + (harmoniaCtrl ? harmoniaCtrl.linkFramesOk : 0); color: "#10B981"; font.pixelSize: 13 }
                Text { text: "Erros CRC-16: " + (harmoniaCtrl ? harmoniaCtrl.linkCrcErrors : 0); color: "#E5E7EB"; font.pixelSize: 13 }
                Text { text: "Saltos de Seq: " + (harmoniaCtrl ? harmoniaCtrl.linkSeqGaps : 0); color: "#E5E7EB"; font.pixelSize: 13 }
                Item { Layout.fillHeight: true }
            }
        }

        // Bloco 2: Motor de Audio FluidSynth
        Rectangle {
            Layout.fillWidth: true; Layout.fillHeight: true; radius: 8
            color: "#1A1F26"; border.color: "#2D3542"; border.width: 1
            ColumnLayout {
                anchors.fill: parent; anchors.margins: 14; spacing: 6
                Text { text: "MOTOR DE AUDIO (FLUIDSYNTH)"; color: "#22D3EE"; font.pixelSize: 12; font.bold: true }
                Text { text: "Driver: " + (harmoniaCtrl ? harmoniaCtrl.audioDriverName : "--"); color: "#F3F4F6"; font.pixelSize: 14 }
                Text { text: "Taxa / Buffer: " + (harmoniaCtrl ? harmoniaCtrl.sampleRate : 48000) + " Hz / " + (harmoniaCtrl ? harmoniaCtrl.periodSize : 128) + " frames"; color: "#E5E7EB"; font.pixelSize: 13 }
                Text { text: "Carga DSP: " + (harmoniaCtrl ? harmoniaCtrl.cpuLoadPercent.toFixed(2) : "0.00") + "%"; color: "#E5E7EB"; font.pixelSize: 13 }
                Text { text: "Vozes Ativas: " + (harmoniaCtrl ? harmoniaCtrl.activeVoices : 0) + " / 64 | XRUNs: " + (harmoniaCtrl ? harmoniaCtrl.xrunCount : 0); color: "#E5E7EB"; font.pixelSize: 13 }
                Item { Layout.fillHeight: true }
            }
        }

        // Bloco 3: Filas Lock-Free Dual-SPSC
        Rectangle {
            Layout.fillWidth: true; Layout.fillHeight: true; radius: 8
            color: "#1A1F26"; border.color: "#2D3542"; border.width: 1
            ColumnLayout {
                anchors.fill: parent; anchors.margins: 14; spacing: 6
                Text { text: "FILAS LOCK-FREE (DUAL-SPSC ADR-004)"; color: "#10B981"; font.pixelSize: 12; font.bold: true }
                Text { text: "Descartes Hardware (hw_queue): " + (harmoniaCtrl ? harmoniaCtrl.hwQueueDrops : 0); color: "#E5E7EB"; font.pixelSize: 13 }
                Text { text: "Descartes Interface (ui_queue): " + (harmoniaCtrl ? harmoniaCtrl.uiQueueDrops : 0); color: "#E5E7EB"; font.pixelSize: 13 }
                Text { text: "Prioridade SCHED_FIFO: " + ((harmoniaCtrl && harmoniaCtrl.schedFifoActive) ? "ATIVA" : "PADRAO"); color: "#E5E7EB"; font.pixelSize: 13 }
                Item { Layout.fillHeight: true }
            }
        }

        // Bloco 4: Sistema & Versoes
        Rectangle {
            Layout.fillWidth: true; Layout.fillHeight: true; radius: 8
            color: "#1A1F26"; border.color: "#2D3542"; border.width: 1
            ColumnLayout {
                anchors.fill: parent; anchors.margins: 14; spacing: 6
                Text { text: "SISTEMA & VERSOES (RF08)"; color: "#9CA3AF"; font.pixelSize: 12; font.bold: true }
                Text { text: "Aplicacao: " + (harmoniaCtrl ? harmoniaCtrl.appVersion : "--"); color: "#F3F4F6"; font.pixelSize: 14 }
                Text { text: "Backend: Qt 6 Quick / EGLFS Ready"; color: "#E5E7EB"; font.pixelSize: 13 }
                Text { text: "Protocolo: UMP MIDI 2.0 + COBS/CRC-16"; color: "#E5E7EB"; font.pixelSize: 13 }
                Item { Layout.fillHeight: true }
            }
        }
    }
}