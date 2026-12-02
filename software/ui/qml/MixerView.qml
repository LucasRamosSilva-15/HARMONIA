import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 14
        spacing: 12

        Text {
            text: "MIXER MASTER & EFEITOS"
            color: "#7C8798"
            font.pixelSize: 12
            font.bold: true
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 16

            // Fader Master Gain
            Rectangle {
                Layout.fillWidth: true; Layout.fillHeight: true; radius: 8
                color: "#1A1F26"; border.color: "#2D3542"; border.width: 1
                ColumnLayout {
                    anchors.fill: parent; anchors.margins: 14; spacing: 10
                    Text { Layout.alignment: Qt.AlignHCenter; text: "MASTER VOL"; color: "#F3F4F6"; font.pixelSize: 13; font.bold: true }
                    Slider {
                        Layout.fillHeight: true; Layout.alignment: Qt.AlignHCenter
                        orientation: Qt.Vertical
                        from: 0.0; to: 1.0
                        value: harmoniaCtrl ? harmoniaCtrl.masterGain : 0.8
                        onMoved: if (harmoniaCtrl) harmoniaCtrl.setMasterGain(value)
                    }
                    Text {
                        Layout.alignment: Qt.AlignHCenter
                        text: Math.round((harmoniaCtrl ? harmoniaCtrl.masterGain : 0.8) * 100) + "%"
                        color: "#10B981"; font.pixelSize: 15; font.bold: true
                    }
                }
            }

            // Fader Reverb
            Rectangle {
                Layout.fillWidth: true; Layout.fillHeight: true; radius: 8
                color: "#1A1F26"; border.color: "#2D3542"; border.width: 1
                ColumnLayout {
                    anchors.fill: parent; anchors.margins: 14; spacing: 10
                    Text { Layout.alignment: Qt.AlignHCenter; text: "REVERB"; color: "#F3F4F6"; font.pixelSize: 13; font.bold: true }
                    Slider {
                        Layout.fillHeight: true; Layout.alignment: Qt.AlignHCenter
                        orientation: Qt.Vertical
                        from: 0.0; to: 1.0
                        value: harmoniaCtrl ? harmoniaCtrl.reverbLevel : 0.25
                        onMoved: if (harmoniaCtrl) harmoniaCtrl.setReverbLevel(value)
                    }
                    Text {
                        Layout.alignment: Qt.AlignHCenter
                        text: Math.round((harmoniaCtrl ? harmoniaCtrl.reverbLevel : 0.25) * 100) + "%"
                        color: "#22D3EE"; font.pixelSize: 15; font.bold: true
                    }
                }
            }

            // Fader Chorus
            Rectangle {
                Layout.fillWidth: true; Layout.fillHeight: true; radius: 8
                color: "#1A1F26"; border.color: "#2D3542"; border.width: 1
                ColumnLayout {
                    anchors.fill: parent; anchors.margins: 14; spacing: 10
                    Text { Layout.alignment: Qt.AlignHCenter; text: "CHORUS"; color: "#F3F4F6"; font.pixelSize: 13; font.bold: true }
                    Slider {
                        Layout.fillHeight: true; Layout.alignment: Qt.AlignHCenter
                        orientation: Qt.Vertical
                        from: 0.0; to: 1.0
                        value: harmoniaCtrl ? harmoniaCtrl.chorusLevel : 0.15
                        onMoved: if (harmoniaCtrl) harmoniaCtrl.setChorusLevel(value)
                    }
                    Text {
                        Layout.alignment: Qt.AlignHCenter
                        text: Math.round((harmoniaCtrl ? harmoniaCtrl.chorusLevel : 0.15) * 100) + "%"
                        color: "#F59E0B"; font.pixelSize: 15; font.bold: true
                    }
                }
            }
        }
    }
}