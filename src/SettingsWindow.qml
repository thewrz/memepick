import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Dialogs
import QtQuick.Layouts
import org.kde.kirigami as Kirigami

// An ordinary window, not part of the overlay: it has to coexist with a folder dialog and with
// whatever the user is copying a key from.
QQC2.ApplicationWindow {
    id: root

    title: qsTr("Memepick Settings")
    width: Kirigami.Units.gridUnit * 34
    height: Kirigami.Units.gridUnit * 28
    minimumWidth: Kirigami.Units.gridUnit * 24
    minimumHeight: Kirigami.Units.gridUnit * 20
    visible: false

    Connections {
        target: picker

        function onSettingsRequested() {
            root.show();
            root.raise();
            root.requestActivate();
        }
    }

    FolderDialog {
        id: folderDialog

        title: qsTr("Choose a folder to pick from")
        onAccepted: picker.addDirectory(selectedFolder)
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: Kirigami.Units.largeSpacing * 2
        spacing: Kirigami.Units.largeSpacing

        Kirigami.Heading {
            level: 4
            text: qsTr("Folders")
        }

        QQC2.Label {
            Layout.fillWidth: true
            wrapMode: Text.WordWrap
            color: Kirigami.Theme.disabledTextColor
            text: qsTr("Images, GIFs and videos in these folders, and their subfolders, appear in the Memes tab.")
        }

        QQC2.ScrollView {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.minimumHeight: Kirigami.Units.gridUnit * 6

            ListView {
                id: folders

                clip: true
                model: picker.directories
                delegate: QQC2.ItemDelegate {
                    id: row

                    required property string modelData

                    width: folders.width
                    hoverEnabled: true
                    contentItem: RowLayout {
                        spacing: Kirigami.Units.smallSpacing

                        Kirigami.Icon {
                            source: "folder"
                            implicitWidth: Kirigami.Units.iconSizes.smallMedium
                            implicitHeight: Kirigami.Units.iconSizes.smallMedium
                        }

                        QQC2.Label {
                            Layout.fillWidth: true
                            elide: Text.ElideMiddle
                            text: row.modelData
                        }

                        QQC2.ToolButton {
                            icon.name: "list-remove"
                            display: QQC2.AbstractButton.IconOnly
                            text: qsTr("Stop picking from this folder")
                            onClicked: picker.removeDirectory(row.modelData)

                            QQC2.ToolTip.text: text
                            QQC2.ToolTip.visible: hovered
                            QQC2.ToolTip.delay: Kirigami.Units.toolTipDelay
                        }
                    }
                }

                Kirigami.PlaceholderMessage {
                    anchors.centerIn: parent
                    width: parent.width - Kirigami.Units.gridUnit * 2
                    visible: folders.count === 0
                    text: qsTr("No folders yet")
                }
            }
        }

        QQC2.Button {
            icon.name: "list-add"
            text: qsTr("Add Folder…")
            onClicked: folderDialog.open()
        }

        Kirigami.Separator {
            Layout.fillWidth: true
        }

        Kirigami.Heading {
            level: 4
            text: qsTr("GIF search")
        }

        QQC2.Label {
            Layout.fillWidth: true
            wrapMode: Text.WordWrap
            color: Kirigami.Theme.disabledTextColor
            text: qsTr("The GIFs tab searches KLIPY and needs your own API key, free from the Partner Panel at klipy.com.")
        }

        RowLayout {
            spacing: Kirigami.Units.smallSpacing

            QQC2.TextField {
                id: gifKey

                Layout.fillWidth: true
                echoMode: TextInput.Password
                placeholderText: picker.gifKeySet ? qsTr("A key is saved; paste a new one to replace it") : qsTr("Paste your KLIPY API key")
                onAccepted: saveKey.clicked()
            }

            QQC2.Button {
                id: saveKey

                text: qsTr("Save Key")
                enabled: gifKey.text.trim().length > 0
                onClicked: {
                    picker.setGifKey(gifKey.text);
                    gifKey.clear();
                }
            }

            QQC2.Button {
                text: qsTr("Remove")
                visible: picker.gifKeySet
                onClicked: picker.setGifKey("")
            }
        }

        RowLayout {
            spacing: Kirigami.Units.smallSpacing

            QQC2.Label {
                text: qsTr("Enter pastes a GIF as")
            }

            QQC2.ComboBox {
                Layout.fillWidth: true
                textRole: "text"
                valueRole: "value"
                model: [
                    {
                        "value": "gif",
                        "text": qsTr("A GIF file")
                    },
                    {
                        "value": "video",
                        "text": qsTr("A video")
                    },
                    {
                        "value": "link",
                        "text": qsTr("A link")
                    }
                ]
                Component.onCompleted: currentIndex = indexOfValue(picker.gifForm)
                onActivated: picker.gifForm = currentValue
            }
        }

        QQC2.Label {
            Layout.fillWidth: true
            wrapMode: Text.WordWrap
            color: Kirigami.Theme.disabledTextColor
            text: qsTr("Apps that keep an attachment as the file it is show a GIF file animated. Apps that turn every image into a photo keep a single frame, and only show motion in a video. Shift+Enter and Ctrl+Enter paste the other two forms.")
        }

        QQC2.CheckBox {
            Layout.fillWidth: true
            text: qsTr("Show NSFW GIFs")
            checked: picker.gifUnfiltered
            onToggled: picker.gifUnfiltered = checked
        }

        QQC2.Label {
            Layout.fillWidth: true
            wrapMode: Text.WordWrap
            color: Kirigami.Theme.disabledTextColor
            text: qsTr("Turns KLIPY's content filter off, so searches can return adult results.")
        }

        Kirigami.Separator {
            Layout.fillWidth: true
        }

        RowLayout {
            spacing: Kirigami.Units.largeSpacing

            QQC2.Button {
                icon.name: "configure-shortcuts"
                text: qsTr("Change Shortcut…")
                onClicked: picker.openShortcutSettings()
            }

            QQC2.Label {
                Layout.fillWidth: true
                elide: Text.ElideMiddle
                horizontalAlignment: Text.AlignRight
                color: Kirigami.Theme.disabledTextColor
                text: qsTr("Stored as plain text in %1").arg(picker.configFile)
            }
        }
    }
}
