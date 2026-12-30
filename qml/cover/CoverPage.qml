import QtQuick 2.0
import Sailfish.Silica 1.0

CoverBackground {
    Column {
        anchors.centerIn: parent
        width: parent.width - 2 * Theme.paddingMedium
        spacing: Theme.paddingSmall

        Label {
            anchors.horizontalCenter: parent.horizontalCenter
            text: qsTr("IC2 Reactor Planner")
            font.pixelSize: Theme.fontSizeSmall
            color: Theme.secondaryColor
        }
        Label {
            anchors.horizontalCenter: parent.horizontalCenter
            text: reactorBridge.stats.primaryOutputText
            font.pixelSize: Theme.fontSizeExtraLarge
            font.bold: true
            color: Theme.highlightColor
        }
        Label {
            anchors.horizontalCenter: parent.horizontalCenter
            text: qsTr("Hull %1 / %2").arg(reactorBridge.stats.hullHeatEndInt).arg(reactorBridge.stats.hullCapacityInt)
            font.pixelSize: Theme.fontSizeSmall
            color: Theme.primaryColor
        }
        Label {
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            elide: Text.ElideRight
            text: reactorBridge.stats.status
            font.pixelSize: Theme.fontSizeExtraSmall
            color: reactorBridge.stats.statusOk ? Theme.secondaryColor : "#ff6b6b"
        }
        Label {
            visible: reactorBridge.generating
            anchors.horizontalCenter: parent.horizontalCenter
            text: qsTr("Generating %1%").arg(reactorBridge.generationProgress)
            font.pixelSize: Theme.fontSizeSmall
            color: Theme.highlightColor
        }
        Label {
            visible: reactorBridge.generating
            anchors.horizontalCenter: parent.horizontalCenter
            text: qsTr("%1 / %2 attempts").arg(reactorBridge.generationAttempts).arg(reactorBridge.generationTotalAttempts)
            font.pixelSize: Theme.fontSizeExtraSmall
            color: Theme.secondaryColor
        }
    }
}
