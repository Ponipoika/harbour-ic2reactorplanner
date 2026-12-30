import QtQuick 2.0
import Sailfish.Silica 1.0

Page {
    id: page
    allowedOrientations: Orientation.All

    SilicaFlickable {
        anchors.fill: parent
        contentHeight: column.height + Theme.paddingLarge

        VerticalScrollDecorator {}

        Column {
            id: column
            width: page.width
            spacing: Theme.paddingMedium

            PageHeader {
                title: qsTr("Reactor tokens")
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                text: qsTr("Paste an IC2 desktop planner token: erp=... (new Exp planner), old hex code, Talonius V3 base36 code, or a full planner URL.")
                wrapMode: Text.Wrap
                font.pixelSize: Theme.fontSizeMedium
                color: Theme.secondaryColor
            }

            TextArea {
                id: inputArea
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                height: Math.max(Theme.itemSizeLarge * 3, implicitHeight)
                label: qsTr("Token input")
                placeholderText: "erp=..."
                wrapMode: TextEdit.Wrap
            }

            Button {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                text: qsTr("Import token")
                onClicked: {
                    var r = reactorBridge.importToken(inputArea.text)
                    if (r.ok) {
                        pageStack.pop()
                    } else {
                        resultLabel.text = qsTr("Import failed: ") + r.error
                        resultLabel.color = "#ff6b6b"
                    }
                }
            }

            Label {
                id: resultLabel
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                wrapMode: Text.Wrap
                font.pixelSize: Theme.fontSizeMedium
                color: "#ff6b6b"
                text: ""
            }

            SectionHeader {
                text: qsTr("Export current layout")
            }

            Button {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                text: qsTr("New Exp planner (erp=...)")
                onClicked: {
                    var r = reactorBridge.exportToken("erp")
                    if (r.ok) { exportArea.text = r.code; Clipboard.text = r.code; resultLabel.text = qsTr("Exported as erp= token and copied to clipboard."); resultLabel.color = Theme.secondaryColor }
                    else { resultLabel.text = qsTr("Export failed: ") + r.error; resultLabel.color = "#ff6b6b" }
                }
            }
            Button {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                text: qsTr("Old hex planner code")
                onClicked: {
                    var r = reactorBridge.exportToken("old")
                    if (r.ok) { exportArea.text = r.code; Clipboard.text = r.code; resultLabel.text = qsTr("Exported as old hex code and copied to clipboard."); resultLabel.color = Theme.secondaryColor }
                    else { resultLabel.text = qsTr("Export failed: ") + r.error; resultLabel.color = "#ff6b6b" }
                }
            }
            Button {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                text: qsTr("Talonius V3 planner code")
                onClicked: {
                    var r = reactorBridge.exportToken("v3")
                    if (r.ok) { exportArea.text = r.code; Clipboard.text = r.code; resultLabel.text = qsTr("Exported as V3 base36 code and copied to clipboard."); resultLabel.color = Theme.secondaryColor }
                    else { resultLabel.text = qsTr("Export failed: ") + r.error; resultLabel.color = "#ff6b6b" }
                }
            }

            TextArea {
                id: exportArea
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                height: Math.max(Theme.itemSizeLarge * 3, implicitHeight)
                label: qsTr("Exported code")
                readOnly: true
                wrapMode: TextEdit.Wrap
            }

            Button {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                text: qsTr("Copy exported code to clipboard")
                enabled: exportArea.text.length > 0
                onClicked: {
                    Clipboard.text = exportArea.text
                    resultLabel.text = qsTr("Exported code copied to clipboard.")
                    resultLabel.color = Theme.secondaryColor
                }
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                text: qsTr("Note: planner token formats cannot represent some Classic-only components (enriched fuels, electric vents, balancers).")
                wrapMode: Text.Wrap
                font.pixelSize: Theme.fontSizeSmall
                color: Theme.secondaryColor
            }
        }
    }
}
