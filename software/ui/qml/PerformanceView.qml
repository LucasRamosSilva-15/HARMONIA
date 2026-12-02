import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: perfRoot
    property int baseOctave: 4 // C4 = 60

    ColumnLayout {
        id: mainCol
        anchors.fill: parent
        anchors.margins: 10
        spacing: 8

        // Linha 1: Seletor rapido de Timbre + Controles Continuos (~142 px)
        RowLayout {
            id: topRow
            objectName: "perfTopRow"
            Layout.fillWidth: true
            Layout.preferredHeight: 142
            Layout.maximumHeight: 152
            spacing: 10

            // Painel de Timbre (Esquerda)
            Rectangle {
                Layout.fillWidth: true
                Layout.fillHeight: true
                radius: 8
                color: "#1A1F26"
                border.color: "#2D3542"
                border.width: 1

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 10
                    spacing: 6

                    Text {
                        text: "SELECAO RAPIDA DE TIMBRE"
                        color: "#7C8798"
                        font.pixelSize: 10
                        font.bold: true
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        spacing: 8

                        Rectangle {
                            Layout.preferredWidth: 56
                            Layout.preferredHeight: 52
                            radius: 6
                            color: prevMa.pressed ? "#2C3442" : "#222831"
                            border.color: prevMa.pressed ? "#F59E0B" : "#3D4655"
                            border.width: 1
                            Text {
                                anchors.centerIn: parent
                                text: "<"
                                color: "#F59E0B"
                                font.pixelSize: 20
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
                            spacing: 3
                            Text {
                                text: harmoniaCtrl ? harmoniaCtrl.currentPresetName : "--"
                                color: "#FFFFFF"
                                font.pixelSize: 16
                                font.bold: true
                                elide: Text.ElideRight
                                Layout.fillWidth: true
                            }
                            Text {
                                text: "Bank " + (harmoniaCtrl ? harmoniaCtrl.currentBank : 0) + "  |  Prog " + (harmoniaCtrl ? harmoniaCtrl.currentProgram : 0)
                                color: "#22D3EE"
                                font.pixelSize: 11
                                font.bold: true
                                elide: Text.ElideRight
                                Layout.fillWidth: true
                            }
                            Text {
                                text: "Ultima Nota: " + (harmoniaCtrl ? harmoniaCtrl.lastNoteName : "--")
                                color: "#9CA3AF"
                                font.pixelSize: 11
                                elide: Text.ElideRight
                                Layout.fillWidth: true
                            }
                        }

                        Rectangle {
                            Layout.preferredWidth: 56
                            Layout.preferredHeight: 52
                            radius: 6
                            color: nextMa.pressed ? "#2C3442" : "#222831"
                            border.color: nextMa.pressed ? "#F59E0B" : "#3D4655"
                            border.width: 1
                            Text {
                                anchors.centerIn: parent
                                text: ">"
                                color: "#F59E0B"
                                font.pixelSize: 20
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

            // Painel de Controles em Tempo Real (Direita)
            Rectangle {
                Layout.preferredWidth: 256
                Layout.fillHeight: true
                radius: 8
                color: "#1A1F26"
                border.color: "#2D3542"
                border.width: 1

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 10
                    spacing: 8

                    Text {
                        text: "CONTROLES CONTINUOS"
                        color: "#7C8798"
                        font.pixelSize: 10
                        font.bold: true
                    }

                    // CC 7 Volume
                    RowLayout {
                        Layout.fillWidth: true
                        Text { text: "CC7 VOL"; color: "#D1D5DB"; font.pixelSize: 11; Layout.preferredWidth: 60 }
                        Rectangle {
                            Layout.fillWidth: true; Layout.preferredHeight: 10; radius: 5; color: "#0F1216"
                            border.color: "#252B36"; border.width: 1
                            Rectangle {
                                width: parent.width * ((harmoniaCtrl ? harmoniaCtrl.cc7Volume : 100) / 127.0)
                                height: parent.height; radius: 5; color: "#10B981"
                            }
                        }
                        Text { text: harmoniaCtrl ? harmoniaCtrl.cc7Volume : 100; color: "#10B981"; font.pixelSize: 11; Layout.preferredWidth: 26; horizontalAlignment: Text.AlignRight }
                    }

                    // CC 11 Expression
                    RowLayout {
                        Layout.fillWidth: true
                        Text { text: "CC11 EXP"; color: "#D1D5DB"; font.pixelSize: 11; Layout.preferredWidth: 60 }
                        Rectangle {
                            Layout.fillWidth: true; Layout.preferredHeight: 10; radius: 5; color: "#0F1216"
                            border.color: "#252B36"; border.width: 1
                            Rectangle {
                                width: parent.width * ((harmoniaCtrl ? harmoniaCtrl.cc11Expression : 127) / 127.0)
                                height: parent.height; radius: 5; color: "#22D3EE"
                            }
                        }
                        Text { text: harmoniaCtrl ? harmoniaCtrl.cc11Expression : 127; color: "#22D3EE"; font.pixelSize: 11; Layout.preferredWidth: 26; horizontalAlignment: Text.AlignRight }
                    }

                    // Pitch Bend
                    RowLayout {
                        Layout.fillWidth: true
                        Text { text: "PITCH"; color: "#D1D5DB"; font.pixelSize: 11; Layout.preferredWidth: 60 }
                        Rectangle {
                            Layout.fillWidth: true; Layout.preferredHeight: 10; radius: 5; color: "#0F1216"
                            border.color: "#252B36"; border.width: 1
                            Rectangle {
                                width: 14; height: 10; radius: 5; color: "#F59E0B"
                                x: (parent.width - width) * (0.5 + 0.5 * (harmoniaCtrl ? harmoniaCtrl.pitchBendNormalized : 0.0))
                            }
                        }
                        Text { text: "0"; color: "#F59E0B"; font.pixelSize: 11; Layout.preferredWidth: 26; horizontalAlignment: Text.AlignRight }
                    }

                    Item { Layout.fillHeight: true }
                }
            }
        }

        // Linha 2: Teclado Musical Virtual Tatil (Brancas + Pretas, 100% visivel em 800x480)
        Rectangle {
            id: keyboardPanel
            objectName: "perfKeyboardPanel"
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.minimumHeight: 185
            radius: 8
            color: "#1A1F26"
            border.color: "#2D3542"
            border.width: 1

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 10
                spacing: 6

                RowLayout {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 40
                    spacing: 8

                    Text {
                        text: "TECLADO VIRTUAL  |  OITAVA C" + perfRoot.baseOctave + " - C" + (perfRoot.baseOctave + 1)
                        color: "#7C8798"
                        font.pixelSize: 11
                        font.bold: true
                        Layout.fillWidth: true
                    }

                    Rectangle {
                        Layout.preferredWidth: 56; Layout.preferredHeight: 40; radius: 6
                        color: octMinusMa.pressed ? "#2C3442" : "#222831"
                        border.color: octMinusMa.pressed ? "#22D3EE" : "#3D4655"
                        border.width: 1
                        Text { anchors.centerIn: parent; text: "OCT-"; color: "#F3F4F6"; font.pixelSize: 12; font.bold: true }
                        MouseArea { id: octMinusMa; anchors.fill: parent; onClicked: if (perfRoot.baseOctave > 1) perfRoot.baseOctave-- }
                    }
                    Rectangle {
                        Layout.preferredWidth: 56; Layout.preferredHeight: 40; radius: 6
                        color: octPlusMa.pressed ? "#2C3442" : "#222831"
                        border.color: octPlusMa.pressed ? "#22D3EE" : "#3D4655"
                        border.width: 1
                        Text { anchors.centerIn: parent; text: "OCT+"; color: "#F3F4F6"; font.pixelSize: 12; font.bold: true }
                        MouseArea { id: octPlusMa; anchors.fill: parent; onClicked: if (perfRoot.baseOctave < 7) perfRoot.baseOctave++ }
                    }
                }

                // Area do Piano (Brancas + Pretas sobrepostas)
                Item {
                    id: kbArea
                    objectName: "perfKeyboardKeysArea"
                    Layout.fillWidth: true
                    Layout.fillHeight: true

                    // Teclas brancas (C D E F G A B C)
                    Row {
                        anchors.fill: parent
                        spacing: 3

                        Repeater {
                            model: [
                                { semi: 0,  label: "C" },
                                { semi: 2,  label: "D" },
                                { semi: 4,  label: "E" },
                                { semi: 5,  label: "F" },
                                { semi: 7,  label: "G" },
                                { semi: 9,  label: "A" },
                                { semi: 11, label: "B" },
                                { semi: 12, label: "C" }
                            ]
                            delegate: Rectangle {
                                required property int index
                                required property var modelData
                                readonly property int midiNote: (perfRoot.baseOctave + 1) * 12 + modelData.semi
                                width: (kbArea.width - 7 * 3) / 8
                                height: kbArea.height
                                radius: 5
                                color: whiteMa.pressed ? "#A5F3FC" : "#E6EBF2"
                                border.color: whiteMa.pressed ? "#22D3EE" : "#8B95A5"
                                border.width: 1

                                Text {
                                    anchors.bottom: parent.bottom
                                    anchors.bottomMargin: 6
                                    anchors.horizontalCenter: parent.horizontalCenter
                                    text: modelData.label + (modelData.semi === 12 ? (perfRoot.baseOctave + 1) : perfRoot.baseOctave)
                                    color: "#1F2937"
                                    font.pixelSize: 11
                                    font.bold: true
                                }

                                MouseArea {
                                    id: whiteMa
                                    anchors.fill: parent
                                    onPressed: if (harmoniaCtrl) harmoniaCtrl.noteOnVirtual(midiNote, 108)
                                    onReleased: if (harmoniaCtrl) harmoniaCtrl.noteOffVirtual(midiNote)
                                    onCanceled: if (harmoniaCtrl) harmoniaCtrl.noteOffVirtual(midiNote)
                                }
                            }
                        }
                    }

                    // Teclas pretas (C# D# F# G# A#)
                    Repeater {
                        model: [
                            { pos: 0.68, semi: 1 },
                            { pos: 1.68, semi: 3 },
                            { pos: 3.68, semi: 6 },
                            { pos: 4.68, semi: 8 },
                            { pos: 5.68, semi: 10 }
                        ]
                        delegate: Rectangle {
                            required property var modelData
                            readonly property int midiNote: (perfRoot.baseOctave + 1) * 12 + modelData.semi
                            readonly property real whiteStep: (kbArea.width + 3) / 8.0
                            x: modelData.pos * whiteStep
                            y: 0
                            width: whiteStep * 0.60
                            height: kbArea.height * 0.58
                            z: 2
                            radius: 4
                            color: blackMa.pressed ? "#F59E0B" : "#14181F"
                            border.color: blackMa.pressed ? "#FDE68A" : "#374151"
                            border.width: 1

                            MouseArea {
                                id: blackMa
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