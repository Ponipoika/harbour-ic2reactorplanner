import QtQuick 2.0
import Sailfish.Silica 1.0

Page {
    id: page
    allowedOrientations: Orientation.All

    readonly property string imageDir: Qt.resolvedUrl("../images/components/")
    property var statRows: [
        { label: qsTr("Heat generated"), value: reactorBridge.stats.heatGeneratedText, visible: true },
        { label: qsTr("Hull equilibrium rate"), value: reactorBridge.stats.hullHeatRateText, visible: true },
        { label: qsTr("Efficiency"), value: reactorBridge.stats.efficiencyText, visible: true },
        { label: qsTr("Fuel rods"), value: reactorBridge.stats.fuelItems + qsTr(" items / ") + reactorBridge.stats.fuelElements + qsTr(" elements"), visible: true },
        { label: qsTr("Fuel lifetime"), value: reactorBridge.stats.fuelLifeText, visible: true },
        { label: qsTr("Component lifetime"), value: reactorBridge.stats.componentLifeText + (reactorBridge.stats.componentLifeName.length > 0 ? " (" + reactorBridge.stats.componentLifeName + ")" : ""), visible: true },
        { label: qsTr("Output per fuel cycle"), value: reactorBridge.stats.totalOutputText, visible: true },
        { label: qsTr("Explosion power"), value: reactorBridge.stats.explosionPowerText, visible: true },
        { label: qsTr("Hot coolant"), value: reactorBridge.stats.hotCoolantText, visible: reactorBridge.stats.hotCoolantPerTick > 0 },
        { label: qsTr("Steam"), value: reactorBridge.stats.steamText, visible: reactorBridge.stats.steamPerTick > 0 },
        { label: qsTr("Breeding cells"), value: "" + reactorBridge.stats.breedingCells, visible: reactorBridge.stats.breedingCells > 0 },
        { label: qsTr("Enrichment rate"), value: reactorBridge.stats.breedingProgressText, visible: reactorBridge.stats.breedingCells > 0 },
        { label: qsTr("Breeding pulses"), value: reactorBridge.stats.breedingPulsesText, visible: reactorBridge.stats.breedingCells > 0 },
        { label: qsTr("Breeding cycles"), value: reactorBridge.stats.breedingCyclesText, visible: reactorBridge.stats.breedingCyclesPerTick > 0 },
        { label: qsTr("Lava cells (heating)"), value: reactorBridge.stats.heatingStackTotal + qsTr(" cells in ") + reactorBridge.stats.heatingCells + qsTr(" stack(s)"), visible: reactorBridge.stats.heatingCells > 0 },
        { label: qsTr("Heating target"), value: reactorBridge.stats.heatingTargetText, visible: reactorBridge.stats.heatingCells > 0 }
    ]

    SilicaFlickable {
        id: flick
        anchors.fill: parent
        contentHeight: column.height + Theme.paddingLarge

        VerticalScrollDecorator {}

        PullDownMenu {
            MenuItem {
                text: qsTr("Language")
                onClicked: pageStack.animatorPush(Qt.resolvedUrl("LanguagePickerPage.qml"))
            }
            MenuItem {
                text: qsTr("Generator")
                onClicked: pageStack.animatorPush(Qt.resolvedUrl("GeneratorPage.qml"))
            }
            MenuItem {
                text: qsTr("Import / export token")
                onClicked: pageStack.animatorPush(Qt.resolvedUrl("TokenPage.qml"))
            }
            MenuItem {
                text: qsTr("Component details")
                onClicked: pageStack.animatorPush(Qt.resolvedUrl("DetailsPage.qml"))
            }
            MenuItem {
                text: qsTr("Saved / recent schemas")
                onClicked: pageStack.animatorPush(Qt.resolvedUrl("SchemasPage.qml"))
            }
            MenuItem {
                text: qsTr("Clear grid")
                onClicked: reactorBridge.clearGrid()
            }
        }

        Column {
            id: column
            width: page.width
            spacing: Theme.paddingLarge

            PageHeader {
                title: qsTr("IC2 Reactor Planner")
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                visible: reactorBridge.lastMessage.length > 0
                text: reactorBridge.lastMessage
                wrapMode: Text.Wrap
                font.pixelSize: Theme.fontSizeSmall
                color: Theme.secondaryColor
            }

            ValueButton {
                id: versionButton
                width: parent.width
                label: qsTr("Version")
                value: reactorBridge.versionNames[reactorBridge.versionIndex]
                onClicked: pageStack.animatorPush(Qt.resolvedUrl("VersionPickerPage.qml"))
            }

            Slider {
                id: chambersSlider
                width: parent.width
                label: qsTr("Chambers: %1 (%2 x 6 grid)").arg(reactorBridge.chambers).arg(3 + reactorBridge.chambers)
                minimumValue: 0
                maximumValue: 6
                stepSize: 1
                value: reactorBridge.chambers
                valueText: reactorBridge.chambers
                onValueChanged: {
                    var v = Math.round(value)
                    if (v !== reactorBridge.chambers) reactorBridge.chambers = v
                }
            }

            TextSwitch {
                id: fluidSwitch
                visible: reactorBridge.versions[reactorBridge.versionIndex].supportsFluid
                text: reactorBridge.versions[reactorBridge.versionIndex].classicSteam
                      ? qsTr("Steam reactor mode")
                      : (reactorBridge.versions[reactorBridge.versionIndex].legacySteam
                         ? qsTr("Steam conversion (BuildCraft)")
                         : qsTr("Fluid reactor (hot coolant)"))
                checked: reactorBridge.fluidMode
                onCheckedChanged: {
                    if (checked !== reactorBridge.fluidMode) reactorBridge.fluidMode = checked
                }
            }

            Button {
                id: brushButton
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                text: qsTr("Brush: ") + reactorBridge.selectedComponentName
                onClicked: pageStack.animatorPush(Qt.resolvedUrl("ComponentPickerPage.qml"))
            }

            Column {
                visible: reactorBridge.selectedStackable
                width: parent.width
                spacing: Theme.paddingSmall

                Slider {
                    id: stackSlider
                    width: parent.width
                    label: qsTr("Lava cells in stack: %1").arg(reactorBridge.selectedStackSize)
                    minimumValue: 1
                    maximumValue: 64
                    stepSize: 1
                    value: reactorBridge.selectedStackSize
                    valueText: reactorBridge.selectedStackSize
                    onValueChanged: {
                        var v = Math.round(value)
                        if (v !== reactorBridge.selectedStackSize)
                            reactorBridge.selectedStackSize = v
                    }
                }

                Label {
                    x: Theme.horizontalPageMargin
                    width: parent.width - 2 * Theme.horizontalPageMargin
                    text: qsTr("Set the stack before painting. Tap an existing heating cell again to apply a new stack count.")
                    wrapMode: Text.Wrap
                    font.pixelSize: Theme.fontSizeExtraSmall
                    color: Theme.secondaryColor
                }
            }

            Button {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                text: qsTr("Store schema")
                onClicked: reactorBridge.storeCurrentSchema()
            }

            Item {
                id: gridArea
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                property int cols: 3 + reactorBridge.chambers
                property real cellSize: Math.floor(Math.min(92, Math.max(52, (page.width - 2 * Theme.horizontalPageMargin) / cols)))
                property real gridWidth: cols * cellSize
                height: cellSize * 6 + (gridWidth > width ? Theme.paddingMedium : 0)

                Flickable {
                    id: gridFlick
                    width: parent.width
                    height: parent.height
                    contentWidth: Math.max(width, gridArea.gridWidth)
                    contentHeight: height
                    clip: true
                    interactive: contentWidth > width
                    boundsBehavior: Flickable.StopAtBounds

                    Grid {
                        id: grid
                        columns: gridArea.cols
                        x: gridArea.gridWidth < gridFlick.width ? (gridFlick.width - gridArea.gridWidth) / 2 : 0
                        Repeater {
                            model: reactorBridge.grid
                            delegate: Item {
                                id: cellItem
                                property var cellData: modelData
                                width: gridArea.cellSize
                                height: gridArea.cellSize

                                Rectangle {
                                    anchors.fill: parent
                                    anchors.margins: 2
                                    radius: 5
                                    color: cellItem.cellData.compId === 0
                                           ? Theme.rgba("#889099", 0.13)
                                           : "#12171c"
                                    border.color: cellItem.cellData.compId === 0
                                                  ? Theme.rgba("#889099", 0.30)
                                                  : Theme.rgba(cellItem.cellData.color, 0.65)
                                    border.width: cellItem.cellData.compId === 0 ? 1 : 2

                                    Image {
                                        id: cellIcon
                                        anchors.fill: parent
                                        anchors.margins: 3
                                        source: cellItem.cellData.compId !== 0 && cellItem.cellData.icon.length > 0
                                                ? page.imageDir + cellItem.cellData.icon + ".png" : ""
                                        fillMode: Image.PreserveAspectFit
                                        smooth: false
                                        visible: status === Image.Ready
                                        opacity: cellItem.cellData.broken ? 0.35 : (cellItem.cellData.inactive ? 0.28 : 1.0)
                                    }

                                    Label {
                                        visible: cellIcon.status !== Image.Ready
                                        anchors.centerIn: parent
                                        width: parent.width - 4
                                        horizontalAlignment: Text.AlignHCenter
                                        elide: Text.ElideRight
                                        text: cellItem.cellData.shortName
                                        font.pixelSize: Math.max(Theme.fontSizeExtraSmall,
                                                                 Math.min(Theme.fontSizeMedium,
                                                                          gridArea.cellSize * 0.28))
                                        font.bold: true
                                        color: cellItem.cellData.compId === 0 ? Theme.secondaryColor : Theme.primaryColor
                                    }

                                    Label {
                                        visible: cellItem.cellData.compId !== 0 && cellItem.cellData.stackSize > 1
                                        anchors.right: parent.right
                                        anchors.top: parent.top
                                        anchors.margins: 3
                                        text: "x" + cellItem.cellData.stackSize
                                        font.pixelSize: Theme.fontSizeExtraSmall
                                        font.bold: true
                                        color: "#ffffff"
                                    }

                                    Rectangle {
                                        visible: cellItem.cellData.compId !== 0 && cellItem.cellData.barFraction > 0
                                        anchors.left: parent.left
                                        anchors.right: parent.right
                                        anchors.bottom: parent.bottom
                                        anchors.margins: 2
                                        height: Math.max(3, parent.height * 0.10)
                                        color: Theme.rgba("#000000", 0.45)
                                        Rectangle {
                                            width: parent.width * cellItem.cellData.barFraction
                                            height: parent.height
                                            color: "#ffffff"
                                            opacity: 0.8
                                        }
                                    }

                                    Rectangle {
                                        visible: cellItem.cellData.inactive
                                        anchors.fill: parent
                                        anchors.margins: 2
                                        radius: 5
                                        color: Theme.rgba("#000000", 0.35)
                                        Label {
                                            anchors.centerIn: parent
                                            text: "✕"
                                            font.pixelSize: Math.max(Theme.fontSizeMedium, gridArea.cellSize * 0.45)
                                            font.bold: true
                                            color: "#ff6b6b"
                                        }
                                    }
                                }

                                MouseArea {
                                    anchors.fill: parent
                                    onClicked: reactorBridge.paintCell(cellItem.cellData.x, cellItem.cellData.y)
                                    onPressAndHold: reactorBridge.clearCell(cellItem.cellData.x, cellItem.cellData.y)
                                }
                            }
                        }
                    }

                    HorizontalScrollDecorator {}
                }
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                text: gridArea.gridWidth > gridArea.width
                      ? qsTr("Tap a cell to paint, long-press to clear. Swipe the grid horizontally to see all chambers.")
                      : qsTr("Tap a cell to paint with the selected brush. Long-press a cell to clear it.")
                font.pixelSize: Theme.fontSizeSmall
                color: Theme.secondaryColor
                wrapMode: Text.Wrap
            }

            Rectangle {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                height: statsColumn.height + 2 * Theme.paddingLarge
                radius: Theme.paddingMedium
                color: Theme.rgba("#889099", 0.16)
                border.color: Theme.rgba("#889099", 0.28)
                border.width: 1

                Column {
                    id: statsColumn
                    x: Theme.paddingLarge
                    y: Theme.paddingLarge
                    width: parent.width - 2 * Theme.paddingLarge
                    spacing: Theme.paddingMedium

                    Label {
                        text: reactorBridge.stats.primaryOutputText
                        font.pixelSize: Theme.fontSizeExtraLarge
                        font.bold: true
                        color: Theme.highlightColor
                    }
                    Label {
                        width: parent.width
                        text: reactorBridge.stats.status
                        wrapMode: Text.Wrap
                        font.pixelSize: Theme.fontSizeMedium
                        color: reactorBridge.stats.statusOk ? Theme.highlightColor : "#ff6b6b"
                    }

                    Row {
                        width: parent.width
                        height: Math.max(hullLabel.implicitHeight, hullBar.height)
                        spacing: Theme.paddingSmall
                        Label {
                            id: hullLabel
                            width: parent.width * 0.60
                            text: qsTr("Hull heat: ") + reactorBridge.stats.hullHeatText
                                  + " (" + reactorBridge.stats.hullPct.toFixed(1) + "%)"
                            font.pixelSize: Theme.fontSizeSmall
                            color: Theme.primaryColor
                            wrapMode: Text.Wrap
                        }
                        Rectangle {
                            id: hullBar
                            width: parent.width * 0.40 - Theme.paddingSmall
                            height: Theme.paddingMedium
                            anchors.verticalCenter: parent.verticalCenter
                            radius: 3
                            color: Theme.rgba("#000000", 0.40)
                            Rectangle {
                                width: parent.width * Math.min(1, Math.max(0, reactorBridge.stats.hullPct / 100))
                                height: parent.height
                                radius: 3
                                color: reactorBridge.stats.hullPct > 75 ? "#ff6b6b"
                                       : (reactorBridge.stats.hullPct > 50 ? "#f0c040" : "#4fd18b")
                            }
                        }
                    }

                    Repeater {
                        model: page.statRows
                        delegate: Row {
                            visible: modelData.visible !== false
                            width: statsColumn.width
                            spacing: Theme.paddingSmall
                            height: Math.max(rowLabel.implicitHeight, rowValue.implicitHeight)

                            Label {
                                id: rowLabel
                                width: parent.width * 0.54
                                text: modelData.label
                                font.pixelSize: Theme.fontSizeSmall
                                color: Theme.secondaryColor
                                wrapMode: Text.Wrap
                            }
                            Label {
                                id: rowValue
                                width: parent.width * 0.46 - parent.spacing
                                text: modelData.value
                                font.pixelSize: Theme.fontSizeSmall
                                color: Theme.primaryColor
                                wrapMode: Text.Wrap
                            }
                        }
                    }
                }
            }

        }
    }

    Connections {
        target: reactorBridge
        onChambersChanged: {
            var v = Math.round(reactorBridge.chambers)
            if (Math.round(chambersSlider.value) !== v) chambersSlider.value = v
        }
        onFluidModeChanged: {
            if (fluidSwitch.checked !== reactorBridge.fluidMode) fluidSwitch.checked = reactorBridge.fluidMode
        }
        onSelectedStackSizeChanged: {
            var v = reactorBridge.selectedStackSize
            if (Math.round(stackSlider.value) !== v) stackSlider.value = v
        }
    }
}
