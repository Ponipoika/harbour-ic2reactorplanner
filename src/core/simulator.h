#ifndef IC2_SIMULATOR_H
#define IC2_SIMULATOR_H

#include "types.h"

#include <string>
#include <vector>

namespace ic2 {

struct CellReport {
    int x = 0;
    int y = 0;
    int compId = 0;
    std::string key;
    std::string name;
    std::string shortName;
    std::string color;
    std::string category;
    int heat = 0;
    int maxHeat = 0;
    int damage = 0;
    int maxDamage = 0;
    int stackSize = 1;
    double heatRate = 0.0;
    double damageRate = 0.0;
    double lifetimeTicks = -1.0; // -1 = not breaking / infinite
    bool wearCell = false;
    int breedPulses = 0;
};

struct SimStats {
    bool valid = true;
    bool meltdown = false;
    int meltdownTick = -1;
    double euPerTick = 0.0;
    double outputUnitsPerTick = 0.0;
    double heatGeneratedPerTick = 0.0;
    double hullHeatStart = 0.0;
    double hullHeatEnd = 0.0;
    double hullHeatMax = 0.0;
    double hullHeatDelta = 0.0;
    double hullHeatRate = 0.0;
    double maxHullPct = 0.0;
    double hullCapacity = 10000.0;
    bool stableHull = true;
    bool stableComponents = true;
    bool stable = true;
    bool componentBroken = false;
    int firstBreakTick = -1;
    std::string firstBreakName;
    int firstBreakX = -1;
    int firstBreakY = -1;
    int fuelItems = 0;
    int fuelElements = 0;
    double fuelLifeTicks = 1e18;
    double componentLifeTicks = 1e18;
    std::string componentLifeName;
    double totalEuPerFuelCycle = 0.0;
    double efficiency = 0.0; // EU/t per fuel element
    double explosionPower = 0.0;
    double hotCoolantPerTick = 0.0;
    double steamPerTick = 0.0;
    double huPerTick = 0.0;
    int ticksSimulated = 0;
    double initialHullHeat = 0.0;
    bool fluidMode = false;
    bool steamMode = false;
    int breedingCells = 0;
    int productiveBreedingCells = 0;
    double breedingPulsesPerTick = 0.0;
    double breedingProgressPerTick = 0.0;
    double breedingCyclesPerTick = 0.0;
    std::vector<CellReport> cells;

    // internal helper values used by the generator
    double componentMaxFill = 0.0;
    double componentMaxRate = 0.0;
};

class ReactorSim {
public:
    ReactorSim(const Layout& layout, const VersionProfile& ver, bool fluidMode,
               bool producing, int initialHullOverride = -1, bool recycleBreeding = false);

    SimStats run(int horizonTicks, bool collectCells, int window = 100);

private:
    enum Phase { LegacyCombined, EnergyOnly, HeatOnly };

    struct Cell {
        int compId = 0;
        const ComponentSpec *spec = nullptr;
        int heat = 0;   // thermal buffer (coolant, vents, exchanger, ...)
        int damage = 0; // wear or condensator storage
        double aux = 0.0; // Classic steam-vent heat-storage accumulator
        int breedPulses = 0; // pulses received over the run
        int peakHeat = 0;   // peak thermal storage during the run
        int peakDamage = 0; // peak condensator stored heat
        int stackSize = 1;
        int pumpDirs = 5; // Classic 1.19.2 heat-pump direction bitmask
        bool alive = false;
    };

    struct Snapshot {
        int hull = 0;
        int heat[54];
        int damage[54];
        unsigned char alive[54];
    };

    const Layout& layout;
    const VersionProfile& ver;
    int width;
    bool fluidMode;
    bool steamMode;
    bool producing;
    bool recycleBreeding;
    int hullHeat;
    int maxHeat;
    double hem;
    double tickOutput;
    double tickEu;
    int tickGenerated;
    int emitHeatBuffer;
    double tickHotCoolant;
    double tickHu;
    double tickSteam;
    int tickBreedPulses;
    double tickBreedProgress;
    int tickBreedCycles;
    int ticks;
    bool meltdown;
    int meltdownTick;

    bool firstBreakRecorded;
    int firstBreakTick;
    std::string firstBreakName;
    int firstBreakX;
    int firstBreakY;

    Cell grid[54];

    int idx(int x, int y) const { return y * 9 + x; }
    bool inBounds(int x, int y) const { return x >= 0 && x < width && y >= 0 && y < 6; }
    Cell* cellAt(int x, int y) {
        if (!inBounds(x, y)) return nullptr;
        Cell &c = grid[idx(x, y)];
        return c.alive ? &c : nullptr;
    }
    const Cell* cellAt(int x, int y) const {
        if (!inBounds(x, y)) return nullptr;
        const Cell &c = grid[idx(x, y)];
        return c.alive ? &c : nullptr;
    }

    void recordBreak(int x, int y, const Cell &c);
    void destroyCell(int x, int y);
    bool canStoreHeat(const Cell &c) const;
    int currentHeatForExchange(const Cell &c) const;
    int maxHeatOf(const Cell &c) const;
    int alterHeat(int x, int y, int amount);
    int alterHeatCell(Cell &c, int x, int y, int amount);

    // Per-cell processing
    void processCell(int x, int y, Phase phase);
    void processFuel(int x, int y, Phase phase);
    void processVent(int x, int y, Phase phase);
    void processComponentVent(int x, int y, Phase phase);
    void processExchanger(int x, int y, Phase phase);
    void processBalancer(int x, int y);
    void processHeatPump(int x, int y);
    void processHeatingCell(int x, int y);

    // Fuel helpers
    double fuelPulseValue(const Cell &c) const;
    bool acceptPulse(int tx, int ty, int sx, int sy, Phase phase);
    void wearReflector(int x, int y);
    void updateDepleted(int x, int y);
    void updateLithium(int x, int y);
    void distributeHeat(int x, int y, int heat, const int (*off)[2], int offCount);

    void heatEffects();
    void step();
    Snapshot snapshot() const;
    double explosionPowerForLayout(const Layout& layout) const;
    SimStats buildStats(const Layout& layout, int horizon, int window,
                        bool collectCells, const Snapshot *startSnap,
                        const Snapshot *endSnap, int windowTicks,
                        double sumEu, double sumOutput, double sumGenerated,
                        double sumHu, double sumHuRaw, double sumSteam,
                        double sumBreedPulses, double sumBreedProgress,
                        double sumBreedCycles,
                        int hullStart, int hullMax, int simulated) const;
};

SimStats simulateLayout(const Layout& layout, const VersionProfile& ver,
                        int horizonTicks = 1200, bool collectCells = true,
                        bool fluidMode = false, int initialHullOverride = -1,
                        bool recycleBreeding = false);

} // namespace ic2

#endif
