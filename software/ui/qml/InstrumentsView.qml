import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 12
        spacing: 10

        RowLayout {
            Layout.fillWidth: true
            spacing: 10

            TextField {
                id: searchField
                Layout.fillWidth: true
                Layout.preferredHeight: 48
                placeholderText: "Buscar instrumento ou categoria (ex: Piano, Organ, Synth)..."
                color: "#F3F4F6"
                placeholderTextColor: "#6B7280"
                font.pixelSize: 14
                background: Rectangle {
                    radius: 6
                    color: "#0F1216"
                    border.color: searchField.activeFocus ? "#F59E0B" : "#2D3542"
                    border.width: 1
                }
                onTextChanged: if (harmoniaCtrl) harmoniaCtrl.presetModel.filterText = text
            }

            Rectangle {
                Layout.preferredWidth: 88
                Layout.preferredHeight: 48
                radius: 6
                color: "#222831"
                border.color: "#3D4655"
                Text { anchors.centerIn: parent; text: "LIMPAR"; color: "#E5E7EB"; font.pixelSize: 12; font.bold: true }
                MouseArea { anchors.fill: parent; onClicked: searchField.text = "" }
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            radius: 8
            color: "#1A1F26"
            border.color: "#2D3542"
            border.width: 1
            clip: true

            ListView {
                id: presetList
                anchors.fill: parent
                anchors.margins: 6
                spacing: 4
                model: harmoniaCtrl ? harmoniaCtrl.presetModel : null

                delegate: Rectangle {
                    required property int bank
                    required property int program
                    required property string name
                    required property string category
                    readonly property bool isCurrent: harmoniaCtrl && harmoniaCtrl.currentBank === bank && harmoniaCtrl.currentProgram === program

                    width: presetList.width
                    height: 52
                    radius: 6
                    color: isCurrent ? "#26303D" : "#15191F"
                    border.color: isCurrent ? "#F59E0B" : "#262D38"
                    border.width: isCurrent ? 2 : 1

                    RowLayout {
                        anchors.fill: parent
                        anchors.leftMargin: 12
                        anchors.rightMargin: 12
                        spacing: 10

                        Rectangle {
                            Layout.preferredWidth: 72
                            Layout.preferredHeight: 28
                            radius: 4
                            color: "#0F1216"
                            Text {
                                anchors.centerIn: parent
                                text: "B" + bank + ":" + program
                                color: "#22D3EE"
                                font.pixelSize: 12
                                font.bold: true
                            }
                        }

                        Text {
                            Layout.fillWidth: true
                            text: name
                            color: isCurrent ? "#FFFFFF" : "#D1D5DB"
                            font.pixelSize: 14
                            font.bold: isCurrent
                            elide: Text.ElideRight
                        }

                        Text {
                            text: category
                            color: "#F59E0B"
                            font.pixelSize: 12
                        }
                    }

                    MouseArea {
                        anchors.fill: parent
                        onClicked: if (harmoniaCtrl) harmoniaCtrl.selectPreset(bank, program)
                    }
                }
            }
        }
    }
}