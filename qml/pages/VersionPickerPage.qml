import QtQuick 2.0
import Sailfish.Silica 1.0

Page {
    id: page
    allowedOrientations: Orientation.All

    SilicaListView {
        id: listView
        anchors.fill: parent
        model: reactorBridge.versions

        header: PageHeader {
            title: qsTr("IC2 version")
        }

        delegate: BackgroundItem {
            id: bg
            width: listView.width
            height: Math.max(Theme.itemSizeMedium, contentCol.height + 2 * Theme.paddingMedium)

            Column {
                id: contentCol
                anchors.left: parent.left
                anchors.leftMargin: Theme.horizontalPageMargin
                anchors.right: checkMark.left
                anchors.rightMargin: Theme.paddingMedium
                anchors.verticalCenter: parent.verticalCenter
                spacing: Theme.paddingSmall / 2

                Label {
                    width: parent.width
                    text: modelData.name
                    font.pixelSize: Theme.fontSizeMedium
                    color: bg.highlighted ? Theme.highlightColor : Theme.primaryColor
                    elide: Text.ElideRight
                }
                Label {
                    width: parent.width
                    text: modelData.family + "  ·  " + modelData.shortName
                    font.pixelSize: Theme.fontSizeSmall
                    color: Theme.secondaryColor
                    elide: Text.ElideRight
                }
            }

            Label {
                id: checkMark
                anchors.right: parent.right
                anchors.rightMargin: Theme.horizontalPageMargin
                anchors.verticalCenter: parent.verticalCenter
                visible: reactorBridge.versionIndex === model.index
                text: "✓"
                font.pixelSize: Theme.fontSizeLarge
                color: Theme.highlightColor
            }

            onClicked: {
                reactorBridge.versionIndex = model.index
                pageStack.pop()
            }
        }

        VerticalScrollDecorator {}
    }
}
