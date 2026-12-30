#include "types.h"
#include "simulator.h"
#include "tokencodec.h"
#include "generator.h"
#include "materials.h"
#include <cstdio>
#include <cmath>
#include <string>

using namespace ic2;

static int failures = 0;
#define CHECK(cond, msg) do { if (!(cond)) { printf("FAIL: %s (line %d)\n", msg, __LINE__); failures++; } else { printf("ok: %s\n", msg); } } while(0)
#define CHECK_NEAR(a,b,eps,msg) do { double _a=(a), _b=(b); if (std::fabs(_a-_b) > (eps)) { printf("FAIL: %s got %.6f expected %.6f (line %d)\n", msg, _a, _b, __LINE__); failures++; } else { printf("ok: %s = %.3f\n", msg, _a); } } while(0)

static Layout makeDemo()
{
    Layout l; l.chambers = 0;
    int rod = componentIdByKey("uranium_single");
    int vent = componentIdByKey("heat_vent");
    l.at(1,2).compId = rod;
    l.at(0,2).compId = vent; l.at(2,2).compId = vent; l.at(1,1).compId = vent; l.at(1,3).compId = vent;
    return l;
}

int main()
{
    setvbuf(stdout, nullptr, _IONBF, 0);
    const VersionProfile *exp112 = versionByKey("exp_1_12_2");
    const VersionProfile *legacy147 = versionByKey("legacy_1_4_7");
    const VersionProfile *classic112 = versionByKey("classic_1_12_2");
    const VersionProfile *classic1192 = versionByKey("classic_1_19_2");
    CHECK(exp112 && legacy147 && classic112 && classic1192, "versions exist");

    // Demo layout: one rod + four heat vents
    {
        Layout l = makeDemo();
        SimStats s = simulateLayout(l, *exp112, 500, true);
        CHECK_NEAR(s.euPerTick, 5.0, 1e-6, "demo EU/t");
        CHECK_NEAR(s.heatGeneratedPerTick, 4.0, 1e-6, "demo heat/t");
        CHECK(s.stable, "demo stable");
        CHECK_NEAR(s.hullHeatEnd, 0.0, 1e-6, "demo hull 0");
        CHECK(!s.meltdown, "demo no meltdown");
        CHECK_NEAR(s.explosionPower, 12.0, 1e-6, "demo explosion power");
    }

    // Bare single rod: outputs 5 EU/t, generates 4 heat/tick, heats hull
    {
        Layout l; l.chambers=0; l.at(1,2).compId = componentIdByKey("uranium_single");
        SimStats s = simulateLayout(l, *exp112, 500, true);
        CHECK_NEAR(s.euPerTick, 5.0, 1e-6, "bare single EU/t");
        CHECK_NEAR(s.heatGeneratedPerTick, 4.0, 1e-6, "bare single heat/t");
        CHECK(!s.stable, "bare single unstable");
        CHECK(s.hullHeatEnd > 1500, "bare single hull heats");
    }

    // Rod sizes
    {
        Layout l; l.chambers=0; l.at(1,2).compId = componentIdByKey("uranium_dual");
        SimStats s = simulateLayout(l, *exp112, 10, false);
        CHECK_NEAR(s.euPerTick, 20.0, 1e-6, "dual EU/t");
        CHECK_NEAR(s.heatGeneratedPerTick, 24.0, 1e-6, "dual heat/t");
    }
    {
        Layout l; l.chambers=0; l.at(1,2).compId = componentIdByKey("uranium_quad");
        SimStats s = simulateLayout(l, *exp112, 10, false);
        CHECK_NEAR(s.euPerTick, 60.0, 1e-6, "quad EU/t");
        CHECK_NEAR(s.heatGeneratedPerTick, 96.0, 1e-6, "quad heat/t");
    }

    // Reflector single rod
    {
        Layout l; l.chambers=0; l.at(1,2).compId = componentIdByKey("uranium_single"); l.at(2,2).compId = componentIdByKey("neutron_reflector");
        SimStats s = simulateLayout(l, *legacy147, 10, false);
        CHECK_NEAR(s.euPerTick, 10.0, 1e-6, "legacy reflector EU/t");
        CHECK_NEAR(s.heatGeneratedPerTick, 12.0, 1e-6, "legacy reflector heat/t");
        SimStats s2 = simulateLayout(l, *exp112, 10, false);
        CHECK_NEAR(s2.euPerTick, 10.0, 1e-6, "exp reflector EU/t");
        CHECK_NEAR(s2.heatGeneratedPerTick, 12.0, 1e-6, "exp reflector heat/t");
    }

    // MOX in fluid mode at high hull heat
    {
        Layout l; l.chambers=0; l.at(1,2).compId = componentIdByKey("mox_single"); l.initialHullHeat = 6000;
        SimStats s = simulateLayout(l, *exp112, 5, false, true, 6000);
        CHECK_NEAR(s.outputUnitsPerTick, 3.4, 0.02, "fluid MOX output units");
        CHECK_NEAR(s.heatGeneratedPerTick, 8.0, 1e-5, "fluid MOX heat");
    }

    // Classic enriched fuels
    {
        Layout l; l.chambers=0; l.at(1,2).compId = componentIdByKey("redstone_single");
        SimStats s = simulateLayout(l, *classic112, 10, false);
        CHECK_NEAR(s.euPerTick, 10.0, 1e-6, "classic redstone EU/t");
        CHECK_NEAR(s.heatGeneratedPerTick, 6.0, 1e-6, "classic redstone heat/t");
    }
    {
        Layout l; l.chambers=0; l.at(1,2).compId = componentIdByKey("ender_single");
        SimStats s = simulateLayout(l, *classic1192, 10, false);
        CHECK_NEAR(s.euPerTick, 40.0, 1e-6, "classic1192 ender EU/t (x20)");
        CHECK_NEAR(s.heatGeneratedPerTick, 1.0, 1e-6, "classic1192 ender heat/t");
    }

    // Classic 1.19.2 baseline and worked reference numbers
    {
        Layout l; l.chambers=0; l.at(1,2).compId = componentIdByKey("uranium_single");
        SimStats s = simulateLayout(l, *classic1192, 10, false);
        CHECK_NEAR(s.euPerTick, 20.0, 1e-6, "classic1192 single EU/t");
        CHECK_NEAR(s.heatGeneratedPerTick, 4.0, 1e-6, "classic1192 single heat/t");
    }
    {
        Layout l; l.chambers=0;
        int q = componentIdByKey("uranium_quad");
        l.at(0,0).compId=q; l.at(1,0).compId=q; l.at(0,1).compId=q; l.at(1,1).compId=q;
        SimStats s = simulateLayout(l, *classic1192, 10, false);
        CHECK_NEAR(s.euPerTick, 1600.0, 1e-6, "classic1192 2x2 quad EU/t");
        CHECK_NEAR(s.heatGeneratedPerTick, 960.0, 1e-6, "classic1192 2x2 quad heat/t");
    }
    {
        Layout l; l.chambers=1; // width 4 fits 3x3 block
        int q = componentIdByKey("uranium_quad");
        for (int y=0;y<3;++y) for (int x=0;x<3;++x) l.at(x,y).compId=q;
        SimStats s = simulateLayout(l, *classic1192, 10, false);
        CHECK_NEAR(s.euPerTick, 4080.0, 1e-6, "classic1192 3x3 quad EU/t");
        CHECK_NEAR(s.heatGeneratedPerTick, 2752.0, 1e-6, "classic1192 3x3 quad heat/t");
    }

    // Classic 1.19.2 Ender Pearl row/column ray
    {
        Layout l; l.chambers=6;
        l.at(1,2).compId = componentIdByKey("ender_single");
        l.at(0,2).compId = componentIdByKey("neutron_reflector");
        l.at(4,2).compId = componentIdByKey("neutron_reflector");
        l.at(1,5).compId = componentIdByKey("neutron_reflector");
        l.at(2,3).compId = componentIdByKey("neutron_reflector");
        // Coolant in the 3x3 heat area (does not block the ray)
        l.at(2,2).compId = componentIdByKey("coolant_10k");
        SimStats s = simulateLayout(l, *classic1192, 10, true);
        CHECK_NEAR(s.euPerTick, 120.0, 1e-6, "classic1192 ender ray EU/t");
        CHECK_NEAR(s.heatGeneratedPerTick, 15.0, 1e-6, "classic1192 ender ray heat/t");
        bool foundCoolant = false;
        for (size_t i=0;i<s.cells.size();++i) {
            if (s.cells[i].x==2 && s.cells[i].y==2) {
                foundCoolant = true;
                CHECK(s.cells[i].heat == 150, "classic1192 ender heat goes to 3x3 neighbor");
            }
        }
        CHECK(foundCoolant, "classic1192 ender coolant cell report");
    }

    // Classic 1.19.2 Nether Star connection pulses (2 pulses/tick * 3 per connection)
    {
        Layout l; l.chambers=0;
        l.at(1,2).compId = componentIdByKey("netherstar_single");
        l.at(2,2).compId = componentIdByKey("neutron_reflector");
        SimStats s = simulateLayout(l, *classic1192, 10, false);
        CHECK_NEAR(s.euPerTick, 240.0, 1e-6, "classic1192 nether star + reflector EU/t");
        CHECK_NEAR(s.heatGeneratedPerTick, 172.0, 1e-6, "classic1192 nether star connection pulses heat/t");
    }
    {
        Layout l; l.chambers=0;
        l.at(1,2).compId = componentIdByKey("netherstar_single");
        SimStats s = simulateLayout(l, *classic1192, 10, false);
        CHECK_NEAR(s.euPerTick, 200.0, 1e-6, "classic1192 nether star isolated EU/t");
        CHECK_NEAR(s.heatGeneratedPerTick, 14.0, 1e-6, "classic1192 nether star isolated heat/t");
    }

    // Classic reflectors are flat +1 even with Ender Pearl (no bounce)
    {
        Layout l; l.chambers=0;
        l.at(1,2).compId = componentIdByKey("ender_single");
        l.at(2,2).compId = componentIdByKey("neutron_reflector");
        SimStats s = simulateLayout(l, *classic1192, 10, false);
        CHECK_NEAR(s.euPerTick, 60.0, 1e-6, "classic1192 reflector flat +1 with Ender");
    }

    // Classic iridium reflector availability and 320k durability
    {
        const ComponentSpec *ir = componentByKey("iridium_reflector");
        CHECK(ir != nullptr, "iridium reflector exists");
        if (ir) {
            CHECK(componentAvailable(*ir, *classic112), "classic 1.12.2 has iridium reflector");
            CHECK(!componentAvailable(*ir, *versionByKey("classic_1_7_10")), "classic 1.7.10 has no iridium reflector");
            CHECK(effectiveReflectorLife(*ir, *classic112) == 320000, "classic iridium life 320000");
            CHECK(effectiveReflectorLife(*ir, *classic1192) == 320000, "classic 1.19.2 iridium life 320000");
            CHECK(effectiveReflectorLife(*ir, *exp112) == 0, "exp iridium is infinite");
        }
    }

    // Classic 1.19.2 steam vents are doubled; Era B isn't
    {
        const ComponentSpec *sv = componentByKey("steam_overclocked_heat_vent");
        CHECK(sv != nullptr, "steam overclocked vent exists");
        if (sv) {
            CHECK(effectiveSelfVent(*sv, *classic1192) == 40, "classic1192 steam vent self doubled");
            CHECK(effectiveReactorVent(*sv, *classic1192) == 72, "classic1192 steam vent reactor doubled");
            CHECK(effectiveSelfVent(*sv, *classic112) == 20, "classic112 steam vent not doubled");
            CHECK(effectiveReactorVent(*sv, *classic112) == 36, "classic112 steam vent reactor not doubled");
        }
        CHECK(classic1192->steamReactorMultiplier == 2.0, "classic1192 steam multiplier 2");
        CHECK(classic112->steamReactorMultiplier == 1.0, "classic112 steam multiplier 1");
    }

    // Heating cell: Era B/C heats hull, Era A heats neighbours
    {
        Layout l; l.chambers=0; l.at(1,2).compId = componentIdByKey("heating_cell");
        SimStats s = simulateLayout(l, *classic1192, 1200, false);
        CHECK_NEAR(s.hullHeatEnd, 1000.0, 1e-6, "classic1192 heating cell hull");
        SimStats s2 = simulateLayout(l, *classic112, 1200, false);
        CHECK_NEAR(s2.hullHeatEnd, 1000.0, 1e-6, "classic112 heating cell hull");
        SimStats s3 = simulateLayout(l, *versionByKey("classic_1_7_10"), 1200, false);
        CHECK_NEAR(s3.hullHeatEnd, 0.0, 1e-6, "classic1710 heating cell does not heat hull");
        Layout l4; l4.chambers=0; l4.at(1,2).compId=componentIdByKey("heating_cell"); l4.at(2,2).compId=componentIdByKey("coolant_10k");
        SimStats s4 = simulateLayout(l4, *versionByKey("classic_1_7_10"), 100, true);
        CHECK_NEAR(s4.hullHeatEnd, 0.0, 1e-6, "classic1710 heating cell heats neighbour only");
        bool found=false;
        for (size_t i=0;i<s4.cells.size();++i) if (s4.cells[i].x==2 && s4.cells[i].y==2) { found=true; CHECK(s4.cells[i].heat==100, "classic1710 neighbour gains heat"); }
        CHECK(found, "classic1710 neighbour report");
    }

    // Classic 1.19.2 balancer two-step algorithm
    {
        Layout l; l.chambers=0;
        l.at(1,2).compId = componentIdByKey("heat_balancer"); l.at(1,2).initialHeat = 1250;
        l.at(0,2).compId = componentIdByKey("coolant_10k"); l.at(0,2).initialHeat = 9000;
        l.at(2,2).compId = componentIdByKey("coolant_10k"); l.at(2,2).initialHeat = 0;
        SimStats s = simulateLayout(l, *classic1192, 1, true);
        int heatA=-1, heatB=-1, heatBal=-1;
        for (size_t i=0;i<s.cells.size();++i) {
            const CellReport &r=s.cells[i];
            if (r.x==0&&r.y==2) heatA=r.heat;
            if (r.x==2&&r.y==2) heatB=r.heat;
            if (r.x==1&&r.y==2) heatBal=r.heat;
        }
        CHECK(heatA==8982, "balancer extract side -18");
        CHECK(heatB==18, "balancer insert side +18");
        CHECK(heatBal==1238, "balancer own buffer -12");
        CHECK_NEAR(s.hullHeatEnd, 12.0, 1e-6, "balancer pushes 12 into low hull");
    }

    // Classic 1.19.2 heat pump default mask 5: pull (1,1)/(0,2), push (1,3)/(2,2)
    {
        Layout l; l.chambers=0;
        l.at(1,2).compId = componentIdByKey("heat_pump");
        l.at(1,1).compId = componentIdByKey("coolant_10k"); l.at(1,1).initialHeat = 5000;
        l.at(0,2).compId = componentIdByKey("coolant_10k"); l.at(0,2).initialHeat = 3000;
        l.at(1,3).compId = componentIdByKey("coolant_10k");
        l.at(2,2).compId = componentIdByKey("coolant_10k");
        SimStats s = simulateLayout(l, *classic1192, 1, true);
        int h11=-1,h02=-1,h13=-1,h22=-1;
        for (size_t i=0;i<s.cells.size();++i) {
            const CellReport &r=s.cells[i];
            if (r.x==1&&r.y==1) h11=r.heat;
            if (r.x==0&&r.y==2) h02=r.heat;
            if (r.x==1&&r.y==3) h13=r.heat;
            if (r.x==2&&r.y==2) h22=r.heat;
        }
        CHECK(h11==4928, "heat pump pulls 72 from first source");
        CHECK(h02==2928, "heat pump pulls 72 from second source");
        CHECK(h13==72, "heat pump pushes 72 to first sink");
        CHECK(h22==72, "heat pump pushes 72 to second sink");
    }

    // Basic exchanger stability: 2x2 tile rod, coolant, exchanger, component vent? Test simple: rod adjacent coolant cell + 2 heat vents? We'll just verify a plausible stable layout from generator later.

    // Token round trips
    {
        Layout l = makeDemo();
        l.chambers = 3; // 6x6 grid
        l.at(3,0).compId = componentIdByKey("advanced_heat_vent");
        l.at(4,1).compId = componentIdByKey("rsh_condensator");
        l.at(5,2).compId = componentIdByKey("reactor_plating");
        l.at(4,1).initialHeat = 1234;
        l.at(3,0).initialHeat = 50;
        l.at(2,4).compId = componentIdByKey("coolant_60k");
        l.at(2,4).initialHeat = 500;
        l.initialHullHeat = 321;
        l.fluidMode = true;
        l.pulsed = true; l.automated = false;
        l.onPulse = 12345; l.offPulse = 678; l.suspendTemp = 5000; l.resumeTemp = 4000;
        l.usingCoolantInjectors = true;
        TokenExportResult er = exportErpCode(l, *exp112);
        CHECK(er.ok, "erp export ok");
        TokenParseResult pr = parseToken(er.code, *exp112);
        CHECK(pr.ok, "erp parse ok");
        if (pr.ok) {
            CHECK(pr.layout.fluidMode == l.fluidMode, "erp fluid roundtrip");
            CHECK(pr.layout.pulsed == l.pulsed, "erp pulsed roundtrip");
            CHECK(pr.layout.onPulse == l.onPulse, "erp onPulse roundtrip");
            CHECK(pr.layout.offPulse == l.offPulse, "erp offPulse roundtrip");
            CHECK(pr.layout.initialHullHeat == l.initialHullHeat, "erp hull heat roundtrip");
            CHECK(pr.layout.at(4,1).compId == l.at(4,1).compId, "erp condensator cell");
            CHECK(pr.layout.at(4,1).initialHeat == 1234, "erp condensator initial heat");
            CHECK(pr.layout.at(3,0).initialHeat == 50, "erp vent initial heat");
            CHECK(pr.layout.at(5,2).compId == l.at(5,2).compId, "erp plating cell");
        }
        // Old hex
        TokenExportResult orr = exportOldCode(l, *exp112);
        CHECK(orr.ok, "old export ok");
        TokenParseResult por = parseToken(orr.code, *exp112);
        CHECK(por.ok, "old parse ok");
        if (por.ok) {
            CHECK(por.layout.fluidMode == l.fluidMode, "old fluid roundtrip");
            CHECK(por.layout.initialHullHeat == l.initialHullHeat, "old hull heat roundtrip");
            CHECK(por.layout.at(4,1).initialHeat == 1234, "old condensator initial heat");
            CHECK(por.layout.at(3,0).initialHeat == 50, "old vent initial heat");
        }
        // V3 (use legacy-compatible layout)
        Layout v; v.chambers = 2; v.at(1,2).compId = componentIdByKey("uranium_single");
        v.at(0,2).compId = componentIdByKey("heat_vent"); v.at(2,2).compId = componentIdByKey("reactor_heat_vent");
        v.at(1,1).compId = componentIdByKey("coolant_10k"); v.at(1,1).initialHeat = 5000;
        v.at(3,3).compId = componentIdByKey("advanced_heat_exchanger"); v.at(4,3).compId = componentIdByKey("iridium_reflector");
        v.at(4,4).compId = componentIdByKey("heating_cell");
        v.initialHullHeat = 2400;
        v.chambers = 2;
        TokenExportResult vr = exportV3Code(v, *exp112);
        CHECK(vr.ok, "v3 export ok");
        TokenParseResult pvr = parseToken(vr.code, *exp112);
        CHECK(pvr.ok, "v3 parse ok");
        if (pvr.ok) {
            CHECK(pvr.layout.chambers == 2, "v3 chambers roundtrip");
            CHECK(pvr.layout.initialHullHeat == 2400, "v3 initial heat roundtrip");
            CHECK(pvr.layout.at(1,2).compId == v.at(1,2).compId, "v3 rod cell");
            CHECK(pvr.layout.at(2,2).compId == v.at(2,2).compId, "v3 reactor heat vent cell");
            CHECK(pvr.layout.at(1,1).initialHeat == 0, "v3 format carries no per-cell initial heat");
            CHECK(pvr.layout.at(3,3).compId == v.at(3,3).compId, "v3 advanced exchanger cell");
            CHECK(pvr.layout.at(4,3).compId == v.at(4,3).compId, "v3 iridium reflector cell");
            CHECK(pvr.layout.at(4,4).compId == v.at(4,4).compId, "v3 heating cell");
        }
    }

    // Full planner URL with erp= query works
    {
        Layout l2 = makeDemo();
        TokenExportResult er2 = exportErpCode(l2, *exp112);
        std::string url = "https://example.org/reactorplanner.html?" + er2.code;
        TokenParseResult pu = parseToken(url, *exp112);
        CHECK(pu.ok, "full planner URL with erp= parses");
        if (pu.ok) CHECK(pu.layout.at(1,2).compId == l2.at(1,2).compId, "URL erp layout decoded");
    }

    // Experimental versions completely ignore Heating Cells in calculation
    {
        Layout l; l.chambers=0;
        l.at(0,0).compId = componentIdByKey("heating_cell"); l.at(0,0).stackSize = 10;
        SimStats s = simulateLayout(l, *exp112, 1200, true);
        CHECK_NEAR(s.hullHeatEnd, 0.0, 1e-6, "exp ignores heating cell heat");
        CHECK_NEAR(s.explosionPower, 10.0, 1e-6, "exp ignores heating cell explosion influence");
        CHECK(s.breedingCells == 0 && s.fuelItems == 0, "exp ignores heating cell stats");
    }

    // Parse errors
    {
        TokenParseResult r = parseToken("not a token !!!", *exp112);
        CHECK(!r.ok, "invalid token rejected");
        TokenParseResult r2 = parseToken("", *exp112);
        CHECK(!r2.ok, "empty token rejected");
    }

    // Generator palette includes all available component groups
    {
        GeneratorCriteria cc;
        cc.versionIndex = classic112->index;
        cc.fuelMode = "uranium";
        cc.allowCooling = true;
        cc.allowElectricVents = true;
        cc.allowHeatingCells = false;
        cc.allowBreedingCells = false;
        Generator gOn(cc, nullptr, nullptr);
        CHECK(gOn.paletteContains("electric_overclocked_heat_vent"), "palette includes electric overclocked vent");
        CHECK(gOn.paletteContains("electric_heat_vent"), "palette includes electric heat vent");
        CHECK(gOn.paletteContains("overclocked_heat_vent"), "palette includes normal overclocked vent");
        CHECK(gOn.paletteContains("heat_balancer") == false, "Era B palette has no Era C balancer");
        CHECK(gOn.paletteContains("heating_cell") == false, "heating cell off by default");
        CHECK(gOn.paletteContains("depleted_isotope_cell") == false, "breeding cell off by default");
        cc.allowElectricVents = false;
        Generator gOff(cc, nullptr, nullptr);
        CHECK(!gOff.paletteContains("electric_overclocked_heat_vent"), "electric vents can be disabled");
        cc.allowElectricVents = true;
        cc.allowHeatingCells = true;
        cc.allowBreedingCells = true;
        Generator gAll(cc, nullptr, nullptr);
        CHECK(gAll.paletteContains("heating_cell"), "palette includes heating cell when enabled");
        CHECK(gAll.paletteContains("depleted_isotope_cell"), "palette includes fuel/breeding cell when enabled");
        GeneratorCriteria ec;
        ec.versionIndex = classic1192->index;
        ec.allowCooling = true;
        ec.allowElectricVents = true;
        Generator gC(ec, nullptr, nullptr);
        CHECK(gC.paletteContains("electric_overclocked_heat_vent"), "Classic 1.19.2 palette includes electric vents");
        CHECK(gC.paletteContains("heat_balancer"), "Classic 1.19.2 palette includes heat balancer");
        CHECK(gC.paletteContains("heat_pump"), "Classic 1.19.2 palette includes heat pump");
        CHECK(gC.paletteContains("component_heat_vent"), "Classic 1.19.2 palette includes heat spreader");
    }

    // Breeding/enrichment mechanics
    {
        // Legacy depleted isotope cell: 1 pulse/tick cold, countdown 10000.
        Layout l; l.chambers=0;
        l.at(1,2).compId = componentIdByKey("uranium_single");
        l.at(2,2).compId = componentIdByKey("depleted_isotope_cell");
        SimStats s = simulateLayout(l, *legacy147, 10, true);
        CHECK(s.breedingCells == 1, "legacy breeder cell counted");
        CHECK_NEAR(s.breedingPulsesPerTick, 1.0, 1e-6, "legacy breeding pulses/tick");
        CHECK_NEAR(s.breedingProgressPerTick, 1.0, 1e-6, "legacy breeding progress/tick");
        for (size_t i=0;i<s.cells.size();++i) if (s.cells[i].x==2&&s.cells[i].y==2)
            CHECK(s.cells[i].damage == 9990, "legacy depleted cell countdown");
    }
    {
        // Exp lithium cell: heat pass only, 1 + hull/3000 per pulse.
        Layout l; l.chambers=0;
        l.at(1,2).compId = componentIdByKey("uranium_single");
        l.at(2,2).compId = componentIdByKey("lithium_cell");
        SimStats s = simulateLayout(l, *versionByKey("exp_1_7_10"), 10, true);
        CHECK(s.breedingCells == 1, "exp lithium cell counted");
        CHECK_NEAR(s.breedingPulsesPerTick, 1.0, 1e-6, "exp lithium pulses/tick");
        for (size_t i=0;i<s.cells.size();++i) if (s.cells[i].x==2&&s.cells[i].y==2)
            CHECK(s.cells[i].damage == 10, "exp lithium counts upward");
    }
    {
        // Exp 1.12.2 depleted isotope cell (counts up, /3000).
        Layout l; l.chambers=0;
        l.at(1,2).compId = componentIdByKey("uranium_single");
        l.at(2,2).compId = componentIdByKey("depleted_isotope_cell");
        SimStats s = simulateLayout(l, *exp112, 10, true);
        CHECK(s.breedingCells == 1, "exp112 depleted cell counted");
        CHECK_NEAR(s.breedingProgressPerTick, 1.0, 1e-6, "exp112 depleted progress/tick");
        for (size_t i=0;i<s.cells.size();++i) if (s.cells[i].x==2&&s.cells[i].y==2)
            CHECK(s.cells[i].damage == 10, "exp112 depleted cell counts upward");
    }
    {
        // Classic Era A depleted enriched rod: both passes in electric reactor.
        Layout l; l.chambers=0;
        l.at(1,2).compId = componentIdByKey("uranium_single");
        l.at(2,2).compId = componentIdByKey("depleted_redstone");
        SimStats s = simulateLayout(l, *versionByKey("classic_1_7_10"), 10, true);
        CHECK(s.breedingCells == 1, "classic1710 depleted rod counted");
        CHECK_NEAR(s.breedingPulsesPerTick, 2.0, 1e-6, "classic1710 depleted rod pulses both passes");
        for (size_t i=0;i<s.cells.size();++i) if (s.cells[i].x==2&&s.cells[i].y==2)
            CHECK(s.cells[i].damage == 7980, "classic1710 depleted redstone countdown");
    }
    {
        // Classic 1.19.2 fuel cell: both passes, countdown from 2500 at /1000.
        Layout l; l.chambers=0;
        l.at(1,2).compId = componentIdByKey("uranium_single");
        l.at(2,2).compId = componentIdByKey("depleted_isotope_cell");
        SimStats s = simulateLayout(l, *classic1192, 10, true);
        CHECK(s.breedingCells == 1, "classic1192 fuel cell counted");
        CHECK_NEAR(s.breedingPulsesPerTick, 2.0, 1e-6, "classic1192 fuel cell pulses/tick");
        for (size_t i=0;i<s.cells.size();++i) if (s.cells[i].x==2&&s.cells[i].y==2)
            CHECK(s.cells[i].damage == 2480, "classic1192 fuel cell countdown");
    }
    {
        // Recycle breeding cell in a stable breeder: 1 cycle per 1250 ticks.
        Layout l; l.chambers=0;
        l.at(1,2).compId = componentIdByKey("uranium_single");
        l.at(2,2).compId = componentIdByKey("depleted_isotope_cell");
        l.at(0,2).compId = componentIdByKey("overclocked_heat_vent");
        l.at(1,1).compId = componentIdByKey("overclocked_heat_vent");
        l.at(1,3).compId = componentIdByKey("overclocked_heat_vent");
        SimStats s = simulateLayout(l, *classic1192, 1300, true, false, 0, true);
        CHECK(s.stable, "breeder recycle layout stable");
        CHECK_NEAR(s.breedingPulsesPerTick, 2.0, 1e-6, "breeder recycle pulses/tick");
        CHECK(s.breedingCyclesPerTick > 0.0, "breeder recycle completes cycles");
        bool found=false;
        for (size_t i=0;i<s.cells.size();++i) if (s.cells[i].x==2&&s.cells[i].y==2) { found=true; CHECK(s.cells[i].lifetimeTicks < 0 || s.cells[i].lifetimeTicks > 1e15, "recycled cell not counted as breaking"); }
        CHECK(found, "recycled cell still present");
    }
    {
        // Hot Classic 1.19.2 breeder tile: 70% hull heat with stacked heating
        // cell, breeding cells up/down, advanced vents (no hull draw) and
        // component heat vents in the corners.
        Layout l; l.chambers=0;
        l.at(1,1).compId = componentIdByKey("uranium_single");
        l.at(1,0).compId = componentIdByKey("depleted_isotope_cell");
        l.at(1,2).compId = componentIdByKey("depleted_isotope_cell");
        l.at(0,1).compId = componentIdByKey("advanced_heat_vent");
        l.at(2,1).compId = componentIdByKey("advanced_heat_vent");
        l.at(0,0).compId = componentIdByKey("heating_cell"); l.at(0,0).stackSize = 7;
        l.at(2,0).compId = componentIdByKey("component_heat_vent");
        l.at(0,2).compId = componentIdByKey("component_heat_vent");
        l.at(2,2).compId = componentIdByKey("component_heat_vent");
        SimStats s = simulateLayout(l, *classic1192, 1500, true, false, 0, true);
        CHECK_NEAR(s.hullHeatEnd, 7000.0, 1e-6, "hot breeder hull reaches 7000 (70%)");
        CHECK(s.stable, "hot breeder layout stable");
        CHECK_NEAR(s.breedingPulsesPerTick, 4.0, 1e-6, "hot breeder pulses/tick");
        CHECK_NEAR(s.breedingProgressPerTick, 32.0, 1e-6, "hot breeder enrichment 32 pts/RT at 70%");
        CHECK_NEAR(s.maxHullPct, 70.0, 0.01, "hot breeder max hull 70%");
    }

    {
        // Planner indirect heating (Legacy 1.5.2): stacked heating cells heat
        // heat exchangers which raise the hull to the 70% target.
        Layout l; l.chambers=0;
        auto put = [&](int x, int y, const char *k, int stack) {
            l.at(x,y).compId = componentIdByKey(k); l.at(x,y).stackSize = stack;
        };
        put(0,0,"coolant_60k",1); put(0,1,"advanced_heat_vent",1); put(1,1,"heating_cell",7); put(2,1,"depleted_isotope_cell",1);
        put(0,2,"component_heat_exchanger",1); put(1,2,"advanced_heat_exchanger",1); put(2,2,"uranium_single",1);
        put(0,3,"heat_exchanger",1); put(1,3,"heating_cell",7); put(2,3,"depleted_isotope_cell",1);
        put(0,4,"advanced_heat_vent",1); put(2,4,"depleted_isotope_cell",1);
        put(0,5,"heat_exchanger",1); put(1,5,"advanced_heat_vent",1); put(2,5,"uranium_single",1);
        SimStats s = simulateLayout(l, *versionByKey("legacy_1_5_2"), 1500, true, false, 0, true);
        CHECK(s.stable, "legacy indirect heating layout stable");
        CHECK_NEAR(s.maxHullPct, 70.0, 0.1, "legacy heating cells + exchangers heat hull to 70%");
        CHECK_NEAR(s.hullHeatEnd, 7000.0, 5.0, "legacy hull equilibrium near 7000");
        CHECK_NEAR(s.breedingProgressPerTick, 9.0, 1e-6, "legacy breeder enrichment at 70%");
    }

    {
        // Planner heating cell stack + platings capacity: stack 9 with two
        // heat-capacity platings (capacity 14000) reaches 9000 heat (64.3%).
        Layout l; l.chambers=0;
        l.at(0,0).compId = componentIdByKey("heating_cell"); l.at(0,0).stackSize = 9;
        l.at(1,0).compId = componentIdByKey("heat_capacity_plating");
        l.at(2,0).compId = componentIdByKey("heat_capacity_plating");
        SimStats s = simulateLayout(l, *classic1192, 1200, false);
        CHECK_NEAR(s.hullHeatEnd, 9000.0, 1e-6, "planner uses heating stack amount and plating capacity");
        CHECK_NEAR(s.maxHullPct, 64.2857, 0.01, "heating target percent includes platings");
    }

    {
        // Classic depleted enriched rods availability and icons keys
        const ComponentSpec *dr = componentByKey("depleted_redstone");
        CHECK(dr != nullptr, "classic depleted rod component exists");
        if (dr) {
            CHECK(componentAvailable(*dr, *versionByKey("classic_1_7_10")), "classic1710 has depleted rods");
            CHECK(!componentAvailable(*dr, *exp112), "legacy/exp do not show classic depleted rods");
            CHECK(effectiveDepletedLife(*dr, *versionByKey("classic_1_7_10")) == 8000, "depleted redstone life 8000");
        }
    }

    // Version-aware material recipes
    {
        const VersionProfile *legacy = versionByKey("legacy_1_5_2");
        const VersionProfile *classicC = versionByKey("classic_1_19_2");
        const ComponentSpec *uran = componentByKey("uranium_single");
        const ComponentSpec *plate = componentByKey("reactor_plating");
        const ComponentSpec *heat = componentByKey("heating_cell");
        CHECK(uran && plate && heat, "recipe components exist");
        if (uran) {
            std::map<std::string,double> rE = componentMaterialRecipe(*uran, *exp112);
            CHECK(rE["iron"] == 1.0 && rE["uranium"] == 1.0, "exp uranium rod recipe");
            std::map<std::string,double> rL = componentMaterialRecipe(*uran, *legacy);
            CHECK(rL["iron"] == 1.0 && rL["uranium"] == 1.0, "legacy uranium rod recipe");
        }
        if (plate) {
            std::map<std::string,double> rE = componentMaterialRecipe(*plate, *exp112);
            std::map<std::string,double> rL = componentMaterialRecipe(*plate, *legacy);
            CHECK(rE.count("lead") && rE["lead"] == 1.0, "exp plating uses lead");
            CHECK(rL.count("bronze") && rL["bronze"] == 1.5, "legacy plating uses bronze");
            CHECK(rL.count("lead") == 0, "legacy plating has no lead");
            (void)classicC;
        }
        if (heat) {
            std::map<std::string,double> r7 = componentMaterialRecipe(*heat, *legacy, 7);
            CHECK(r7["lava"] == 7.0, "heating stack multiples lava by 7");
            CHECK(r7["copper"] == 77.0, "heating stack multiples copper by 7");
        }
        CHECK(versionByKey("legacy_1_4_7") == versionByKey("legacy_1_5_2"), "legacy versions combined");
        CHECK(versionByKey("classic_1_10_2") == versionByKey("classic_1_12_2"), "Classic Era B versions combined");
    }

    // Search effort presets
    CHECK(Generator::totalEvaluationsForEffort(0) == 600, "Fast 600 attempts");
    CHECK(Generator::totalEvaluationsForEffort(1) == 1500, "Medium 1500 attempts");
    CHECK(Generator::totalEvaluationsForEffort(2) == 3500, "Thorough 3500 attempts");
    CHECK(Generator::totalEvaluationsForEffort(3) == 35000, "Extreme = 10x Thorough attempts");
    CHECK(Generator::totalEvaluationsForEffort(4) == 350000, "Nuclear = 100x Thorough attempts");
    CHECK(Generator::restartsForEffort(3) > Generator::restartsForEffort(2), "Extreme adds restarts");
    CHECK(Generator::restartsForEffort(4) > Generator::restartsForEffort(3), "Nuclear adds restarts");

    // Generator smoke tests
    struct GCase { const char *ver; int chambers; const char *fuel; const char *obj; double target; double minEu; int maxFuel; bool refl; bool cond; bool plat; };
    GCase cases[] = {
        {"exp_1_12_2", 0, "uranium", "max_eu", 0, 0, 0, false, true, false},
        {"exp_1_12_2", 2, "uranium", "max_eu", 0, 0, 0, false, true, false},
        {"exp_1_12_2", 0, "mox", "max_eu", 0, 0, 0, false, true, false},
        {"legacy_1_5_2", 0, "uranium", "max_eu", 0, 0, 0, false, true, false},
        {"classic_1_12_2", 0, "uranium", "max_eu", 0, 0, 0, false, true, false},
        {"exp_1_12_2", 0, "uranium", "target_eu", 40, 0, 0, false, true, false},
        {"exp_1_12_2", 0, "uranium", "min_fuel", 0, 20, 0, false, true, false},
        {"legacy_1_5_2", 0, "uranium", "enrichment", 0, 0, 0, false, true, false},
        {"exp_1_7_10", 0, "uranium", "enrichment", 0, 0, 0, false, true, false},
        {"exp_1_12_2", 0, "uranium", "enrichment", 0, 0, 0, false, true, false},
        {"classic_1_7_10", 0, "uranium", "enrichment", 0, 0, 0, false, true, false},
        {"classic_1_10_2", 0, "uranium", "enrichment", 0, 0, 0, false, true, false},
        {"classic_1_12_2", 0, "uranium", "enrichment", 0, 0, 0, false, true, false},
        {"classic_1_19_2", 0, "uranium", "enrichment", 0, 0, 0, false, true, false},
        {"classic_1_6_4", 0, "uranium", "enrichment", 0, 0, 0, false, true, false},
        {"legacy_1_4_7", 0, "uranium", "enrichment", 0, 0, 0, false, true, false}
    };
    for (size_t i = 0; i < sizeof(cases)/sizeof(cases[0]); ++i) {
        const VersionProfile *v = versionByKey(cases[i].ver);
        GeneratorCriteria c;
        c.versionIndex = v->index;
        c.chambers = cases[i].chambers;
        c.fuelMode = cases[i].fuel;
        c.objective = cases[i].obj;
        c.targetEu = cases[i].target;
        c.minEu = cases[i].minEu;
        c.maxFuelItems = cases[i].maxFuel;
        c.allowReflectors = cases[i].refl;
        c.allowCondensators = cases[i].cond;
        c.allowPlatings = cases[i].plat;
        c.requireStable = true;
        c.effort = 0;
        c.seed = 12345 + (unsigned)i;
        Generator gen(c, nullptr, nullptr);
        GeneratorResult gr = gen.run();
        printf("GEN case %zu (%s %s): ok=%d feasible=%d eu=%.1f hull=%.0f%% msg=%s eval=%d\n",
               i, cases[i].ver, cases[i].obj, gr.ok, gr.feasible, gr.stats.euPerTick, gr.stats.maxHullPct,
               gr.message.c_str(), gr.evaluated);
        CHECK(gr.ok && gr.feasible, "generator feasible");
        if (gr.ok) {
            CHECK(gr.layout.fuelItemCount() > 0, "generator has fuel");
            CHECK(gr.stats.stable, "generator stable stats");
            CHECK(gr.stats.maxHullPct <= c.maxHullPct + 0.01, "generator hull limit");
            if (c.requireStable) CHECK(gr.stats.componentBroken == false, "generator no broken");
            if (c.objective == "enrichment") {
                CHECK(gr.stats.breedingProgressPerTick > 0.0, "enrichment generator breeds cells");
                CHECK(gr.layout.recycleBreeding, "enrichment layout recycles breeding cells");
                static const int off[4][2] = {{-1,0},{1,0},{0,-1},{0,1}};
                bool allRodsTouch = true;
                bool hasPlating = false;
                bool hasHeatingStack = false;
                bool hasHeatingPresent = false;
                for (int gy=0; gy<6; ++gy) for (int gx=0; gx<3+c.chambers; ++gx) {
                    const LayoutCell &lc = gr.layout.at(gx, gy);
                    const ComponentSpec *sp = componentById(lc.compId);
                    if (!sp) continue;
                    if (sp->cat == CompCategory::Plating) hasPlating = true;
                    if (sp->cat == CompCategory::HeatingCell) { hasHeatingPresent = true; if (lc.stackSize > 1) hasHeatingStack = true; }
                    if (sp->cat == CompCategory::Fuel) {
                        bool touch = false;
                        for (int i=0;i<4;++i) {
                            int nx=gx+off[i][0], ny=gy+off[i][1];
                            if (nx<0||nx>=3+c.chambers||ny<0||ny>=6) continue;
                            const ComponentSpec *ns = componentById(gr.layout.at(nx,ny).compId);
                            if (ns && (ns->cat==CompCategory::DepletedIsotope || ns->cat==CompCategory::Lithium)) touch=true;
                        }
                        if (!touch) allRodsTouch = false;
                    }
                }
                CHECK(allRodsTouch, "enrichment generator every rod touches breeding cell");
                CHECK(gr.stats.productiveBreedingCells > gr.stats.fuelItems, "enrichment has more breeding cells than fuel rods");
                if (v->hasHeatingCell) CHECK(hasHeatingPresent, "enrichment includes mandatory heating cell");
                if (v->hasHeatingCell) {
                    double endPct = gr.stats.hullCapacity > 0.0 ? gr.stats.hullHeatEnd * 100.0 / gr.stats.hullCapacity : 0.0;
                    CHECK(endPct >= 59.0 && endPct <= 70.5, "hot enrichment generator targets 60-70% hull");
                    CHECK(gr.stats.maxHullPct <= 70.01, "hot enrichment within 70% safe limit");
                    CHECK(hasHeatingStack, "hot enrichment uses stacked heating cells");
                    if (v->family == Family::Classic1192 || (v->family == Family::Classic && v->enrichedVersion >= 2) ||
                        (v->family == Family::Experimental && v->hasHeatingCell)) {
                        CHECK(hasPlating, "direct hot enrichment includes reactor plating");
                    }
                    int heatingCount = 0;
                    for (int gy=0; gy<6; ++gy) for (int gx=0; gx<3+c.chambers; ++gx) {
                        const ComponentSpec *sp = componentById(gr.layout.at(gx, gy).compId);
                        if (sp && sp->cat == CompCategory::HeatingCell) ++heatingCount;
                    }
                    if (v->family == Family::Legacy || (v->family == Family::Classic && v->enrichedVersion < 2)) {
                        CHECK(heatingCount >= 2, "indirect-heating breeder uses multiple heating stacks");
                    }
                    int gcap = 10000, hcStack = -1;
                    for (int gy=0; gy<6; ++gy) for (int gx=0; gx<3+c.chambers; ++gx) {
                        const LayoutCell &lc = gr.layout.at(gx, gy);
                        const ComponentSpec *sp = componentById(lc.compId);
                        if (!sp) continue;
                        if (sp->cat == CompCategory::Plating) gcap += sp->maxHeatAdd;
                        if (sp->cat == CompCategory::HeatingCell) hcStack = lc.stackSize;
                    }
                    int expStack = (int)std::floor(std::min(c.maxHullPct, 70.0) / 100.0 * (double)gcap / 1000.0);
                    if (expStack < 1) expStack = 1;
                    if (expStack > 64) expStack = 64;
                    CHECK(hcStack == expStack, "heating stack equals final capacity target after platings");
                }
            }
        }
    }

    printf("\n%d failure(s)\n", failures);
    return failures ? 1 : 0;
}
