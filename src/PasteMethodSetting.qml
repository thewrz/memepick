import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami

/** The choice of how a pick is pasted, with what each way means for the user spelled out under it. */
ColumnLayout {
    id: root

    /** "kwin", "portal" or "manual". */
    required property string method
    /** Whether KWin can type for us here; without it that choice goes through the portal. */
    required property bool kwinAvailable

    signal chosen(string method)

    readonly property var choices: [
        {
            "value": "kwin",
            "text": qsTr("Automatically, through KWin"),
            "hint": root.kwinAvailable ? qsTr("Presses Ctrl+V for you. No permission prompt and no tray icon.") : qsTr("KWin is not available here, so this uses the desktop portal instead.")
        },
        {
            "value": "portal",
            "text": qsTr("Automatically, through the desktop portal"),
            "hint": qsTr("Presses Ctrl+V for you, after asking permission once. Plasma shows a Remote Control icon in the tray while Memepick runs. Memepick only types; it cannot see your screen.")
        },
        {
            "value": "manual",
            "text": qsTr("Copy only"),
            "hint": qsTr("Press Ctrl+V yourself. Memepick types nothing and needs no permission.")
        }
    ]

    spacing: Kirigami.Units.smallSpacing

    Repeater {
        model: root.choices

        ColumnLayout {
            id: choice

            required property var modelData

            Layout.fillWidth: true
            spacing: 0

            QQC2.RadioButton {
                id: button

                objectName: choice.modelData.value
                text: choice.modelData.text
                checked: root.method === choice.modelData.value
                // Each button has a parent of its own, so they do not exclude each other by themselves.
                QQC2.ButtonGroup.group: group
                Accessible.description: choice.modelData.hint
                onClicked: root.chosen(choice.modelData.value)
            }

            QQC2.Label {
                Layout.fillWidth: true
                // Wraps within the field column instead of widening the form out of its wide mode.
                Layout.preferredWidth: Kirigami.Units.gridUnit * 16
                Layout.leftMargin: button.contentItem ? button.leftPadding + button.indicator.width + button.spacing : 0
                wrapMode: Text.WordWrap
                color: Kirigami.Theme.disabledTextColor
                text: choice.modelData.hint
            }
        }
    }

    QQC2.ButtonGroup {
        id: group
    }
}
