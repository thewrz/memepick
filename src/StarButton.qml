import QtQuick
import org.kde.kirigami as Kirigami

// The star in a tile's corner. Sits above the tile's own mouse area, so clicking it never pastes.
Rectangle {
    id: root

    property bool starred: false

    signal toggled

    width: Kirigami.Units.iconSizes.small + Kirigami.Units.smallSpacing * 2
    height: width
    radius: width / 2
    color: Qt.rgba(0, 0, 0, area.containsMouse ? 0.8 : 0.55)

    Kirigami.Icon {
        anchors.centerIn: parent
        width: Kirigami.Units.iconSizes.small
        height: width
        source: root.starred ? "starred-symbolic" : "non-starred-symbolic"
        isMask: true
        color: root.starred ? "#f5c211" : "white"
    }

    MouseArea {
        id: area

        anchors.fill: parent
        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor
        onClicked: root.toggled()
    }
}
