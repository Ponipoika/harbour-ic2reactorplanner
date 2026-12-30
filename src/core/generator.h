#ifndef IC2_GENERATOR_H
#define IC2_GENERATOR_H

#include "simulator.h"
#include "types.h"

#include <functional>
#include <string>
#include <vector>

namespace ic2 {

struct GeneratorCriteria {
    int versionIndex = -1; // -1 = default Exp 1.12.2
    int chambers = 6;
    std::string objective = "max_eu"; // max_eu, efficiency, target_eu, min_fuel
    double targetEu = 0.0;
    double minEu = 0.0;
    double maxHullPct = 80.0;
    bool requireStable = true;
    bool requireNoBreak = false;
    int maxFuelItems = 0; // 0 = unlimited
    std::string fuelMode = "uranium"; // uranium, mox, any, redstone, blaze, ender, netherstar, charcoal
    bool allowReflectors = false;
    bool allowCooling = true;
    bool allowElectricVents = true;
    bool allowHeatingCells = false;
    bool allowBreedingCells = false;
    bool allowCondensators = true;
    bool allowPlatings = false;
    bool fluidMode = false;
    int effort = 1; // 0 fast, 1 medium, 2 thorough, 3 extreme (x10), 4 nuclear (x100)
    unsigned int seed = 0;
};

struct GeneratorResult {
    bool ok = false;
    bool feasible = false;
    std::string message;
    Layout layout;
    SimStats stats;
    int evaluated = 0;
    double score = 0.0;
};

class Generator {
public:
    typedef std::function<void(int percent, int evaluated, int feasibleCount)> ProgressFn;
    typedef std::function<bool()> CancelFn;

    static int totalEvaluationsForEffort(int effort);
    static int restartsForEffort(int effort);
    static int searchHorizonForEffort(int effort);

    Generator(const GeneratorCriteria& criteria, ProgressFn progress, CancelFn cancel);
    GeneratorResult run();
    bool paletteContains(const std::string& componentKey) const;

private:
    struct Eval {
        double raw = -1e18;
        double penalized = -1e18;
        bool feasible = false;
        SimStats stats;
    };

    GeneratorCriteria criteria;
    ProgressFn progress;
    CancelFn cancel;
    int evaluated;
    int feasibleFound;
    std::vector<int> fuelIds;
    std::vector<int> coolerIds;
    std::vector<int> allIds;
    const VersionProfile *ver;

    static double energyMetric(const SimStats &st);
    void buildPalette();
    Eval evaluate(const Layout &layout, int horizon) const;
    Layout makeSeed(int kind, unsigned int seedVal) const;
    void repairEnrichmentLayout(Layout &layout) const;
    void validateFinal(const Layout &layout, SimStats &stats, bool &feasible, std::string &message) const;
};

} // namespace ic2

#endif
