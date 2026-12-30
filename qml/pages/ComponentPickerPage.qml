import QtQuick 2.0
import Sailfish.Silica 1.0

Page {
    id: page
    allowedOrientations: Orientation.All

    readonly property string imageDir: Qt.resolvedUrl("../images/components/")

    SilicaListView {
        id: listView
        anchors.fill: parent
        model: reactorBridge.components

        header: Column {
            width: listView.width

            PageHeader {
                title: qsTr("Select component")
            }

            BackgroundItem {
                id: eraserItem
                width: parent.width
                height: Math.max(Theme.itemSizeMedium, eraserRow.height + 2 * Theme.paddingMedium)

                Row {
                    id: eraserRow
                    anchors.left: parent.left
                    anchors.leftMargin: Theme.horizontalPageMargin
                    anchors.right: parent.right
                    anchors.rightMargin: Theme.horizontalPageMargin
                    anchors.verticalCenter: parent.verticalCenter
                    spacing: Theme.paddingLarge

                    Rectangle {
                        width: Theme.iconSizeMedium + 16
                        height: width
                        radius: 8
                        color: "#12171c"
                        border.color: Theme.rgba("#889099", 0.5)
                        border.width: 2
                        anchors.verticalCenter: parent.verticalCenter

                        Label {
                            anchors.centerIn: parent
                            text: "⌫"
                            font.pixelSize: Theme.fontSizeLarge
                            color: Theme.secondaryColor
                        }
                    }

                    Label {
                        width: parent.width - Theme.iconSizeMedium - 16 - Theme.paddingLarge
                        text: qsTr("Eraser (empty cell)")
                        color: eraserItem.highlighted ? Theme.highlightColor : Theme.primaryColor
                        font.pixelSize: Theme.fontSizeMedium
                        elide: Text.ElideRight
                        anchors.verticalCenter: parent.verticalCenter
                    }
                }

                onClicked: {
                    reactorBridge.selectedComponentId = 0
                    pageStack.pop()
                }
            }

            Rectangle {
                width: listView.width - 2 * Theme.horizontalPageMargin
                x: Theme.horizontalPageMargin
                height: 1
                color: Theme.rgba("#889099", 0.3)
            }
        }

        delegate: BackgroundItem {
            id: bg
            width: listView.width
            height: Math.max(Theme.itemSizeLarge, contentCol.height + 2 * Theme.paddingMedium)

            Rectangle {
                id: swatch
                x: Theme.horizontalPageMargin
                width: Theme.iconSizeMedium + 16
                height: width
                radius: 8
                color: "#12171c"
                border.color: Theme.rgba(modelData.color, 0.65)
                border.width: 2
                anchors.verticalCenter: parent.verticalCenter

                Image {
                    id: iconImage
                    anchors.fill: parent
                    anchors.margins: 4
                    source: modelData.icon.length > 0 ? page.imageDir + modelData.icon + ".png" : ""
                    fillMode: Image.PreserveAspectFit
                    smooth: false
                    visible: status === Image.Ready
                }

                Label {
                    visible: iconImage.status !== Image.Ready
                    anchors.centerIn: parent
                    width: parent.width - 6
                    horizontalAlignment: Text.AlignHCenter
                    elide: Text.ElideRight
                    text: modelData.shortName
                    color: Theme.primaryColor
                    font.pixelSize: Theme.fontSizeSmall
                    font.bold: true
                }
            }

            Column {
                id: contentCol
                anchors.left: swatch.right
                anchors.leftMargin: Theme.paddingLarge
                anchors.right: parent.right
                anchors.rightMargin: Theme.horizontalPageMargin
                anchors.verticalCenter: parent.verticalCenter
                spacing: Theme.paddingSmall / 2

                Label {
                    width: parent.width
                    text: modelData.name
                    color: bg.highlighted ? Theme.highlightColor : Theme.primaryColor
                    font.pixelSize: Theme.fontSizeMedium
                    wrapMode: Text.Wrap
                }
                Label {
                    width: parent.width
                    text: modelData.statsText
                    color: Theme.secondaryColor
                    font.pixelSize: Theme.fontSizeSmall
                    wrapMode: Text.Wrap
                    maximumLineCount: 2
                    elide: Text.ElideRight
                }
            }

            onClicked: {
                reactorBridge.selectedComponentId = modelData.id
                pageStack.pop()
            }
        }

        VerticalScrollDecorator {}
    }
}
