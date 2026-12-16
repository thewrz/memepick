import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Dialogs
import QtQuick.Layouts
import org.kde.kirigami as Kirigami

// An ordinary window, not part of the overlay: it has to coexist with a folder dialog and with
// whatever the user is copying a key from.
QQC2.ApplicationWindow {
    id: root

    /** The folder list grows to this many rows, then scrolls. */
    readonly property int visibleFolderRows: 4
    readonly property int margin: Kirigami.Units.largeSpacing * 2

    title: qsTr("Memepick Settings")
    width: Kirigami.Units.gridUnit * 32
    // Sized to the content, so nothing is ever cut off below the window's edge.
    height: content.implicitHeight + margin * 2
    minimumWidth: Kirigami.Units.gridUnit * 24
    minimumHeight: content.implicitHeight + margin * 2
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
        id: content

        anchors.fill: parent
        anchors.margins: root.margin
        spacing: Kirigami.Units.largeSpacing

        Kirigami.FormLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true

            Kirigami.Separator {
                Kirigami.FormData.isSection: true
                Kirigami.FormData.label: qsTr("Memes tab")
            }

            QQC2.ScrollView {
                Kirigami.FormData.label: qsTr("Folders:")
                Kirigami.FormData.labelAlignment: Qt.AlignTop
                Layout.fillWidth: true
                // FormLayout sizes rows from implicit sizes, so the limits go here, not in Layout hints.
                // The width also sets how wide the whole field column is, and so how much of a path shows.
                implicitWidth: Kirigami.Units.gridUnit * 20
                implicitHeight: folders.count === 0 ? Kirigami.Units.gridUnit * 2 : Math.min(folders.contentHeight, folders.rowHeight * root.visibleFolderRows)

                ListView {
                    id: folders

                    readonly property real rowHeight: contentHeight / Math.max(count, 1)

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

                    QQC2.Label {
                        anchors.centerIn: parent
                        visible: folders.count === 0
                        color: Kirigami.Theme.disabledTextColor
                        text: qsTr("No folders yet")
                    }
                }
            }

            RowLayout {
                spacing: Kirigami.Units.largeSpacing

                QQC2.Button {
                    icon.name: "list-add"
                    text: qsTr("Add Folder…")
                    onClicked: folderDialog.open()
                }

                QQC2.Label {
                    color: Kirigami.Theme.disabledTextColor
                    text: qsTr("Subfolders are included.")
                }
            }

            Kirigami.Separator {
                Kirigami.FormData.isSection: true
                Kirigami.FormData.label: qsTr("GIFs tab")
            }

            RowLayout {
                Kirigami.FormData.label: qsTr("KLIPY key:")
                Layout.fillWidth: true
                spacing: Kirigami.Units.smallSpacing

                QQC2.TextField {
                    id: gifKey

                    Layout.fillWidth: true
                    echoMode: TextInput.Password
                    placeholderText: picker.gifKeySet ? qsTr("Saved. Paste a new key to replace it.") : qsTr("Paste your API key")
                    onAccepted: saveKey.clicked()
                }

                QQC2.Button {
                    id: saveKey

                    text: qsTr("Save")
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

            QQC2.Label {
                Layout.fillWidth: true
                // Wraps within the field column instead of widening the form out of its wide mode.
                Layout.preferredWidth: Kirigami.Units.gridUnit * 16
                wrapMode: Text.WordWrap
                color: Kirigami.Theme.disabledTextColor
                linkColor: Kirigami.Theme.linkColor
                text: qsTr("Get a free key at <a href=\"https://partner.klipy.com\">partner.klipy.com</a>.")
                onLinkActivated: link => Qt.openUrlExternally(link)

                HoverHandler {
                    cursorShape: parent.hoveredLink ? Qt.PointingHandCursor : Qt.ArrowCursor
                }
            }

            QQC2.ComboBox {
                Kirigami.FormData.label: qsTr("Enter pastes:")
                Layout.fillWidth: true
                textRole: "text"
                valueRole: "value"
                model: [
                    {
                        "value": "gif",
                        "text": qsTr("GIF file")
                    },
                    {
                        "value": "video",
                        "text": qsTr("Video")
                    },
                    {
                        "value": "link",
                        "text": qsTr("Link")
                    }
                ]
                Component.onCompleted: currentIndex = indexOfValue(picker.gifForm)
                onActivated: picker.gifForm = currentValue
            }

            QQC2.Label {
                Layout.fillWidth: true
                // Wraps within the field column instead of widening the form out of its wide mode.
                Layout.preferredWidth: Kirigami.Units.gridUnit * 16
                wrapMode: Text.WordWrap
                color: Kirigami.Theme.disabledTextColor
                text: qsTr("Pick Video for apps that freeze GIFs. Shift+Enter and Ctrl+Enter paste the other two.")
            }

            QQC2.CheckBox {
                Kirigami.FormData.label: qsTr("Search:")
                text: qsTr("Include NSFW GIFs")
                checked: picker.gifUnfiltered
                onToggled: picker.gifUnfiltered = checked
            }

            Kirigami.Separator {
                Kirigami.FormData.isSection: true
                Kirigami.FormData.label: qsTr("Pasting")
            }

            PasteMethodSetting {
                Kirigami.FormData.label: qsTr("Paste a pick:")
                Kirigami.FormData.labelAlignment: Qt.AlignTop
                Layout.fillWidth: true
                method: picker.pasteMethod
                kwinAvailable: picker.kwinPasteAvailable
                onChosen: method => picker.pasteMethod = method
            }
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
                text: qsTr("Saved in %1").arg(picker.configFile)
            }
        }
    }
}
