import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: perfRoot
    property int baseOctave: 4 // C4 = 60

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 12
        spacing: 12

        // Linha 1: Seletor rapido de Timbre + Indicadores CC/Pitch
        RowLayout {
            Layout.fillWidth: true
            Layout.preferredHeight: 130
            spacing: 12

            // Painel de Timbre
            Rectangle {
                Layout.fillWidth: true
                Layout.fillHeight: true
                radius: 8
                color: "#1A1F26"
                border.color: "#2D3542"
                border.width: 1

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 12
                    spacing: 8

                    Text {
                        text: "SELECAO RAPIDA DE TIMBRE"
                        color: "#7C8798"
                        font.pixelSize: 11
                        font.bold: true
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 10

                        Rectangle {
                            Layout.preferredWidth: 64
                            Layout.preferredHeight: 56
                            radius: 6
                            color: prevMa.pressed ? "#2C3442" : "#222831"
                            border.color: "#3D4655"
                            Text {
                                anchors.centerIn: parent
                                text: "<"
                                color: "#F59E0B"
                                font.pixelSize: 22
                                font.bold: true
                            }
                            MouseArea {
                                id: prevMa
                                anchors.fill: parent
                                onClicked: if (harmoniaCtrl) harmoniaCtrl.prevPreset()
                            }
                        }

                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 2
                            Text {
                                text: harmoniaCtrl ? harmoniaCtrl.currentPresetName : "--"
                                color: "#FFFFFF"
                                font.pixelSize: 18
                                font.bold: true
                                elide: Text.ElideRight
                                Layout.fillWidth: true
                            }
                            Text {
                                text: "Bank " + (harmoniaCtrl ? harmoniaCtrl.currentBank : 0) + "  |  Program " + (harmoniaCtrl ? harmoniaCtrl.currentProgram : 0) + "  |  Ultima Nota: " + (harmoniaCtrl ? harmoniaCtrl.lastNoteName : "--")
                                color: "#9CA3AF"
                                font.pixelSize: 12
                            }
                        }

                        Rectangle {
                            Layout.preferredWidth: 64
                            Layout.preferredHeight: 56
                            radius: 6
                            color: nextMa.pressed ? "#2C3442" : "#222831"
                            border.color: "#3D4655"
                            Text {
                                anchors.centerIn: parent
                                text: ">"
                                color: "#F59E0B"
                                font.pixelSize: 22
                                font.bold: true
                            }
                            MouseArea {
                                id: nextMa
                                anchors.fill: parent
                                onClicked: if (harmoniaCtrl) harmoniaCtrl.nextPreset()
                            }
                        }
                    }
                }
            }

            // Painel de Controles em Tempo Real (CC7, CC11, Pitch)
            Rectangle {
                Layout.preferredWidth: 260
                Layout.fillHeight: true
                radius: 8
                color: "#1A1F26"
                border.color: "#2D3542"
                border.width: 1

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 12
                    spacing: 8

                    Text {
                        text: "CONTROLES CONTINUOS"
                        color: "#7C8798"
                        font.pixelSize: 11
                        font.bold: true
                    }

                    // CC 7 Volume
                    RowLayout {
                        Layout.fillWidth: true
                        Text { text: "CC7 VOL"; color: "#D1D5DB"; font.pixelSize: 11; Layout.preferredWidth: 64 }
                        Rectangle {
                            Layout.fillWidth: true; Layout.preferredHeight: 10; radius: 5; color: "#0F1216"
                            Rectangle {
                                width: parent.width * ((harmoniaCtrl ? harmoniaCtrl.cc7Volume : 100) / 127.0)
                                height: parent.height; radius: 5; color: "#10B981"
                            }
                        }
                        Text { text: harmoniaCtrl ? harmoniaCtrl.cc7Volume : 100; color: "#10B981"; font.pixelSize: 11; Layout.preferredWidth: 28 }
                    }

                    // CC 11 Expression
                    RowLayout {
                        Layout.fillWidth: true
                        Text { text: "CC11 EXP"; color: "#D1D5DB"; font.pixelSize: 11; Layout.preferredWidth: 64 }
                        Rectangle {
                            Layout.fillWidth: true; Layout.preferredHeight: 10; radius: 5; color: "#0F1216"
                            Rectangle {
                                width: parent.width * ((harmoniaCtrl ? harmoniaCtrl.cc11Expression : 127) / 127.0)
                                height: parent.height; radius: 5; color: "#22D3EE"
                            }
                        }
                        Text { text: harmoniaCtrl ? harmoniaCtrl.cc11Expression : 127; color: "#22D3EE"; font.pixelSize: 11; Layout.preferredWidth: 28 }
                    }

                    // Pitch Bend
                    RowLayout {
                        Layout.fillWidth: true
                        Text { text: "PITCH"; color: "#D1D5DB"; font.pixelSize: 11; Layout.preferredWidth: 64 }
                        Rectangle {
                            Layout.fillWidth: true; Layout.preferredHeight: 10; radius: 5; color: "#0F1216"
                            Rectangle {
                                width: 14; height: 10; radius: 5; color: "#F59E0B"
                                x: (parent.width - width) * (0.5 + 0.5 * (harmoniaCtrl ? harmoniaCtrl.pitchBendNormalized : 0.0))
                            }
                        }
                    }
                }
            }
        }

        // Linha 2: Teclado Musical Virtual Tátil
        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            radius: 8
            color: "#1A1F26"
            border.color: "#2D3542"
            border.width: 1

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 12
                spacing: 8

                RowLayout {
                    Layout.fillWidth: true
                    Text {
                        text: "TECLADO VIRTUAL (C" + perfRoot.baseOctave + " - C" + (perfRoot.baseOctave + 1) + ")"
                        color: "#7C8798"
                        font.pixelSize: 11
                        font.bold: true
                        Layout.fillWidth: true
                    }

                    Rectangle {
                        Layout.preferredWidth: 52; Layout.preferredHeight: 40; radius: 5; color: "#222831"; border.color: "#3D4655"
                        Text { anchors.centerIn: parent; text: "OCT-"; color: "#F3F4F6"; font.pixelSize: 12; font.bold: true }
                        MouseArea { anchors.fill: parent; onClicked: if (perfRoot.baseOctave > 1) perfRoot.baseOctave-- }
                    }
                    Rectangle {
                        Layout.preferredWidth: 52; Layout.preferredHeight: 40; radius: 5; color: "#222831"; border.color: "#3D4655"
                        Text { anchors.centerIn: parent; text: "OCT+"; color: "#F3F4F6"; font.pixelSize: 12; font.bold: true }
                        MouseArea { anchors.fill: parent; onClicked: if (perfRoot.baseOctave < 7) perfRoot.baseOctave++ }
                    }
                }

                // Teclas brancas (C D E F G A B C)
                RowLayout {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    spacing: 4

                    Repeater {
                        model: [0, 2, 4, 5, 7, 9, 11, 12]
                        delegate: Rectangle {
                            required property int modelData
                            readonly property int midiNote: (perfRoot.baseOctave + 1) * 12 + modelData
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            radius: 6
                            color: keyMa.pressed ? "#FDE68A" : "#E5E7EB"
                            border.color: keyMa.pressed ? "#F59E0B" : "#9CA3AF"
                            border.width: 2

                            Text {
                                anchors.bottom: parent.bottom
                                anchors.bottomMargin: 8
                                anchors.horizontalCenter: parent.horizontalCenter
                                text: "N" + midiNote
                                color: "#1F2937"
                                font.pixelSize: 11
                                font.bold: true
                            }

                            MouseArea {
                                id: keyMa
                                anchors.fill: parent
                                onPressed: if (harmoniaCtrl) harmoniaCtrl.noteOnVirtual(midiNote, 108)
                                onReleased: if (harmoniaCtrl) harmoniaCtrl.noteOffVirtual(midiNote)
                                onCanceled: if (harmoniaCtrl) harmoniaCtrl.noteOffVirtual(midiNote)
                            }
                        }
                    }
                }
            }
        }
    }
}