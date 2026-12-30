#ifndef IC2_TYPES_H
#define IC2_TYPES_H

#include <array>
#include <cmath>
#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace ic2 {

enum class Family { Legacy, Experimental, Classic, Classic1192 };

struct VersionProfile {
    int index = 0;
    std::string key;
    std::string name;
    std::string shortName;
    std::string familyName;
    Family family = Family::Legacy;

    int rodLife = 10000;
    int moxLife = 10000;
    bool twoPass = false;
    bool heatPassFirst = false;
    bool rodDamageInEnergyPass = false;
    bool reflectorBounce = false;
    int reflectorLife = 10000;
    int thickReflectorLife = 40000;
    bool hasIridiumReflector = false;
    bool hasMox = false;
    bool supportsFluid = false;
    double fluidModifier = 0.0;
    bool classicSteam = false;
    bool legacySteam = false;
    bool hasLithium = false;
    bool hasHeatingCell = false;
    bool hasDepletedIsotope = false;
    int depletedIsotopeLife = 0;
    int depletedIsotopeMode = 0; // 1 legacy countdown, 2 exp count up /3000, 3 classic 1192 count up /1000
    bool hasElectricVents = false;
    bool hasSteamVents = false;
    bool hasBalancers = false;
    bool hasHeatPump = false;
    bool hasHeatSpreader = false;
    int enrichedVersion = 0; // 1 = Classic Era A 1.7.10, 2 = Era B 1.10.2/1.12.2, 3 = Era C 1.19.2
    int tier = 0;
    double euMultiplier = 5.0;
    double steamReactorMultiplier = 1.0;
};

const std::vector<VersionProfile>& versions();
const VersionProfile* versionByIndex(int idx);
const VersionProfile* versionByKey(const std::string& key);
int versionIndexByKey(const std::string& key);

enum class CompCategory {
    Empty,
    Fuel,
    Reflector,
    Coolant,
    Condensator,
    Vent,
    ComponentVent,
    Exchanger,
    Plating,
    DepletedIsotope,
    Lithium,
    HeatingCell,
    HeatPump
};

struct FuelStats {
    int durability = 0;
    double energyPerPulse = 0.0;
    double heatModifier = 1.0;
    int pulseArea = 4;
    int pulseRate = 1;
    int connectionPulses = 1;
    int heatArea = 4;
    bool rayPulse = false;
    bool moxStyle = false;
    double explosionPerRod = 2.0;
    int rods = 1;
};

struct ComponentSpec {
    int id = 0;
    std::string key;
    std::string name;
    std::string shortName;
    std::string color;
    CompCategory cat = CompCategory::Empty;
    int expId = 0;
    bool plannerOnly = false;
    bool standardUranium = false;
    bool moxFuel = false;
    int rods = 0;
    int enrichedKind = 0; // 1 redstone, 2 blaze, 3 ender, 4 netherstar, 5 charcoal
    int pulseArea = 4;
    int pulseRate = 1;
    double energyPerPulse = 0.0;
    double heatModifier = 1.0;
    int durability = 0;
    bool isIridium = false;
    int reflectorLife = 0;
    int capacity = 0;
    int selfVent = 0;
    int reactorVent = 0;
    int sideVent = 0;
    int switchSide = 0;
    int switchReactor = 0;
    bool electricVent = false;
    bool steamVent = false;
    int maxHeatAdd = 0;
    double hemMod = 1.0;
    double explosionMod = 1.0;
    int depletedLife = 0;
    int depletedMode = 0;
};

const std::vector<ComponentSpec>& components();
const ComponentSpec* componentById(int id);
const ComponentSpec* componentByKey(const std::string& key);
int componentIdByKey(const std::string& key);
bool componentAvailable(const ComponentSpec& spec, const VersionProfile& ver);
bool componentActive(const ComponentSpec& spec, const VersionProfile& ver, bool fluidMode);
FuelStats fuelStatsFor(const ComponentSpec& spec, const VersionProfile& ver);
int effectiveDurability(const ComponentSpec& spec, const VersionProfile& ver);
int effectiveCapacity(const ComponentSpec& spec, const VersionProfile& ver);
int effectiveReflectorLife(const ComponentSpec& spec, const VersionProfile& ver);
int effectiveSelfVent(const ComponentSpec& spec, const VersionProfile& ver);
int effectiveReactorVent(const ComponentSpec& spec, const VersionProfile& ver);
int effectiveDepletedMode(const ComponentSpec& spec, const VersionProfile& ver);
int effectiveDepletedLife(const ComponentSpec& spec, const VersionProfile& ver);
bool isEnrichedDepletedRod(const ComponentSpec& spec);
std::string categoryName(CompCategory cat);

struct LayoutCell {
    int compId = 0;
    int initialHeat = 0;
    int automationThreshold = 9000;
    int reactorPause = 0;
    int stackSize = 1;
    bool hasAutomationThreshold = false;
    bool hasReactorPause = false;
    int pumpDirs = 5;
};

struct Layout {
    int chambers = 6;
    std::array<LayoutCell, 54> cells;
    int initialHullHeat = 0;
    bool fluidMode = false;
    bool pulsed = false;
    bool automated = false;
    bool usingCoolantInjectors = false;
    int onPulse = 5000000;
    int offPulse = 0;
    int suspendTemp = 120000;
    int resumeTemp = 120000;
    int maxSimulationTicks = 5000000;
    bool recycleBreeding = false;

    Layout() {
        for (auto &c : cells) c = LayoutCell();
    }
    int width() const { return 3 + chambers; }
    LayoutCell& at(int x, int y) { return cells[y * 9 + x]; }
    const LayoutCell& at(int x, int y) const { return cells[y * 9 + x]; }
    int usedChambers() const;
    void clear() {
        for (auto &c : cells) c = LayoutCell();
        initialHullHeat = 0;
        fluidMode = false;
    }
    int componentCount() const;
    int fuelItemCount() const;
    int fuelElementCount() const;
};

} // namespace ic2

#endif
