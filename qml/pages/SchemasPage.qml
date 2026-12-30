import QtQuick 2.0
import Sailfish.Silica 1.0

Page {
    id: page
    allowedOrientations: Orientation.All

    SilicaListView {
        id: listView
        anchors.fill: parent
        model: reactorBridge.schemas

        header: PageHeader {
            title: qsTr("Saved / recent schemas")
        }

        delegate: BackgroundItem {
            id: bg
            width: listView.width
            height: Math.max(Theme.itemSizeLarge, contentCol.height + 2 * Theme.paddingMedium)

            Column {
                id: contentCol
                anchors.left: parent.left
                anchors.leftMargin: Theme.horizontalPageMargin
                anchors.right: deleteButton.left
                anchors.rightMargin: Theme.paddingMedium
                anchors.verticalCenter: parent.verticalCenter
                spacing: Theme.paddingSmall / 2

                Label {
                    width: parent.width
                    text: modelData.title
                    color: bg.highlighted ? Theme.highlightColor : Theme.primaryColor
                    font.pixelSize: Theme.fontSizeMedium
                    elide: Text.ElideRight
                }
                Label {
                    width: parent.width
                    text: modelData.source + " · " + modelData.versionName + " · " + modelData.chambers + qsTr(" chambers")
                    color: Theme.secondaryColor
                    font.pixelSize: Theme.fontSizeSmall
                    elide: Text.ElideRight
                }
                Label {
                    width: parent.width
                    text: modelData.summary
                    color: Theme.secondaryColor
                    font.pixelSize: Theme.fontSizeExtraSmall
                    wrapMode: Text.Wrap
                }
                Label {
                    width: parent.width
                    text: modelData.timestamp
                    color: Theme.secondaryColor
                    font.pixelSize: Theme.fontSizeExtraSmall
                    elide: Text.ElideRight
                }
            }

            IconButton {
                id: deleteButton
                anchors.right: parent.right
                anchors.rightMargin: Theme.horizontalPageMargin
                anchors.verticalCenter: parent.verticalCenter
                icon.source: "image://theme/icon-m-delete"
                onClicked: reactorBridge.deleteSchemaEntry(modelData.id)
            }

            onClicked: {
                reactorBridge.loadSchemaEntry(modelData.id)
                pageStack.pop()
            }
        }

        VerticalScrollDecorator {}
    }

    Label {
        anchors.centerIn: parent
        visible: listView.count === 0
        text: qsTr("No stored or generated schemas yet")
        color: Theme.secondaryColor
        font.pixelSize: Theme.fontSizeMedium
    }
}
