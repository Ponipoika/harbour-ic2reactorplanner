import QtQuick 2.0
import Sailfish.Silica 1.0

Page {
    id: page

    property int selChambers: reactorBridge.chambers
    property string fuelMode: "uranium"
    property string objectiveKey: "max_eu"
    property string targetText: "100"
    property string minEuText: "0"
    property string maxFuelText: "0"
    property real maxHullPct: 80.0
    property bool requireStable: true
    property bool requireNoBreak: false
    property bool allowReflectors: false
    property bool allowCooling: true
    property bool allowElectricVents: true
    property bool allowHeatingCells: false
    property bool allowBreedingCells: false
    property bool allowCondensators: true
    property bool allowPlatings: false
    property bool genFluid: reactorBridge.fluidMode && reactorBridge.versions[reactorBridge.versionIndex].supportsFluid
    property int effort: 1
    property bool restoring: true

    function fuelLabel(key) {
        switch (key) {
        case "uranium": return qsTr("Uranium rods")
        case "mox": return qsTr("MOX rods")
        case "any": return qsTr("Any available fuel")
        case "redstone": return qsTr("Redstone enriched")
        case "blaze": return qsTr("Blaze enriched")
        case "ender": return qsTr("Ender Pearl enriched")
        case "netherstar": return qsTr("Nether Star enriched")
        case "charcoal": return qsTr("Charcoal enriched")
        default: return key
        }
    }

    function objectiveLabel(key) {
        switch (key) {
        case "max_eu": return qsTr("Max Eu/t")
        case "efficiency": return qsTr("Max efficiency (Eu/t per rod)")
        case "target_eu": return qsTr("Target Eu/t")
        case "min_fuel": return qsTr("Use the fewest fuel rods")
        case "enrichment": return qsTr("Max enrichment (breeder)")
        default: return key
        }
    }

    function effortLabel(key) {
        switch (key) {
        case 0: return qsTr("Fast")
        case 1: return qsTr("Medium")
        case 2: return qsTr("Thorough")
        case 3: return qsTr("Extreme")
        case 4: return qsTr("Nuclear")
        default: return qsTr("Medium")
        }
    }

    function formatAttempts(value) {
        var s = "" + Math.round(value)
        var out = ""
        while (s.length > 3) {
            out = "," + s.slice(-3) + out
            s = s.slice(0, -3)
        }
        return s + out
    }

    function effortOptionText(key) {
        return qsTr("%1 · %2 attempts").arg(effortLabel(key)).arg(formatAttempts(reactorBridge.attemptsForEffort(key)))
    }

    function fuelIndex(key) {
        return ["uranium","mox","any","redstone","blaze","ender","netherstar","charcoal"].indexOf(key)
    }
    function objectiveIndex(key) {
        return ["max_eu","efficiency","target_eu","min_fuel","enrichment"].indexOf(key)
    }

    function syncControls() {
        var enrich = page.objectiveKey === "enrichment"
        if (hullSlider.maximumValue !== (enrich ? 70 : 95))
            hullSlider.maximumValue = enrich ? 70 : 95
        if (hullSlider.value !== page.maxHullPct) hullSlider.value = page.maxHullPct
        if (fuelCombo.currentIndex !== page.fuelIndex(page.fuelMode)) fuelCombo.currentIndex = page.fuelIndex(page.fuelMode)
        if (objectiveCombo.currentIndex !== page.objectiveIndex(page.objectiveKey)) objectiveCombo.currentIndex = page.objectiveIndex(page.objectiveKey)
        if (effortCombo.currentIndex !== page.effort) effortCombo.currentIndex = page.effort
        if (stableSwitch.checked !== page.requireStable) stableSwitch.checked = page.requireStable
        if (noBreakSwitch.checked !== page.requireNoBreak) noBreakSwitch.checked = page.requireNoBreak
        if (reflectorsSwitch.checked !== page.allowReflectors) reflectorsSwitch.checked = page.allowReflectors
        if (coolingSwitch.checked !== page.allowCooling) coolingSwitch.checked = page.allowCooling
        if (electricVentsSwitch.checked !== page.allowElectricVents) electricVentsSwitch.checked = page.allowElectricVents
        if (heatingCellsSwitch.checked !== page.allowHeatingCells) heatingCellsSwitch.checked = page.allowHeatingCells
        if (breedingCellsSwitch.checked !== page.allowBreedingCells) breedingCellsSwitch.checked = page.allowBreedingCells
        if (condensatorsSwitch.checked !== page.allowCondensators) condensatorsSwitch.checked = page.allowCondensators
        if (platingsSwitch.checked !== page.allowPlatings) platingsSwitch.checked = page.allowPlatings
        if (genFluidSwitch.checked !== page.genFluid) genFluidSwitch.checked = page.genFluid
    }

    function validateSettings() {
        var modes = reactorBridge.fuelModes(reactorBridge.versionIndex)
        if (modes.indexOf(page.fuelMode) < 0) page.fuelMode = "uranium"
        if (!reactorBridge.versions[reactorBridge.versionIndex].supportsFluid) page.genFluid = false
        if (page.selChambers < 0) page.selChambers = 0
        if (page.selChambers > 6) page.selChambers = 6
        if (page.effort < 0) page.effort = 0
        if (page.effort > 4) page.effort = 4
        if (page.objectiveKey === "enrichment") {
            page.allowBreedingCells = true
            page.allowHeatingCells = true
            page.allowPlatings = true
            if (page.maxHullPct > 70) page.maxHullPct = 70
        }
        page.syncControls()
    }

    function saveSettings() {
        if (page.restoring) return
        reactorBridge.generatorSettings = {
            "selChambers": page.selChambers,
            "fuelMode": page.fuelMode,
            "objectiveKey": page.objectiveKey,
            "targetText": page.targetText,
            "minEuText": page.minEuText,
            "maxFuelText": page.maxFuelText,
            "maxHullPct": page.maxHullPct,
            "requireStable": page.requireStable,
            "requireNoBreak": page.requireNoBreak,
            "allowReflectors": page.allowReflectors,
            "allowCooling": page.allowCooling,
            "allowElectricVents": page.allowElectricVents,
            "allowHeatingCells": page.allowHeatingCells,
            "allowBreedingCells": page.allowBreedingCells,
            "allowCondensators": page.allowCondensators,
            "allowPlatings": page.allowPlatings,
            "genFluid": page.genFluid,
            "effort": page.effort
        }
    }

    function restoreSettings() {
        var s = reactorBridge.generatorSettings
        if (s && s["selChambers"] !== undefined) {
            page.selChambers = s["selChambers"]
            page.fuelMode = s["fuelMode"] !== undefined ? s["fuelMode"] : page.fuelMode
            page.objectiveKey = s["objectiveKey"] !== undefined ? s["objectiveKey"] : page.objectiveKey
            page.targetText = s["targetText"] !== undefined ? s["targetText"] : page.targetText
            page.minEuText = s["minEuText"] !== undefined ? s["minEuText"] : page.minEuText
            page.maxFuelText = s["maxFuelText"] !== undefined ? s["maxFuelText"] : page.maxFuelText
            page.maxHullPct = s["maxHullPct"] !== undefined ? s["maxHullPct"] : page.maxHullPct
            page.requireStable = s["requireStable"] !== undefined ? s["requireStable"] : page.requireStable
            page.requireNoBreak = s["requireNoBreak"] !== undefined ? s["requireNoBreak"] : page.requireNoBreak
            page.allowReflectors = s["allowReflectors"] !== undefined ? s["allowReflectors"] : page.allowReflectors
            page.allowCooling = s["allowCooling"] !== undefined ? s["allowCooling"] : page.allowCooling
            page.allowElectricVents = s["allowElectricVents"] !== undefined ? s["allowElectricVents"] : page.allowElectricVents
            page.allowHeatingCells = s["allowHeatingCells"] !== undefined ? s["allowHeatingCells"] : page.allowHeatingCells
            page.allowBreedingCells = s["allowBreedingCells"] !== undefined ? s["allowBreedingCells"] : page.allowBreedingCells
            page.allowCondensators = s["allowCondensators"] !== undefined ? s["allowCondensators"] : page.allowCondensators
            page.allowPlatings = s["allowPlatings"] !== undefined ? s["allowPlatings"] : page.allowPlatings
            page.genFluid = s["genFluid"] !== undefined ? s["genFluid"] : page.genFluid
            page.effort = s["effort"] !== undefined ? s["effort"] : page.effort
        } else {
            page.selChambers = reactorBridge.chambers
            page.genFluid = reactorBridge.fluidMode && reactorBridge.versions[reactorBridge.versionIndex].supportsFluid
        }
        validateSettings()
        page.syncControls()
        page.restoring = false
        saveSettings()
    }

    Component.onCompleted: restoreSettings()

    SilicaFlickable {
        anchors.fill: parent
        contentHeight: column.height + Theme.paddingLarge

        VerticalScrollDecorator {}

        Column {
            id: column
            width: page.width
            spacing: Theme.paddingLarge

            PageHeader {
                title: qsTr("Generate reactor")
            }

            ValueButton {
                id: versionButton
                enabled: !reactorBridge.generating
                width: parent.width
                label: qsTr("Version")
                value: reactorBridge.versionNames[reactorBridge.versionIndex]
                onClicked: pageStack.animatorPush(Qt.resolvedUrl("VersionPickerPage.qml"))
            }

            Slider {
                id: genChambersSlider
                enabled: !reactorBridge.generating
                width: parent.width
                label: qsTr("Chambers: %1 (%2 x 6 grid)").arg(page.selChambers).arg(3 + page.selChambers)
                minimumValue: 0
                maximumValue: 6
                stepSize: 1
                value: page.selChambers
                valueText: page.selChambers
                onValueChanged: {
                    var v = Math.round(value)
                    if (v !== page.selChambers) {
                        page.selChambers = v
                        page.saveSettings()
                    }
                }
            }

            ComboBox {
                id: fuelCombo
                enabled: !reactorBridge.generating
                width: parent.width
                label: qsTr("Fuel")
                value: page.fuelLabel(page.fuelMode)
                menu: ContextMenu {
                    MenuItem {
                        text: page.fuelLabel("uranium")
                        visible: true
                        onClicked: { page.fuelMode = "uranium"; fuelCombo.currentIndex = 0; page.saveSettings() }
                    }
                    MenuItem {
                        text: page.fuelLabel("mox")
                        visible: reactorBridge.versions[reactorBridge.versionIndex].hasMox
                        onClicked: { page.fuelMode = "mox"; fuelCombo.currentIndex = 1; page.saveSettings() }
                    }
                    MenuItem {
                        text: page.fuelLabel("any")
                        visible: true
                        onClicked: { page.fuelMode = "any"; fuelCombo.currentIndex = 2; page.saveSettings() }
                    }
                    MenuItem {
                        text: page.fuelLabel("redstone")
                        visible: reactorBridge.versions[reactorBridge.versionIndex].enrichedVersion !== 0
                        onClicked: { page.fuelMode = "redstone"; fuelCombo.currentIndex = 3; page.saveSettings() }
                    }
                    MenuItem {
                        text: page.fuelLabel("blaze")
                        visible: reactorBridge.versions[reactorBridge.versionIndex].enrichedVersion !== 0
                        onClicked: { page.fuelMode = "blaze"; fuelCombo.currentIndex = 4; page.saveSettings() }
                    }
                    MenuItem {
                        text: page.fuelLabel("ender")
                        visible: reactorBridge.versions[reactorBridge.versionIndex].enrichedVersion !== 0
                        onClicked: { page.fuelMode = "ender"; fuelCombo.currentIndex = 5; page.saveSettings() }
                    }
                    MenuItem {
                        text: page.fuelLabel("netherstar")
                        visible: reactorBridge.versions[reactorBridge.versionIndex].enrichedVersion !== 0
                        onClicked: { page.fuelMode = "netherstar"; fuelCombo.currentIndex = 6; page.saveSettings() }
                    }
                    MenuItem {
                        text: page.fuelLabel("charcoal")
                        visible: reactorBridge.versions[reactorBridge.versionIndex].enrichedVersion !== 0
                        onClicked: { page.fuelMode = "charcoal"; fuelCombo.currentIndex = 7; page.saveSettings() }
                    }
                }
            }

            ComboBox {
                id: objectiveCombo
                enabled: !reactorBridge.generating
                width: parent.width
                label: qsTr("Objective")
                value: page.objectiveLabel(page.objectiveKey)
                menu: ContextMenu {
                    MenuItem { text: page.objectiveLabel("max_eu"); onClicked: { page.objectiveKey = "max_eu"; objectiveCombo.currentIndex = 0; page.saveSettings() } }
                    MenuItem { text: page.objectiveLabel("efficiency"); onClicked: { page.objectiveKey = "efficiency"; objectiveCombo.currentIndex = 1; page.saveSettings() } }
                    MenuItem { text: page.objectiveLabel("target_eu"); onClicked: { page.objectiveKey = "target_eu"; objectiveCombo.currentIndex = 2; page.saveSettings() } }
                    MenuItem { text: page.objectiveLabel("min_fuel"); onClicked: { page.objectiveKey = "min_fuel"; objectiveCombo.currentIndex = 3; page.saveSettings() } }
                    MenuItem {
                        text: page.objectiveLabel("enrichment")
                        onClicked: {
                            page.objectiveKey = "enrichment"
                            page.allowBreedingCells = true
                            page.allowHeatingCells = true
                            page.allowPlatings = true
                            if (page.maxHullPct > 70) page.maxHullPct = 70
                            objectiveCombo.currentIndex = 4
                            page.syncControls()
                            page.saveSettings()
                        }
                    }
                }
            }

            Label {
                visible: page.objectiveKey === "enrichment"
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                text: qsTr("Maximises enrichment progress per reactor tick using depleted isotope/fuel cells, lithium cells and Classic depleted enriched rods. Ignores Eu/t, requires every fuel rod to touch a breeding cell, and recycles breeding cells to measure continuous throughput.") +
                      (reactorBridge.versions[reactorBridge.versionIndex].hasHeatingCell
                       ? qsTr(" Targets the safe hull temperature range (up to 70%) using stacked heating cells and reactor plating for more heat capacity.")
                       : qsTr(" This Experimental version has no Heating Cell, so hull temperature is not targeted."))
                wrapMode: Text.Wrap
                font.pixelSize: Theme.fontSizeSmall
                color: Theme.secondaryColor
            }

            TextField {
                id: targetField
                enabled: !reactorBridge.generating
                visible: page.objectiveKey === "target_eu"
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                label: qsTr("Target Eu/t (mB/t in fluid mode)")
                text: page.targetText
                inputMethodHints: Qt.ImhFormattedNumbersOnly
                onTextChanged: {
                    if (text !== page.targetText) {
                        page.targetText = text
                        page.saveSettings()
                    }
                }
            }

            TextField {
                id: minEuField
                enabled: !reactorBridge.generating
                visible: page.objectiveKey !== "enrichment"
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                label: qsTr("Minimum Eu/t (mB/t in fluid mode; 0 = none)")
                text: page.minEuText
                inputMethodHints: Qt.ImhFormattedNumbersOnly
                onTextChanged: {
                    if (text !== page.minEuText) {
                        page.minEuText = text
                        page.saveSettings()
                    }
                }
            }

            TextField {
                id: maxFuelField
                enabled: !reactorBridge.generating
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                label: qsTr("Max fuel rod items (0 = unlimited)")
                text: page.maxFuelText
                inputMethodHints: Qt.ImhDigitsOnly
                onTextChanged: {
                    if (text !== page.maxFuelText) {
                        page.maxFuelText = text
                        page.saveSettings()
                    }
                }
            }

            Slider {
                id: hullSlider
                enabled: !reactorBridge.generating
                width: parent.width
                label: qsTr("Max hull heat")
                minimumValue: 10
                maximumValue: page.objectiveKey === "enrichment" ? 70 : 95
                stepSize: 5
                value: page.maxHullPct
                valueText: Math.round(page.maxHullPct) + "%"
                onValueChanged: {
                    var v = Math.round(value / 5) * 5
                    if (v !== page.maxHullPct) {
                        page.maxHullPct = v
                        page.saveSettings()
                    }
                }
            }

            TextSwitch {
                id: stableSwitch
                enabled: !reactorBridge.generating
                text: qsTr("Require stable thermal equilibrium")
                checked: page.requireStable
                onCheckedChanged: {
                    if (checked !== page.requireStable) {
                        page.requireStable = checked
                        page.saveSettings()
                    }
                }
            }
            TextSwitch {
                id: noBreakSwitch
                enabled: !reactorBridge.generating
                text: qsTr("Components must survive a full fuel cycle")
                checked: page.requireNoBreak
                onCheckedChanged: {
                    if (checked !== page.requireNoBreak) {
                        page.requireNoBreak = checked
                        page.saveSettings()
                    }
                }
            }
            TextSwitch {
                id: reflectorsSwitch
                enabled: !reactorBridge.generating
                text: qsTr("Allow neutron reflectors")
                checked: page.allowReflectors
                onCheckedChanged: {
                    if (checked !== page.allowReflectors) {
                        page.allowReflectors = checked
                        page.saveSettings()
                    }
                }
            }
            TextSwitch {
                id: coolingSwitch
                enabled: !reactorBridge.generating
                text: qsTr("Allow vents, exchangers and coolant cells")
                checked: page.allowCooling
                onCheckedChanged: {
                    if (checked !== page.allowCooling) {
                        page.allowCooling = checked
                        page.saveSettings()
                    }
                }
            }
            TextSwitch {
                id: electricVentsSwitch
                enabled: !reactorBridge.generating
                visible: reactorBridge.versions[reactorBridge.versionIndex].hasElectricVents
                text: qsTr("Allow electric heat vents")
                checked: page.allowElectricVents
                onCheckedChanged: {
                    if (checked !== page.allowElectricVents) {
                        page.allowElectricVents = checked
                        page.saveSettings()
                    }
                }
            }
            TextSwitch {
                id: heatingCellsSwitch
                enabled: !reactorBridge.generating
                visible: reactorBridge.versions[reactorBridge.versionIndex].hasHeatingCell
                         && !(page.genFluid && reactorBridge.versions[reactorBridge.versionIndex].classicSteam)
                text: qsTr("Allow heating cells")
                checked: page.allowHeatingCells
                onCheckedChanged: {
                    if (checked !== page.allowHeatingCells) {
                        page.allowHeatingCells = checked
                        page.saveSettings()
                    }
                }
            }
            TextSwitch {
                id: breedingCellsSwitch
                enabled: !reactorBridge.generating
                visible: reactorBridge.versions[reactorBridge.versionIndex].hasDepletedIsotope
                         || reactorBridge.versions[reactorBridge.versionIndex].hasLithium
                         || reactorBridge.versions[reactorBridge.versionIndex].enrichedVersion !== 0
                text: qsTr("Allow breeding cells (depleted isotope / lithium / depleted enriched rods)")
                checked: page.allowBreedingCells
                onCheckedChanged: {
                    if (checked !== page.allowBreedingCells) {
                        page.allowBreedingCells = checked
                        page.saveSettings()
                    }
                }
            }
            TextSwitch {
                id: condensatorsSwitch
                enabled: !reactorBridge.generating
                text: qsTr("Allow condensators")
                checked: page.allowCondensators
                onCheckedChanged: {
                    if (checked !== page.allowCondensators) {
                        page.allowCondensators = checked
                        page.saveSettings()
                    }
                }
            }
            TextSwitch {
                id: platingsSwitch
                enabled: !reactorBridge.generating
                text: qsTr("Allow reactor plating")
                checked: page.allowPlatings
                onCheckedChanged: {
                    if (checked !== page.allowPlatings) {
                        page.allowPlatings = checked
                        page.saveSettings()
                    }
                }
            }
            TextSwitch {
                id: genFluidSwitch
                enabled: !reactorBridge.generating
                visible: reactorBridge.versions[reactorBridge.versionIndex].supportsFluid
                text: reactorBridge.versions[reactorBridge.versionIndex].classicSteam
                      ? qsTr("Steam reactor mode")
                      : (reactorBridge.versions[reactorBridge.versionIndex].legacySteam
                         ? qsTr("Steam conversion (BuildCraft)")
                         : qsTr("Fluid reactor (hot coolant)"))
                checked: page.genFluid
                onCheckedChanged: {
                    if (checked !== page.genFluid) {
                        page.genFluid = checked
                        page.saveSettings()
                    }
                }
            }

            ComboBox {
                id: effortCombo
                enabled: !reactorBridge.generating
                width: parent.width
                label: qsTr("Search effort")
                value: page.effortOptionText(page.effort)
                menu: ContextMenu {
                    MenuItem { text: page.effortOptionText(0); onClicked: { page.effort = 0; effortCombo.currentIndex = 0; page.saveSettings() } }
                    MenuItem { text: page.effortOptionText(1); onClicked: { page.effort = 1; effortCombo.currentIndex = 1; page.saveSettings() } }
                    MenuItem { text: page.effortOptionText(2); onClicked: { page.effort = 2; effortCombo.currentIndex = 2; page.saveSettings() } }
                    MenuItem { text: page.effortOptionText(3); onClicked: { page.effort = 3; effortCombo.currentIndex = 3; page.saveSettings() } }
                    MenuItem { text: page.effortOptionText(4); onClicked: { page.effort = 4; effortCombo.currentIndex = 4; page.saveSettings() } }
                }
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                text: qsTr("Search budget: %1 attempts across %2 restarts")
                      .arg(page.formatAttempts(reactorBridge.attemptsForEffort(page.effort)))
                      .arg(reactorBridge.restartsForEffort(page.effort))
                wrapMode: Text.Wrap
                font.pixelSize: Theme.fontSizeSmall
                color: Theme.secondaryColor
            }

            Label {
                visible: page.effort >= 3
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                text: qsTr("Extreme runs 10x and Nuclear 100x the Thorough search. They take a long time; Cancel stops the search and keeps the best layout found so far.")
                wrapMode: Text.Wrap
                font.pixelSize: Theme.fontSizeSmall
                color: Theme.secondaryColor
            }

            Button {
                id: generateButton
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                text: reactorBridge.generating
                      ? qsTr("Generating... ") + reactorBridge.generationProgress + "%"
                      : qsTr("Generate layout")
                enabled: !reactorBridge.generating
                onClicked: {
                    page.validateSettings()
                    page.saveSettings()
                    var criteria = {
                        versionIndex: reactorBridge.versionIndex,
                        chambers: page.selChambers,
                        objective: page.objectiveKey,
                        targetEu: parseFloat(page.targetText) || 0,
                        minEu: page.objectiveKey === "enrichment" ? 0 : (parseFloat(page.minEuText) || 0),
                        maxHullPct: page.maxHullPct,
                        requireStable: page.requireStable,
                        requireNoBreak: page.requireNoBreak,
                        maxFuelItems: parseInt(page.maxFuelText) || 0,
                        fuelMode: page.fuelMode,
                        allowReflectors: page.allowReflectors,
                        allowCooling: page.allowCooling,
                        allowElectricVents: page.allowElectricVents,
                        allowHeatingCells: page.allowHeatingCells,
                        allowBreedingCells: page.allowBreedingCells,
                        allowCondensators: page.allowCondensators,
                        allowPlatings: page.allowPlatings,
                        fluidMode: page.genFluid && reactorBridge.versions[reactorBridge.versionIndex].supportsFluid,
                        effort: page.effort,
                        seed: 0
                    }
                    reactorBridge.generate(criteria)
                }
            }

            Button {
                visible: reactorBridge.generating
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                text: qsTr("Cancel")
                onClicked: reactorBridge.cancelGeneration()
            }

            Rectangle {
                visible: reactorBridge.generating
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                height: Theme.paddingMedium
                radius: 3
                color: Theme.rgba("#000000", 0.35)
                Rectangle {
                    width: parent.width * Math.max(0, Math.min(1, reactorBridge.generationProgress / 100))
                    height: parent.height
                    radius: 3
                    color: Theme.highlightColor
                }
            }

            Label {
                visible: reactorBridge.generating
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                horizontalAlignment: Text.AlignHCenter
                text: qsTr("%1% · %2 / %3 attempts")
                      .arg(reactorBridge.generationProgress)
                      .arg(page.formatAttempts(reactorBridge.generationAttempts))
                      .arg(page.formatAttempts(reactorBridge.generationTotalAttempts))
                font.pixelSize: Theme.fontSizeMedium
                color: Theme.primaryColor
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                text: reactorBridge.generationStatus
                wrapMode: Text.Wrap
                font.pixelSize: Theme.fontSizeMedium
                color: Theme.secondaryColor
            }
        }
    }

    Connections {
        target: reactorBridge
        onVersionIndexChanged: {
            page.validateSettings()
            page.syncControls()
            page.saveSettings()
        }
        onGenerationFinished: {
            if (feasible && pageStack.currentPage === page && page.status === PageStatus.Active)
                pageStack.pop()
        }
    }
}
