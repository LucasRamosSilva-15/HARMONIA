import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ApplicationWindow {
    id: root
    visible: true
    width: 800
    height: 480
    minimumWidth: 800
    minimumHeight: 480
    title: "HARMONIA — Digital Autonomous Synthesizer"
    color: "#121519"

    property int navIndex: 0

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        // Barra Superior (Status Header)
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 58
            color: "#181C22"
            border.color: "#2A313C"
            border.width: 1

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 14
                anchors.rightMargin: 12
                spacing: 12

                // Logo / Titulo
                Rectangle {
                    Layout.preferredWidth: 112
                    Layout.preferredHeight: 36
                    radius: 6
                    color: "#0F1216"
                    border.color: "#F59E0B"
                    border.width: 1
                    Text {
                        anchors.centerIn: parent
                        text: "HARMONIA"
                        color: "#F59E0B"
                        font.pixelSize: 15
                        font.bold: true
                        font.letterSpacing: 1.5
                    }
                }

                // Timbre ativo
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 1
                    Text {
                        text: "TIMBRE ATIVO"
                        color: "#7C8798"
                        font.pixelSize: 10
                        font.bold: true
                    }
                    Text {
                        text: harmoniaCtrl ? (harmoniaCtrl.currentPresetName + " (B" + harmoniaCtrl.currentBank + ":P" + harmoniaCtrl.currentProgram + ")") : "--"
                        color: "#F3F4F6"
                        font.pixelSize: 15
                        font.bold: true
                        elide: Text.ElideRight
                        Layout.fillWidth: true
                    }
                }

                // Status UART1 RP2350
                Rectangle {
                    Layout.preferredWidth: 118
                    Layout.preferredHeight: 34
                    radius: 5
                    color: "#0F1216"
                    border.color: (harmoniaCtrl && harmoniaCtrl.linkConnected) ? "#10B981" : "#4B5563"
                    border.width: 1
                    Row {
                        anchors.centerIn: parent
                        spacing: 6
                        Rectangle {
                            width: 8; height: 8; radius: 4
                            anchors.verticalCenter: parent.verticalCenter
                            color: (harmoniaCtrl && harmoniaCtrl.linkConnected) ? "#10B981" : "#EF4444"
                        }
                        Text {
                            text: (harmoniaCtrl && harmoniaCtrl.linkConnected) ? "UART1 OK" : "SEM LINK"
                            color: "#E5E7EB"
                            font.pixelSize: 11
                            font.bold: true
                        }
                    }
                }

                // DSP CPU % & Vozes
                Rectangle {
                    Layout.preferredWidth: 144
                    Layout.preferredHeight: 36
                    radius: 5
                    color: "#0F1216"
                    border.color: "#2A313C"
                    border.width: 1
                    Column {
                        anchors.centerIn: parent
                        spacing: 2
                        Text {
                            text: "DSP " + (harmoniaCtrl ? harmoniaCtrl.cpuLoadPercent.toFixed(1) : "0.0") + "% | Vozes " + (harmoniaCtrl ? harmoniaCtrl.activeVoices : 0) + "/64"
                            color: "#22D3EE"
                            font.pixelSize: 11
                            font.bold: true
                        }
                        Rectangle {
                            width: 124; height: 4; radius: 2; color: "#1F2937"
                            Rectangle {
                                width: Math.min(124, Math.max(2, (harmoniaCtrl ? harmoniaCtrl.cpuLoadPercent : 0) * 1.24))
                                height: 4; radius: 2; color: "#22D3EE"
                            }
                        }
                    }
                }

                // Botao PANIC (All Notes Off)
                Rectangle {
                    id: panicBtn
                    Layout.preferredWidth: 92
                    Layout.preferredHeight: 48
                    radius: 6
                    color: panicMouse.pressed ? "#991B1B" : "#DC2626"
                    border.color: "#FCA5A5"
                    border.width: 1
                    Text {
                        anchors.centerIn: parent
                        text: "PANIC"
                        color: "#FFFFFF"
                        font.pixelSize: 13
                        font.bold: true
                    }
                    MouseArea {
                        id: panicMouse
                        anchors.fill: parent
                        onClicked: if (harmoniaCtrl) harmoniaCtrl.panicAllNotesOff()
                    }
                }
            }
        }

        // Corpo: Barra Lateral + StackLayout de Telas
        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 0

            // Barra Lateral Esquerda (Navigation Rail)
            Rectangle {
                Layout.preferredWidth: 110
                Layout.fillHeight: true
                color: "#161A20"
                border.color: "#2A313C"
                border.width: 1

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 8
                    spacing: 10

                    Repeater {
                        model: [
                            { code: "EXEC", label: "Execucao" },
                            { code: "TIMB", label: "Timbres" },
                            { code: "MIX",  label: "Mixer" },
                            { code: "DIAG", label: "Sistema" }
                        ]
                        delegate: Rectangle {
                            required property int index
                            required property var modelData
                            Layout.fillWidth: true
                            Layout.preferredHeight: 74
                            radius: 8
                            color: root.navIndex === index ? "#232A35" : "#1A1F26"
                            border.color: root.navIndex === index ? "#F59E0B" : "#2D3542"
                            border.width: root.navIndex === index ? 2 : 1

                            Column {
                                anchors.centerIn: parent
                                spacing: 4
                                Text {
                                    anchors.horizontalCenter: parent.horizontalCenter
                                    text: modelData.code
                                    color: root.navIndex === index ? "#F59E0B" : "#9CA3AF"
                                    font.pixelSize: 15
                                    font.bold: true
                                }
                                Text {
                                    anchors.horizontalCenter: parent.horizontalCenter
                                    text: modelData.label
                                    color: root.navIndex === index ? "#F3F4F6" : "#9CA3AF"
                                    font.pixelSize: 11
                                }
                            }

                            MouseArea {
                                anchors.fill: parent
                                onClicked: root.navIndex = index
                            }
                        }
                    }

                    Item { Layout.fillHeight: true }
                }
            }

            // Area de Conteudo (4 Telas Separadas)
            StackLayout {
                id: viewStack
                Layout.fillWidth: true
                Layout.fillHeight: true
                currentIndex: root.navIndex

                PerformanceView { objectName: "performanceView" }
                InstrumentsView { objectName: "instrumentsView" }
                MixerView { objectName: "mixerView" }
                DiagnosticsView { objectName: "diagnosticsView" }
            }
        }
    }
}