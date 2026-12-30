import QtQuick 2.0
import Sailfish.Silica 1.0

Page {
    id: page
    allowedOrientations: Orientation.All

    readonly property string imageDir: Qt.resolvedUrl("../images/components/")

    SilicaListView {
        id: listView
        anchors.fill: parent
        model: reactorBridge.details

        header: Column {
            width: listView.width

            PageHeader {
                title: qsTr("Component details")
            }

            SectionHeader {
                text: qsTr("Basic resources (components)")
            }

            Label {
                visible: reactorBridge.materials.length === 0
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                text: qsTr("No active components")
                color: Theme.secondaryColor
                font.pixelSize: Theme.fontSizeSmall
            }

            Grid {
                id: materialGrid
                visible: reactorBridge.materials.length > 0
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                columns: 2
                columnSpacing: Theme.paddingMedium
                rowSpacing: Theme.paddingSmall / 2

                Repeater {
                    model: reactorBridge.materials
                    delegate: Label {
                        width: (materialGrid.width - materialGrid.columnSpacing) / 2
                        text: modelData.name + ": " + modelData.amountText
                        color: Theme.primaryColor
                        font.pixelSize: Theme.fontSizeSmall
                        wrapMode: Text.Wrap
                    }
                }
            }

            SectionHeader {
                text: qsTr("Components")
            }
        }

        delegate: Column {
            x: Theme.horizontalPageMargin
            width: listView.width - 2 * Theme.horizontalPageMargin
            spacing: Theme.paddingSmall

            Item {
                width: parent.width
                height: Math.max(detailIconBox.height, textCol.height)

                Rectangle {
                    id: detailIconBox
                    width: 52
                    height: 52
                    radius: 8
                    color: "#12171c"
                    border.color: Theme.rgba(modelData.color, 0.6)
                    border.width: 2

                    Image {
                        id: detailIcon
                        anchors.fill: parent
                        anchors.margins: 4
                        source: modelData.icon.length > 0 ? page.imageDir + modelData.icon + ".png" : ""
                        fillMode: Image.PreserveAspectFit
                        smooth: false
                        visible: status === Image.Ready
                    }
                    Label {
                        visible: detailIcon.status !== Image.Ready
                        anchors.centerIn: parent
                        text: modelData.shortName
                        color: Theme.primaryColor
                        font.pixelSize: Theme.fontSizeSmall
                    }
                }

                Column {
                    id: textCol
                    anchors.left: detailIconBox.right
                    anchors.leftMargin: Theme.paddingMedium
                    anchors.right: parent.right
                    anchors.verticalCenter: parent.verticalCenter
                    spacing: 2

                    Label {
                        width: parent.width
                        text: modelData.name + "  (" + modelData.x + ", " + modelData.y + ")"
                        font.pixelSize: Theme.fontSizeMedium
                        color: Theme.primaryColor
                        wrapMode: Text.Wrap
                    }
                    Label {
                        visible: modelData.heatText.length > 0
                        width: parent.width
                        text: qsTr("Heat: ") + modelData.heatText
                              + (modelData.heatRateText.length > 0 ? "  (" + modelData.heatRateText + ")" : "")
                        font.pixelSize: Theme.fontSizeSmall
                        color: Theme.secondaryColor
                        wrapMode: Text.Wrap
                    }
                    Label {
                        visible: modelData.damageText.length > 0
                        width: parent.width
                        text: qsTr("Durability: ") + modelData.damageText
                              + (modelData.damageRateText.length > 0 ? "  (" + modelData.damageRateText + ")" : "")
                        font.pixelSize: Theme.fontSizeSmall
                        color: Theme.secondaryColor
                        wrapMode: Text.Wrap
                    }
                    Label {
                        visible: modelData.stackSize > 1
                        width: parent.width
                        text: qsTr("Stack: x") + modelData.stackSize
                        font.pixelSize: Theme.fontSizeSmall
                        color: Theme.secondaryColor
                    }
                    Label {
                        width: parent.width
                        text: qsTr("Estimated lifetime: ") + modelData.lifetimeText
                        font.pixelSize: Theme.fontSizeSmall
                        color: Theme.secondaryColor
                        wrapMode: Text.Wrap
                    }
                    Label {
                        visible: modelData.materialsText !== undefined && modelData.materialsText.length > 0
                        width: parent.width
                        text: qsTr("Craft: ") + modelData.materialsText
                        font.pixelSize: Theme.fontSizeExtraSmall
                        color: Theme.secondaryColor
                        wrapMode: Text.Wrap
                    }
                }
            }

            Rectangle {
                width: parent.width
                height: 1
                color: Theme.rgba("#889099", 0.3)
            }
        }

        VerticalScrollDecorator {}
    }

    Label {
        anchors.centerIn: parent
        visible: listView.count === 0
        text: qsTr("No reactor components")
        font.pixelSize: Theme.fontSizeMedium
        color: Theme.secondaryColor
    }
}
