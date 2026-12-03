import QtQuick
import org.kde.kirigami as Kirigami

// One line of text that never wraps or leaves its box: elided at rest, scrolling while `active`.
Item {
    id: root

    property string text
    property bool active: false
    property color color: Kirigami.Theme.textColor

    readonly property real overflow: Math.max(0, Math.ceil(label.implicitWidth - width))
    readonly property bool scrolling: active && overflow > 0

    implicitHeight: label.implicitHeight
    clip: true

    onScrollingChanged: {
        if (!scrolling) {
            label.x = 0;
        }
    }

    Text {
        id: label

        width: root.scrolling ? implicitWidth : root.width
        text: root.text
        color: root.color
        font: Kirigami.Theme.smallFont
        textFormat: Text.PlainText
        elide: root.scrolling ? Text.ElideNone : Text.ElideRight
        horizontalAlignment: Text.AlignHCenter
        opacity: root.active ? 1 : 0.7

        SequentialAnimation on x {
            running: root.scrolling
            loops: Animation.Infinite

            PauseAnimation {
                duration: 500
            }
            NumberAnimation {
                from: 0
                to: -root.overflow
                // Constant reading speed, however long the caption is.
                duration: root.overflow * 22
            }
            PauseAnimation {
                duration: 900
            }
            NumberAnimation {
                to: 0
                duration: Kirigami.Units.longDuration
                easing.type: Easing.InOutQuad
            }
        }
    }
}
