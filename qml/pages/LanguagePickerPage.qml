import QtQuick 2.0
import Sailfish.Silica 1.0

Page {
    id: page
    allowedOrientations: Orientation.All

    SilicaListView {
        id: listView
        anchors.fill: parent
        model: reactorBridge.languageOptions

        header: PageHeader {
            title: qsTr("Language")
        }

        delegate: BackgroundItem {
            id: bg
            width: listView.width
            height: Theme.itemSizeMedium

            Label {
                id: nameLabel
                anchors.left: parent.left
                anchors.leftMargin: Theme.horizontalPageMargin
                anchors.right: checkMark.left
                anchors.rightMargin: Theme.paddingMedium
                anchors.verticalCenter: parent.verticalCenter
                text: modelData.name
                font.pixelSize: Theme.fontSizeMedium
                color: bg.highlighted ? Theme.highlightColor : Theme.primaryColor
                elide: Text.ElideRight
            }

            Label {
                id: checkMark
                anchors.right: parent.right
                anchors.rightMargin: Theme.horizontalPageMargin
                anchors.verticalCenter: parent.verticalCenter
                visible: reactorBridge.language === modelData.code
                text: "✓"
                font.pixelSize: Theme.fontSizeLarge
                color: Theme.highlightColor
            }

            onClicked: {
                var same = reactorBridge.language === modelData.code
                reactorBridge.language = modelData.code
                if (same) pageStack.pop()
            }
        }

        VerticalScrollDecorator {}
    }
}
