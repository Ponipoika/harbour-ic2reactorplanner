#include "types.h"
#include "simulator.h"
#include "generator.h"
#include <cstdio>
#include <cstdlib>
#include <string>
#include <chrono>
using namespace ic2;

static void printLayout(const Layout &l, const VersionProfile &v) {
    int w = 3 + l.chambers;
    for (int y = 0; y < 6; ++y) {
        printf("  ");
        for (int x = 0; x < w; ++x) {
            const ComponentSpec *s = componentById(l.at(x,y).compId);
            if (!s) printf(" .  ");
            else printf("%-4s", s->shortName.c_str());
        }
        printf("\n");
    }
    (void)v;
}

static void runCase(const char *verKey, int chambers, const char *fuel, const char *obj, double target, double minEu, int maxFuel, bool refl, bool cond, bool plat, bool fluid, int effort, const char *label) {
    const VersionProfile *v = versionByKey(verKey);
    GeneratorCriteria c;
    c.versionIndex = v->index;
    c.chambers = chambers;
    c.fuelMode = fuel;
    c.objective = obj;
    c.targetEu = target;
    c.minEu = minEu;
    c.maxFuelItems = maxFuel;
    c.allowReflectors = refl;
    c.allowCondensators = cond;
    c.allowPlatings = plat;
    c.fluidMode = fluid;
    c.requireStable = true;
    c.effort = effort;
    c.seed = 424242;
    auto t0 = std::chrono::steady_clock::now();
    Generator gen(c, nullptr, nullptr);
    GeneratorResult r = gen.run();
    auto t1 = std::chrono::steady_clock::now();
    double ms = std::chrono::duration_cast<std::chrono::milliseconds>(t1-t0).count();
    printf("=== %s (%s ch=%d %s %s fluid=%d effort=%d) ===\n", label, verKey, chambers, fuel, obj, fluid?1:0, effort);
    printf("feasible=%d ok=%d eval=%d time=%.0fms eu=%.1f hull=%.1f%% stable=%d compLife=%.0f fuelLife=%.0f msg=%s\n",
           r.feasible?1:0, r.ok?1:0, r.evaluated, ms, r.stats.euPerTick, r.stats.maxHullPct,
           r.stats.stable?1:0, r.stats.componentLifeTicks, r.stats.fuelLifeTicks, r.message.c_str());
    if (r.ok) {
        printf("components=%d fuelItems=%d fuelElements=%d hotCoolant=%.1f steam=%.1f\n",
               r.layout.componentCount(), r.layout.fuelItemCount(), r.layout.fuelElementCount(),
               r.stats.hotCoolantPerTick, r.stats.steamPerTick);
        printLayout(r.layout, *v);
    }
    fflush(stdout);
}

int main(int argc, char **argv) {
    setvbuf(stdout, nullptr, _IONBF, 0);
    if (argc > 1) {
        // interactive-ish: ver ch fuel obj target minEu maxFuel refl cond plat fluid effort
        runCase(argv[1], atoi(argv[2]), argv[3], argv[4], atof(argv[5]), atof(argv[6]), atoi(argv[7]),
                atoi(argv[8])!=0, atoi(argv[9])!=0, atoi(argv[10])!=0, atoi(argv[11])!=0, atoi(argv[12]), "custom");
        return 0;
    }
    runCase("exp_1_12_2", 0, "uranium", "max_eu", 0,0,0, false, true, false, false, 1, "small");
    runCase("exp_1_12_2", 2, "uranium", "max_eu", 0,0,0, false, true, false, false, 1, "medium");
    runCase("exp_1_12_2", 6, "uranium", "max_eu", 0,0,0, false, true, false, false, 1, "full");
    runCase("exp_1_12_2", 6, "uranium", "efficiency", 0,0,0, false, true, false, false, 1, "eff");
    runCase("exp_1_12_2", 6, "uranium", "target_eu", 200,0,0, false, true, false, false, 1, "target");
    runCase("exp_1_12_2", 6, "uranium", "min_fuel", 0,100,0, false, true, false, false, 1, "minfuel");
    runCase("exp_1_12_2", 6, "uranium", "max_eu", 0,0,0, true, true, false, false, 1, "refl");
    runCase("exp_1_12_2", 6, "uranium", "max_eu", 0,0,0, false, true, false, true, 1, "fluid");
    runCase("classic_1_19_2", 6, "uranium", "max_eu", 0,0,0, false, true, false, false, 1, "c1192");
    runCase("classic_1_12_2", 6, "uranium", "max_eu", 0,0,0, false, true, false, false, 1, "c112");
    runCase("legacy_1_5_2", 6, "uranium", "max_eu", 0,0,0, false, true, false, false, 1, "legacy");
    return 0;
}
