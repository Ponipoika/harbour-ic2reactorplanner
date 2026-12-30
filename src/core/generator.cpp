#include "generator.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdlib>

namespace ic2 {

static uint32_t nextRand(uint32_t &s)
{
    if (s == 0) s = 0x9e3779b9u;
    s ^= s << 13;
    s ^= s >> 17;
    s ^= s << 5;
    return s;
}

static double rand01(uint32_t &s)
{
    return (double)(nextRand(s) & 0x00ffffffu) / 16777216.0;
}

int Generator::totalEvaluationsForEffort(int effort)
{
    switch (effort) {
    case 0: return 600;      // Fast
    case 1: return 1500;     // Medium
    case 2: return 3500;     // Thorough
    case 3: return 35000;    // Extreme = 10x Thorough
    case 4: return 350000;   // Nuclear = 100x Thorough
    default: return 1500;
    }
}

int Generator::restartsForEffort(int effort)
{
    switch (effort) {
    case 0: return 2;
    case 1: return 3;
    case 2: return 6;
    case 3: return 12;
    case 4: return 24;
    default: return 3;
    }
}

int Generator::searchHorizonForEffort(int effort)
{
    switch (effort) {
    case 0: return 250;
    case 1: return 350;
    case 2: return 500;
    case 3: return 500;
    case 4: return 500;
    default: return 350;
    }
}

Generator::Generator(const GeneratorCriteria& inCriteria, ProgressFn progress, CancelFn cancel)
    : criteria(inCriteria), progress(progress), cancel(cancel), evaluated(0), feasibleFound(0),
      ver(nullptr)
{
    if (criteria.versionIndex < 0) {
        int def = versionIndexByKey("exp_1_12_2");
        criteria.versionIndex = def >= 0 ? def : 0;
    }
    const auto &vs = versions();
    if (criteria.versionIndex >= (int)vs.size()) criteria.versionIndex = (int)vs.size() - 1;
    criteria.chambers = std::max(0, std::min(6, criteria.chambers));
    criteria.effort = std::max(0, std::min(4, criteria.effort));
    criteria.maxFuelItems = std::max(0, criteria.maxFuelItems);
    if (!std::isfinite(criteria.maxHullPct)) criteria.maxHullPct = 80.0;
    criteria.maxHullPct = std::max(0.0, std::min(100.0, criteria.maxHullPct));
    if (!std::isfinite(criteria.targetEu)) criteria.targetEu = 0.0;
    if (!std::isfinite(criteria.minEu) || criteria.minEu < 0.0) criteria.minEu = 0.0;
    if (criteria.fuelMode.empty()) criteria.fuelMode = "uranium";
    if (criteria.objective.empty()) criteria.objective = "max_eu";
    ver = versionByIndex(criteria.versionIndex);
    if (!ver) ver = versionByIndex(0);
    buildPalette();
}

double Generator::energyMetric(const SimStats &st)
{
    if (st.euPerTick > 0.0001) return st.euPerTick;
    if (st.hotCoolantPerTick > 0.0001) return st.hotCoolantPerTick;
    if (st.steamPerTick > 0.0001) return st.steamPerTick;
    return 0.0;
}

static int layoutMaxHullCapacity(const Layout& layout)
{
    int cap = 10000;
    for (int y = 0; y < 6; ++y) {
        for (int x = 0; x < 9; ++x) {
            const ComponentSpec *spec = componentById(layout.at(x, y).compId);
            if (spec && spec->cat == CompCategory::Plating) cap += spec->maxHeatAdd;
        }
    }
    return cap;
}

static int layoutHasHeatingCell(const Layout& layout)
{
    for (int y = 0; y < 6; ++y) {
        for (int x = 0; x < 9; ++x) {
            const ComponentSpec *spec = componentById(layout.at(x, y).compId);
            if (spec && spec->cat == CompCategory::HeatingCell) return 1;
        }
    }
    return 0;
}

static int layoutMaxHeatingThreshold(const Layout& layout)
{
    int result = 0;
    for (int y = 0; y < 6; ++y) {
        for (int x = 0; x < 9; ++x) {
            const LayoutCell &lc = layout.at(x, y);
            const ComponentSpec *spec = componentById(lc.compId);
            if (spec && spec->cat == CompCategory::HeatingCell) {
                int stack = lc.stackSize > 0 ? lc.stackSize : 1;
                result = std::max(result, 1000 * stack);
            }
        }
    }
    return result;
}

static int missingBreedingAdjacency(const Layout& layout)
{
    static const int off[4][2] = {{-1,0},{1,0},{0,-1},{0,1}};
    int missing = 0;
    for (int y = 0; y < 6; ++y) {
        for (int x = 0; x < 9; ++x) {
            const ComponentSpec *spec = componentById(layout.at(x, y).compId);
            if (!spec || spec->cat != CompCategory::Fuel) continue;
            bool touches = false;
            for (int i = 0; i < 4; ++i) {
                int nx = x + off[i][0];
                int ny = y + off[i][1];
                if (nx < 0 || nx >= 9 || ny < 0 || ny >= 6) continue;
                const ComponentSpec *ns = componentById(layout.at(nx, ny).compId);
                if (ns && (ns->cat == CompCategory::DepletedIsotope || ns->cat == CompCategory::Lithium)) {
                    touches = true;
                    break;
                }
            }
            if (!touches) ++missing;
        }
    }
    return missing;
}

static int unproductiveBreedingCells(const Layout& layout)
{
    static const int off[4][2] = {{-1,0},{1,0},{0,-1},{0,1}};
    int unproductive = 0;
    for (int y = 0; y < 6; ++y) {
        for (int x = 0; x < 9; ++x) {
            const ComponentSpec *spec = componentById(layout.at(x, y).compId);
            if (!spec || (spec->cat != CompCategory::DepletedIsotope && spec->cat != CompCategory::Lithium))
                continue;
            bool touches = false;
            for (int i = 0; i < 4; ++i) {
                int nx = x + off[i][0];
                int ny = y + off[i][1];
                if (nx < 0 || nx >= 9 || ny < 0 || ny >= 6) continue;
                const ComponentSpec *ns = componentById(layout.at(nx, ny).compId);
                if (ns && ns->cat == CompCategory::Fuel) { touches = true; break; }
            }
            if (!touches) ++unproductive;
        }
    }
    return unproductive;
}

static bool heatingCellUsable(const VersionProfile& ver, bool fluidMode)
{
    if (fluidMode && ver.classicSteam) return false; // rejected in Classic steam reactors
    return ver.hasHeatingCell;
}

static bool directHullHeating(const VersionProfile& ver)
{
    if (ver.family == Family::Classic1192) return true;
    if (ver.family == Family::Classic && ver.enrichedVersion >= 2) return true; // Era B+ heats hull
    return false;
}

static bool enrichmentHotCapable(const VersionProfile& ver, bool fluidMode)
{
    if (!heatingCellUsable(ver, fluidMode)) return false;
    // Legacy / Classic Era A heat adjacent components and need a heat
    // exchanger to move that heat into the hull. Both paths can target heat.
    return true;
}

bool Generator::paletteContains(const std::string& componentKey) const
{
    const ComponentSpec *spec = componentByKey(componentKey);
    if (!spec) return false;
    if (std::find(fuelIds.begin(), fuelIds.end(), spec->id) != fuelIds.end()) return true;
    if (std::find(coolerIds.begin(), coolerIds.end(), spec->id) != coolerIds.end()) return true;
    return false;
}

void Generator::buildPalette()
{
    fuelIds.clear();
    coolerIds.clear();
    allIds.clear();
    const auto &comps = components();
    const bool steam = criteria.fluidMode && ver->classicSteam;

    const std::string &fm = criteria.fuelMode;
    for (size_t i = 1; i < comps.size(); ++i) {
        const ComponentSpec &s = comps[i];
        if (!componentAvailable(s, *ver)) continue;
        if (s.cat == CompCategory::Fuel) {
            bool ok = false;
            if (fm == "uranium") ok = s.standardUranium;
            else if (fm == "mox") ok = s.moxFuel && s.enrichedKind == 0;
            else if (fm == "any") ok = true;
            else if (fm == "redstone") ok = s.enrichedKind == 1;
            else if (fm == "blaze") ok = s.enrichedKind == 2;
            else if (fm == "ender") ok = s.enrichedKind == 3;
            else if (fm == "netherstar") ok = s.enrichedKind == 4;
            else if (fm == "charcoal") ok = s.enrichedKind == 5;
            if (ok) fuelIds.push_back(s.id);
            continue;
        }

        bool cooler = false;
        if (s.cat == CompCategory::Vent) {
            if (s.electricVent) cooler = criteria.allowCooling && criteria.allowElectricVents && !steam;
            else if (s.steamVent) cooler = criteria.allowCooling && steam;
            else cooler = criteria.allowCooling;
        } else if (s.cat == CompCategory::ComponentVent) {
            cooler = criteria.allowCooling;
        } else if (s.cat == CompCategory::Exchanger || s.cat == CompCategory::HeatPump) {
            cooler = criteria.allowCooling;
        } else if (s.cat == CompCategory::Coolant) {
            cooler = criteria.allowCooling;
        } else if (s.cat == CompCategory::Condensator) {
            cooler = criteria.allowCondensators;
        } else if (s.cat == CompCategory::Reflector) {
            cooler = criteria.allowReflectors;
        } else if (s.cat == CompCategory::Plating) {
            cooler = criteria.allowPlatings || criteria.objective == "enrichment";
        } else if (s.cat == CompCategory::HeatingCell) {
            cooler = (criteria.allowHeatingCells || criteria.objective == "enrichment") && !steam;
        } else if (s.cat == CompCategory::DepletedIsotope || s.cat == CompCategory::Lithium) {
            cooler = criteria.allowBreedingCells || criteria.objective == "enrichment";
        }
        if (cooler) coolerIds.push_back(s.id);
    }
    allIds = fuelIds;
    allIds.insert(allIds.end(), coolerIds.begin(), coolerIds.end());
}


void Generator::repairEnrichmentLayout(Layout &l) const
{
    if (criteria.objective != "enrichment") return;
    int w = 3 + criteria.chambers;
    static const int off[4][2] = {{-1,0},{1,0},{0,-1},{0,1}};

    int breedingId = 0;
    for (size_t i = 0; i < coolerIds.size(); ++i) {
        const ComponentSpec *cs = componentById(coolerIds[i]);
        if (!cs) continue;
        if (cs->cat == CompCategory::DepletedIsotope || cs->cat == CompCategory::Lithium) {
            breedingId = coolerIds[i];
            if (cs->key == "depleted_isotope_cell" || cs->key == "lithium_cell") break;
        }
    }
    if (!breedingId) return;

    const int heatingId = componentIdByKey("heating_cell");
    bool heatingAvailable = false;
    if (heatingId) {
        for (size_t i = 0; i < coolerIds.size(); ++i)
            if (coolerIds[i] == heatingId) { heatingAvailable = true; break; }
    }

    // Exactly one heating-cell stack is the MVP for enrichment.
    std::vector<int> heatCells;
    for (int y = 0; y < 6; ++y)
        for (int x = 0; x < w; ++x) {
            const ComponentSpec *sp = componentById(l.at(x, y).compId);
            if (sp && sp->cat == CompCategory::HeatingCell) heatCells.push_back(y * 9 + x);
        }
    if (heatingCellUsable(*ver, criteria.fluidMode) && heatingAvailable && heatCells.empty()) {
        int target = -1;
        for (int pass = 0; pass < 3 && target < 0; ++pass) {
            for (int y = 0; y < 6 && target < 0; ++y) {
                for (int x = 0; x < w && target < 0; ++x) {
                    const ComponentSpec *sp = componentById(l.at(x, y).compId);
                    if (pass == 0 && sp) continue;
                    if (pass == 1 && (!sp || sp->cat != CompCategory::Plating)) continue;
                    if (pass == 2 && sp && (sp->cat == CompCategory::Fuel ||
                        sp->cat == CompCategory::DepletedIsotope || sp->cat == CompCategory::Lithium ||
                        sp->cat == CompCategory::HeatingCell)) continue;
                    target = y * 9 + x;
                }
            }
        }
        if (target >= 0) {
            l.cells[target].compId = heatingId;
            l.cells[target].stackSize = 1;
            heatCells.push_back(target);
        }
    }
    if (directHullHeating(*ver)) {
        // One stack is the MVP when the heating cell feeds the hull directly.
        for (size_t i = 1; i < heatCells.size(); ++i) {
            l.cells[heatCells[i]].compId = 0;
            l.cells[heatCells[i]].stackSize = 1;
            l.cells[heatCells[i]].initialHeat = 0;
        }
    }

    // Every fuel rod must touch a breeding cell. Prefer turning a missing/
    // empty/plating neighbour into the breeding cell so the repair is minimal.
    for (int y = 0; y < 6; ++y) {
        for (int x = 0; x < w; ++x) {
            const ComponentSpec *sp = componentById(l.at(x, y).compId);
            if (!sp || sp->cat != CompCategory::Fuel) continue;
            bool touches = false;
            for (int i = 0; i < 4 && !touches; ++i) {
                int nx = x + off[i][0], ny = y + off[i][1];
                if (nx < 0 || nx >= w || ny < 0 || ny >= 6) continue;
                const ComponentSpec *ns = componentById(l.at(nx, ny).compId);
                if (ns && (ns->cat == CompCategory::DepletedIsotope || ns->cat == CompCategory::Lithium))
                    touches = true;
            }
            if (touches) continue;
            int bestX = -1, bestY = -1, bestScore = 1000;
            for (int i = 0; i < 4; ++i) {
                int nx = x + off[i][0], ny = y + off[i][1];
                if (nx < 0 || nx >= w || ny < 0 || ny >= 6) continue;
                const ComponentSpec *ns = componentById(l.at(nx, ny).compId);
                if (ns && ns->cat == CompCategory::Fuel) continue;
                if (ns && ns->cat == CompCategory::HeatingCell) continue;
                int score = 10;
                if (!ns) score = 1;
                else if (ns->cat == CompCategory::Plating) score = 2;
                else if (ns->cat == CompCategory::Coolant || ns->cat == CompCategory::Vent ||
                         ns->cat == CompCategory::Exchanger || ns->cat == CompCategory::ComponentVent) score = 5;
                if (score < bestScore) { bestScore = score; bestX = nx; bestY = ny; }
            }
            if (bestX >= 0) {
                LayoutCell &lc = l.at(bestX, bestY);
                lc.compId = breedingId;
                lc.stackSize = 1;
                lc.initialHeat = 0;
            }
        }
    }

    // Remove breeding cells that touch no fuel rod.
    for (int y = 0; y < 6; ++y) {
        for (int x = 0; x < w; ++x) {
            const ComponentSpec *sp = componentById(l.at(x, y).compId);
            if (!sp || (sp->cat != CompCategory::DepletedIsotope && sp->cat != CompCategory::Lithium))
                continue;
            bool touches = false;
            for (int i = 0; i < 4; ++i) {
                int nx = x + off[i][0], ny = y + off[i][1];
                if (nx < 0 || nx >= w || ny < 0 || ny >= 6) continue;
                const ComponentSpec *ns = componentById(l.at(nx, ny).compId);
                if (ns && ns->cat == CompCategory::Fuel) { touches = true; break; }
            }
            if (!touches) {
                l.at(x, y) = LayoutCell();
            }
        }
    }

    // Require more productive breeding cells than fuel rods (structurally).
    auto countCells = [&](bool fuel) {
        int n = 0;
        for (int y = 0; y < 6; ++y)
            for (int x = 0; x < w; ++x) {
                const ComponentSpec *sp = componentById(l.at(x, y).compId);
                if (!sp) continue;
                if (fuel && sp->cat == CompCategory::Fuel) ++n;
                if (!fuel && (sp->cat == CompCategory::DepletedIsotope || sp->cat == CompCategory::Lithium)) ++n;
            }
        return n;
    };
    int fuelElements = 0;
    for (int y = 0; y < 6; ++y)
        for (int x = 0; x < w; ++x) {
            const ComponentSpec *sp = componentById(l.at(x, y).compId);
            if (sp && sp->cat == CompCategory::Fuel)
                fuelElements += std::max(1, sp->rods);
        }
    int breedCount = countCells(false);
    while (breedCount <= fuelElements) {
        bool added = false;
        for (int y = 0; y < 6 && !added; ++y) {
            for (int x = 0; x < w && !added; ++x) {
                const ComponentSpec *sp = componentById(l.at(x, y).compId);
                if (!sp || sp->cat != CompCategory::Fuel) continue;
                for (int i = 0; i < 4; ++i) {
                    int nx = x + off[i][0], ny = y + off[i][1];
                    if (nx < 0 || nx >= w || ny < 0 || ny >= 6) continue;
                    const ComponentSpec *ns = componentById(l.at(nx, ny).compId);
                    if (!ns) {
                        l.at(nx, ny).compId = breedingId;
                        l.at(nx, ny).stackSize = 1;
                        ++breedCount;
                        added = true;
                        break;
                    }
                    if (ns->cat == CompCategory::Plating) {
                        l.at(nx, ny).compId = breedingId;
                        l.at(nx, ny).stackSize = 1;
                        ++breedCount;
                        added = true;
                        break;
                    }
                }
            }
        }
        if (!added) break;
    }

    // LAST STAGE: all platings/cells are now final, so compute the heating
    // stack from the final hull capacity. This must run after every plating
    // change, otherwise the lava-cell amount is stale.
    int heatingStack = 1;
    bool hasHeatingNow = false;
    for (int y = 0; y < 6; ++y)
        for (int x = 0; x < w; ++x) {
            const ComponentSpec *sp = componentById(l.at(x, y).compId);
            if (sp && sp->cat == CompCategory::HeatingCell) hasHeatingNow = true;
        }
    if (hasHeatingNow) {
        if (enrichmentHotCapable(*ver, criteria.fluidMode)) {
            int cap = layoutMaxHullCapacity(l);
            double limitHull = std::min(criteria.maxHullPct, 70.0) / 100.0 * (double)cap;
            heatingStack = (int)std::floor(limitHull / 1000.0);
            if (heatingStack < 1) heatingStack = 1;
            if (heatingStack > 64) heatingStack = 64;
        } else {
            heatingStack = 1;
        }
        for (int y = 0; y < 6; ++y)
            for (int x = 0; x < w; ++x) {
                const ComponentSpec *sp = componentById(l.at(x, y).compId);
                if (sp && sp->cat == CompCategory::HeatingCell)
                    l.at(x, y).stackSize = heatingStack;
            }
    }
}

Layout Generator::makeSeed(int kind, unsigned int seedVal) const
{
    Layout l;
    l.chambers = criteria.chambers;
    l.fluidMode = criteria.fluidMode;
    l.initialHullHeat = 0;
    int w = 3 + criteria.chambers;
    uint32_t rng = seedVal ? (uint32_t)seedVal : 0x1234567u;
    if (rng == 0) rng = 0x1234567u;

    auto pick = [&](const std::vector<int> &v) -> int {
        if (v.empty()) return 0;
        return v[nextRand(rng) % v.size()];
    };

    int k = kind % 8;

    // Breeder/enrichment tile seed: a small fuel rod in the centre, breeding
    // cells above/below, self-venting vents left/right and component heat
    // vents in the corners.
    if (k == 1 && !fuelIds.empty() && !coolerIds.empty()) {
        int breedingId = 0;
        for (size_t i = 0; i < coolerIds.size(); ++i) {
            const ComponentSpec *cs = componentById(coolerIds[i]);
            if (!cs) continue;
            if (cs->cat == CompCategory::DepletedIsotope || cs->cat == CompCategory::Lithium) {
                breedingId = coolerIds[i];
                if (cs->key == "depleted_isotope_cell" || cs->key == "lithium_cell") break;
            }
        }
        if (breedingId) {
            const bool steam = criteria.fluidMode && ver->classicSteam;
            const bool enrichment = (criteria.objective == "enrichment");
            const bool hotEnrich = enrichment && enrichmentHotCapable(*ver, criteria.fluidMode);

            // Legacy / Classic 1.7.10 heating cells heat adjacent storages,
            // so use the compact 3x6 breeder tile with heat exchangers that
            // carry the heat into the hull (two heating stacks per 3 columns).
            if (enrichment && hotEnrich && !directHullHeating(*ver) && !steam) {
                auto hasCooler = [&](const char *key) -> int {
                    int id = componentIdByKey(key);
                    if (!id) return 0;
                    for (size_t i = 0; i < coolerIds.size(); ++i)
                        if (coolerIds[i] == id) return id;
                    return 0;
                };
                int fuelId = fuelIds[0];
                int bestRods = 1000000;
                for (size_t i = 0; i < fuelIds.size(); ++i) {
                    const ComponentSpec *fs = componentById(fuelIds[i]);
                    if (fs && fs->rods > 0 && fs->rods < bestRods) { bestRods = fs->rods; fuelId = fuelIds[i]; }
                }
                int heatId = hasCooler("heating_cell");
                int cool60 = hasCooler("coolant_60k");
                int avId = hasCooler("advanced_heat_vent");
                int cexId = hasCooler("component_heat_exchanger");
                int aexId = hasCooler("advanced_heat_exchanger");
                int exId = hasCooler("heat_exchanger");
                if (heatId && cool60 && avId && cexId && aexId && exId) {
                    auto put = [&](int x, int y, int id, int stack) {
                        if (x < 0 || x >= w || y < 0 || y >= 6) return;
                        l.at(x, y).compId = id;
                        l.at(x, y).stackSize = stack;
                        l.at(x, y).initialHeat = 0;
                    };
                    for (int tx = 0; tx < w; tx += 3) {
                        put(tx + 0, 0, cool60, 1);
                        put(tx + 0, 1, avId, 1); put(tx + 1, 1, heatId, 1); put(tx + 2, 1, breedingId, 1);
                        put(tx + 0, 2, cexId, 1); put(tx + 1, 2, aexId, 1); put(tx + 2, 2, fuelId, 1);
                        put(tx + 0, 3, exId, 1); put(tx + 1, 3, heatId, 1); put(tx + 2, 3, breedingId, 1);
                        put(tx + 0, 4, avId, 1); put(tx + 2, 4, breedingId, 1);
                        put(tx + 0, 5, exId, 1); put(tx + 1, 5, avId, 1); put(tx + 2, 5, fuelId, 1);
                    }
                    if (criteria.maxFuelItems > 0 && l.fuelItemCount() > criteria.maxFuelItems) {
                        std::vector<int> fuelCells;
                        for (int y = 0; y < 6; ++y)
                            for (int x = 0; x < w; ++x) {
                                const ComponentSpec *cs = componentById(l.at(x, y).compId);
                                if (cs && cs->cat == CompCategory::Fuel) fuelCells.push_back(y * 9 + x);
                            }
                        while ((int)fuelCells.size() > criteria.maxFuelItems && !fuelCells.empty()) {
                            size_t idx = nextRand(rng) % fuelCells.size();
                            l.cells[fuelCells[idx]].compId = 0;
                            fuelCells.erase(fuelCells.begin() + (std::ptrdiff_t)idx);
                        }
                    }
                    return l;
                }
            }

            int fuelId = fuelIds[0];
            int bestRods = 1000000;
            for (size_t i = 0; i < fuelIds.size(); ++i) {
                const ComponentSpec *fs = componentById(fuelIds[i]);
                if (fs && fs->rods > 0 && fs->rods < bestRods) { bestRods = fs->rods; fuelId = fuelIds[i]; }
            }

            int ventId = 0;
            int bestVent = -1;
            for (size_t i = 0; i < coolerIds.size(); ++i) {
                const ComponentSpec *cs = componentById(coolerIds[i]);
                if (!cs || cs->cat != CompCategory::Vent) continue;
                if (steam) {
                    if (!cs->steamVent) continue;
                } else {
                    if (cs->steamVent || cs->electricVent) continue;
                }
                int score = effectiveSelfVent(*cs, *ver);
                if (effectiveReactorVent(*cs, *ver) > 0) score -= 100;
                if (score > bestVent) { bestVent = score; ventId = coolerIds[i]; }
            }

            int cornerId = 0;
            if (enrichment) {
                if (hotEnrich) {
                    int bestAdd = -1;
                    for (size_t i = 0; i < coolerIds.size(); ++i) {
                        const ComponentSpec *cs = componentById(coolerIds[i]);
                        if (cs && cs->cat == CompCategory::Plating && cs->maxHeatAdd > bestAdd) {
                            bestAdd = cs->maxHeatAdd;
                            cornerId = coolerIds[i];
                        }
                    }
                }
            } else {
                const int compVentId = componentIdByKey("component_heat_vent");
                for (size_t i = 0; i < coolerIds.size(); ++i) {
                    if (coolerIds[i] == compVentId) { cornerId = compVentId; break; }
                }
                if (!cornerId) {
                    for (size_t i = 0; i < coolerIds.size(); ++i) {
                        const ComponentSpec *cs = componentById(coolerIds[i]);
                        if (cs && cs->sideVent > 0) { cornerId = coolerIds[i]; break; }
                    }
                }
            }

            int heatCellId = 0;
            if (enrichment) {
                const int hc = componentIdByKey("heating_cell");
                for (size_t i = 0; i < coolerIds.size(); ++i) {
                    if (coolerIds[i] == hc) { heatCellId = hc; break; }
                }
            }

            const bool canBuild = ventId && (cornerId || (enrichment && heatCellId));
            if (canBuild) {
                static const int cornerOff[4][2] = {{-1,-1},{1,-1},{-1,1},{1,1}};
                int tileIndex = 0;
                for (int ty = 0; ty < 6; ty += 3) {
                    for (int tx = 0; tx < w; tx += 3) {
                        int cx = tx + 1;
                        int cy = ty + 1;
                        if (cx < w && cy < 6) l.at(cx, cy).compId = fuelId;
                        if (cx < w && cy - 1 >= 0 && cy - 1 < 6) l.at(cx, cy - 1).compId = breedingId;
                        if (cx < w && cy + 1 >= 0 && cy + 1 < 6) l.at(cx, cy + 1).compId = breedingId;
                        if (cx - 1 >= 0 && cx - 1 < w && cy < 6) l.at(cx - 1, cy).compId = ventId;
                        if (cx + 1 >= 0 && cx + 1 < w && cy < 6) l.at(cx + 1, cy).compId = ventId;
                        for (int i = 0; i < 4; ++i) {
                            int nx = cx + cornerOff[i][0];
                            int ny = cy + cornerOff[i][1];
                            if (nx < 0 || nx >= w || ny < 0 || ny >= 6) continue;
                            if (enrichment) {
                                if (tileIndex == 0 && i == 0 && heatCellId) {
                                    l.at(nx, ny).compId = heatCellId;
                                    l.at(nx, ny).stackSize = 1;
                                } else if (hotEnrich && cornerId) {
                                    l.at(nx, ny).compId = cornerId;
                                    l.at(nx, ny).stackSize = 1;
                                }
                            } else if (cornerId) {
                                l.at(nx, ny).compId = cornerId;
                            }
                        }
                        ++tileIndex;
                    }
                }
                if (enrichment && heatCellId) {
                    int targetStack = 1;
                    if (hotEnrich) {
                        int cap = layoutMaxHullCapacity(l);
                        double limitHull = std::min(criteria.maxHullPct, 70.0) / 100.0 * (double)cap;
                        targetStack = (int)std::floor(limitHull / 1000.0);
                        if (targetStack < 1) targetStack = 1;
                        if (targetStack > 64) targetStack = 64;
                    }
                    for (int y = 0; y < 6; ++y) {
                        for (int x = 0; x < w; ++x) {
                            const ComponentSpec *cs = componentById(l.at(x, y).compId);
                            if (cs && cs->cat == CompCategory::HeatingCell)
                                l.at(x, y).stackSize = targetStack;
                        }
                    }
                }
                if (enrichment) {
                    if (hotEnrich && cornerId) {
                        for (int y = 0; y < 6; ++y)
                            for (int x = 0; x < w; ++x)
                                if (l.at(x, y).compId == 0)
                                    l.at(x, y).compId = cornerId;
                    }
                } else {
                    for (int y = 0; y < 6; ++y) {
                        for (int x = 0; x < w; ++x) {
                            if (l.at(x, y).compId == 0 && (x % 3) == 0) {
                                if (!coolerIds.empty() && (nextRand(rng) % 100) < 55)
                                    l.at(x, y).compId = pick(coolerIds);
                            }
                        }
                    }
                }
                if (criteria.maxFuelItems > 0 && l.fuelItemCount() > criteria.maxFuelItems) {
                    std::vector<int> fuelCells;
                    for (int y = 0; y < 6; ++y)
                        for (int x = 0; x < w; ++x) {
                            const ComponentSpec *cs = componentById(l.at(x, y).compId);
                            if (cs && cs->cat == CompCategory::Fuel) fuelCells.push_back(y * 9 + x);
                        }
                    while ((int)fuelCells.size() > criteria.maxFuelItems && !fuelCells.empty()) {
                        size_t idx = nextRand(rng) % fuelCells.size();
                        l.cells[fuelCells[idx]].compId = 0;
                        fuelCells.erase(fuelCells.begin() + (std::ptrdiff_t)idx);
                    }
                }
                return l;
            }
        }
    }

    const bool wantElectricMotif = (k == 2);
    if ((k == 0 || k == 2) && !fuelIds.empty() && !coolerIds.empty()) {
        // Dense 3x3 tile: a fuel rod surrounded by four self-venting vents,
        // with component heat vents in the corners cooling the vents.
        // Kind 2 is the electric-vent variant (Classic versions).
        const bool steam = criteria.fluidMode && ver->classicSteam;
        int fuelId = fuelIds[0];
        int bestRods = -1;
        for (size_t i = 0; i < fuelIds.size(); ++i) {
            const ComponentSpec *fs = componentById(fuelIds[i]);
            if (fs && fs->rods > bestRods) { bestRods = fs->rods; fuelId = fuelIds[i]; }
        }
        int ventId = 0;
        int bestVent = -1;
        for (size_t i = 0; i < coolerIds.size(); ++i) {
            const ComponentSpec *cs = componentById(coolerIds[i]);
            if (!cs || cs->cat != CompCategory::Vent) continue;
            if (steam) {
                if (!cs->steamVent) continue;
            } else if (wantElectricMotif) {
                if (!cs->electricVent) continue;
            } else {
                if (cs->steamVent || cs->electricVent) continue;
            }
            int score = effectiveSelfVent(*cs, *ver) + effectiveReactorVent(*cs, *ver);
            if (score > bestVent) { bestVent = score; ventId = coolerIds[i]; }
        }
        int cornerId = 0;
        const int compVentId = componentIdByKey("component_heat_vent");
        if (criteria.allowCooling) {
            for (size_t i = 0; i < coolerIds.size(); ++i) {
                if (coolerIds[i] == compVentId) { cornerId = compVentId; break; }
            }
            if (!cornerId) {
                for (size_t i = 0; i < coolerIds.size(); ++i) {
                    const ComponentSpec *cs = componentById(coolerIds[i]);
                    if (cs && cs->sideVent > 0) { cornerId = coolerIds[i]; break; }
                }
            }
        }
        if (ventId && cornerId) {
            static const int orth[4][2] = {{0,-1},{-1,0},{1,0},{0,1}};
            static const int corn[4][2] = {{-1,-1},{1,-1},{-1,1},{1,1}};
            for (int ty = 0; ty < 6; ty += 3) {
                for (int tx = 0; tx < w; tx += 3) {
                    int cx = tx + 1;
                    int cy = ty + 1;
                    if (cx < w && cy < 6) l.at(cx, cy).compId = fuelId;
                    for (int i = 0; i < 4; ++i) {
                        int nx = cx + orth[i][0];
                        int ny = cy + orth[i][1];
                        if (nx >= 0 && nx < w && ny >= 0 && ny < 6)
                            l.at(nx, ny).compId = ventId;
                    }
                    for (int i = 0; i < 4; ++i) {
                        int nx = cx + corn[i][0];
                        int ny = cy + corn[i][1];
                        if (nx >= 0 && nx < w && ny >= 0 && ny < 6)
                            l.at(nx, ny).compId = cornerId;
                    }
                }
            }
            // Fill any leftover columns with a few random coolers.
            for (int y = 0; y < 6; ++y) {
                for (int x = 0; x < w; ++x) {
                    if (l.at(x, y).compId == 0 && (x % 3) == 0) {
                        if (!coolerIds.empty() && (nextRand(rng) % 100) < 55)
                            l.at(x, y).compId = pick(coolerIds);
                    }
                }
            }
            if (criteria.maxFuelItems > 0 && l.fuelItemCount() > criteria.maxFuelItems) {
                std::vector<int> fuelCells;
                for (int y = 0; y < 6; ++y)
                    for (int x = 0; x < w; ++x) {
                        const ComponentSpec *cs = componentById(l.at(x, y).compId);
                        if (cs && cs->cat == CompCategory::Fuel) fuelCells.push_back(y * 9 + x);
                    }
                while ((int)fuelCells.size() > criteria.maxFuelItems && !fuelCells.empty()) {
                    size_t idx = nextRand(rng) % fuelCells.size();
                    l.cells[fuelCells[idx]].compId = 0;
                    fuelCells.erase(fuelCells.begin() + (std::ptrdiff_t)idx);
                }
            }
            return l;
        }
    }

    int pFuel = 15, pCool = 55;
    switch (kind % 6) {
    case 0: pFuel = 12; pCool = 62; break;
    case 1: pFuel = 22; pCool = 45; break;
    case 2: pFuel = 6;  pCool = 72; break;
    case 3: pFuel = 30; pCool = 40; break;
    case 4: pFuel = 0;  pCool = 68; break;
    case 5: pFuel = 18; pCool = 58; break;
    default: break;
    }

    for (int y = 0; y < 6; ++y) {
        for (int x = 0; x < w; ++x) {
            int roll = (int)(nextRand(rng) % 100);
            int id = 0;
            if (roll < pFuel && !fuelIds.empty()) id = pick(fuelIds);
            else if (roll < pFuel + pCool && !coolerIds.empty()) id = pick(coolerIds);
            l.at(x, y).compId = id;
        }
    }

    if (kind % 6 == 4) {
        // Sparse seed: a single fuel cell surrounded by coolers.
        int fx = w / 2;
        int fy = 2;
        l.at(fx, fy).compId = pick(fuelIds);
        if (!coolerIds.empty()) {
            static const int off[4][2] = {{-1,0},{1,0},{0,-1},{0,1}};
            for (int i = 0; i < 4; ++i) {
                int nx = fx + off[i][0], ny = fy + off[i][1];
                if (nx >= 0 && nx < w && ny >= 0 && ny < 6)
                    l.at(nx, ny).compId = pick(coolerIds);
            }
        }
    }

    if (l.fuelItemCount() == 0 && !fuelIds.empty()) {
        int fx = (int)(nextRand(rng) % w);
        int fy = (int)(nextRand(rng) % 6);
        l.at(fx, fy).compId = pick(fuelIds);
    }

    if (criteria.maxFuelItems > 0 && l.fuelItemCount() > criteria.maxFuelItems) {
        std::vector<int> fuelCells;
        for (int y = 0; y < 6; ++y)
            for (int x = 0; x < w; ++x) {
                const ComponentSpec *cs = componentById(l.at(x, y).compId);
                if (cs && cs->cat == CompCategory::Fuel) fuelCells.push_back(y * 9 + x);
            }
        while ((int)fuelCells.size() > criteria.maxFuelItems && !fuelCells.empty()) {
            size_t idx = nextRand(rng) % fuelCells.size();
            l.cells[fuelCells[idx]].compId = 0;
            fuelCells.erase(fuelCells.begin() + (std::ptrdiff_t)idx);
        }
    }
    return l;
}

Generator::Eval Generator::evaluate(const Layout &layout, int horizon) const
{
    Eval e;
    const bool enrichment = (criteria.objective == "enrichment");
    const double limitPct = enrichment ? std::min(criteria.maxHullPct, 70.0) : criteria.maxHullPct;
    const bool hotEnrich = enrichment && enrichmentHotCapable(*ver, criteria.fluidMode);
    const int capacity = layoutMaxHullCapacity(layout);
    const int limitHull = hotEnrich ? (int)std::floor(limitPct / 100.0 * (double)capacity + 1e-6) : 0;
    const int minHull = hotEnrich ? (int)std::floor(std::max(0.0, limitPct - 10.0) / 100.0 * (double)capacity + 1e-6) : 0;
    const int threshold = layoutMaxHeatingThreshold(layout);
    const bool hasHeat = layoutHasHeatingCell(layout) != 0;
    const bool directHot = hotEnrich && directHullHeating(*ver);
    const int startHull = directHot ? std::min(threshold, limitHull) : 0;
    ReactorSim sim(layout, *ver, criteria.fluidMode, true, startHull, enrichment);
    e.stats = sim.run(horizon, false, 100);
    int fuelItems = layout.fuelItemCount();
    int fuelElements = layout.fuelElementCount();
    double metric = energyMetric(e.stats);
    double hullPct = e.stats.maxHullPct;
    double hullEndPct = e.stats.hullCapacity > 0.0
            ? e.stats.hullHeatEnd * 100.0 / e.stats.hullCapacity : 0.0;
    double raw = 0.0;

    if (criteria.objective == "max_eu") {
        raw = metric;
    } else if (criteria.objective == "efficiency") {
        raw = metric / (double)std::max(1, fuelElements);
    } else if (criteria.objective == "target_eu") {
        raw = -std::fabs(metric - criteria.targetEu) + 0.001 * metric;
    } else if (criteria.objective == "min_fuel") {
        raw = -(double)fuelItems * 10000.0 + metric * 0.01;
    } else if (enrichment) {
        // EU/t is deliberately ignored. Prefer layouts with a better ratio of
        // productive breeding cells per fuel rod.
        double ratio = (double)e.stats.productiveBreedingCells / (double)std::max(1, fuelElements);
        raw = e.stats.breedingProgressPerTick * (1.0 + 0.15 * std::min(ratio, 8.0));
    } else {
        raw = metric;
    }
    e.raw = raw;

    double pen = 0.0;
    if (fuelItems <= 0) pen += 1000000.0;
    if (enrichment && e.stats.breedingProgressPerTick <= 0.0) pen += 1000000.0;
    if (e.stats.meltdown) pen += 1000000.0;
    double hullPenTol = hotEnrich ? 0.1 : 0.0;
    if (hullPct > limitPct + hullPenTol) {
        pen += (hullPct - limitPct - hullPenTol) * 300.0;
    }
    if (e.stats.componentMaxFill > 0.85) {
        pen += (e.stats.componentMaxFill - 0.85) * 5000.0;
    }
    if (e.stats.hullHeatRate > 0.0) pen += e.stats.hullHeatRate * 1000.0;
    if (hotEnrich && std::fabs(e.stats.hullHeatRate) > 0.0) pen += std::fabs(e.stats.hullHeatRate) * 1000.0;
    if (e.stats.componentMaxRate > 0.0) pen += e.stats.componentMaxRate * 1000.0;
    if (e.stats.componentBroken) pen += 100000.0;
    if (criteria.maxFuelItems > 0 && fuelItems > criteria.maxFuelItems) {
        pen += (fuelItems - criteria.maxFuelItems) * 50000.0;
    }
    if (!enrichment && criteria.minEu > 0.0 && metric + 1e-6 < criteria.minEu) {
        pen += (criteria.minEu - metric) * 100.0;
    }
    if (criteria.requireStable) {
        if (!e.stats.stableHull) pen += 5000.0;
        if (!e.stats.stableComponents) pen += 5000.0;
        if (e.stats.hullHeatRate > 0.02) pen += 2000.0;
        if (e.stats.componentMaxRate > 0.02) pen += 2000.0;
    }
    if (criteria.requireNoBreak) {
        if (e.stats.componentLifeTicks < e.stats.fuelLifeTicks && e.stats.componentLifeTicks < 1e16) {
            double ratio = 1.0 - e.stats.componentLifeTicks / std::max(1.0, e.stats.fuelLifeTicks);
            ratio = std::max(0.0, std::min(1.0, ratio));
            pen += 20000.0 * ratio;
        }
    }
    pen += (double)layout.componentCount() * (enrichment ? 0.25 : 0.005);

    int missingAdj = 0;
    int unproductiveBreed = 0;
    bool mandatoryHeatOk = true;
    bool breedingRatioOk = true;
    if (enrichment) {
        missingAdj = missingBreedingAdjacency(layout);
        unproductiveBreed = unproductiveBreedingCells(layout);
        if (missingAdj > 0) pen += missingAdj * 50000.0;
        if (unproductiveBreed > 0) pen += unproductiveBreed * 50000.0;
        if (heatingCellUsable(*ver, criteria.fluidMode) && !layoutHasHeatingCell(layout)) {
            mandatoryHeatOk = false;
            pen += 200000.0;
        }
        if (e.stats.productiveBreedingCells <= fuelElements) {
            breedingRatioOk = false;
            pen += 100000.0;
        }
    }
    bool hotOk = true;
    if (hotEnrich) {
        if (!hasHeat) { hotOk = false; pen += 200000.0; }
        if (threshold > limitHull) { hotOk = false; pen += 100000.0; }
        if (threshold < minHull) { hotOk = false; pen += 100000.0; }
        if (hullEndPct < limitPct - 10.0) { hotOk = false; pen += (limitPct - 10.0 - hullEndPct) * 500.0; }
        if (std::fabs(e.stats.hullHeatRate) > 0.05) { hotOk = false; pen += (std::fabs(e.stats.hullHeatRate) - 0.05) * 2000.0; }
    }
    e.penalized = raw - pen;

    double hullTol = hotEnrich ? 0.1 : 1e-6;
    bool feasible = fuelItems > 0 && !e.stats.meltdown && hullPct <= limitPct + hullTol
            && !e.stats.componentBroken && e.stats.componentMaxFill <= 0.85;
    if (enrichment && e.stats.breedingProgressPerTick <= 0.0) feasible = false;
    if (enrichment && missingAdj > 0) feasible = false;
    if (enrichment && unproductiveBreed > 0) feasible = false;
    if (enrichment && !mandatoryHeatOk) feasible = false;
    if (enrichment && !breedingRatioOk) feasible = false;
    if (criteria.maxFuelItems > 0 && fuelItems > criteria.maxFuelItems) feasible = false;
    if (!enrichment && criteria.minEu > 0.0 && metric + 1e-6 < criteria.minEu) feasible = false;
    if (criteria.requireStable) {
        if (!e.stats.stableHull || !e.stats.stableComponents) feasible = false;
        if (e.stats.hullHeatRate > 0.02) feasible = false;
        if (e.stats.componentMaxRate > 0.02) feasible = false;
    }
    if (hotEnrich && !hotOk) feasible = false;
    if (criteria.requireNoBreak) {
        if (e.stats.componentLifeTicks < e.stats.fuelLifeTicks && e.stats.componentLifeTicks < 1e16)
            feasible = false;
    }
    e.feasible = feasible;
    return e;
}

void Generator::validateFinal(const Layout &layout, SimStats &stats, bool &feasible, std::string &message) const
{
    const bool enrichment = (criteria.objective == "enrichment");
    const double limitPct = enrichment ? std::min(criteria.maxHullPct, 70.0) : criteria.maxHullPct;
    const bool hotEnrich = enrichment && enrichmentHotCapable(*ver, criteria.fluidMode);
    const int capacity = layoutMaxHullCapacity(layout);
    const int limitHull = hotEnrich ? (int)std::floor(limitPct / 100.0 * (double)capacity + 1e-6) : 0;
    const int minHull = hotEnrich ? (int)std::floor(std::max(0.0, limitPct - 10.0) / 100.0 * (double)capacity + 1e-6) : 0;
    const int threshold = layoutMaxHeatingThreshold(layout);
    const bool hasHeat = layoutHasHeatingCell(layout) != 0;
    ReactorSim sim(layout, *ver, criteria.fluidMode, true, 0, enrichment);
    stats = sim.run(hotEnrich ? 5000 : 4000, true, 200);
    int fuelItems = layout.fuelItemCount();
    int fuelElements = layout.fuelElementCount();
    double metric = energyMetric(stats);
    double hullTolV = hotEnrich ? 0.1 : 1e-6;
    bool ok = fuelItems > 0 && !stats.meltdown && stats.maxHullPct <= limitPct + hullTolV
            && !stats.componentBroken && stats.componentMaxFill <= 0.85;
    if (enrichment && stats.breedingProgressPerTick <= 0.0) ok = false;
    if (enrichment && missingBreedingAdjacency(layout) > 0) ok = false;
    if (enrichment && unproductiveBreedingCells(layout) > 0) ok = false;
    if (enrichment && heatingCellUsable(*ver, criteria.fluidMode) && !layoutHasHeatingCell(layout)) ok = false;
    if (enrichment && stats.productiveBreedingCells <= fuelElements) ok = false;
    if (criteria.maxFuelItems > 0 && fuelItems > criteria.maxFuelItems) ok = false;
    if (!enrichment && criteria.minEu > 0.0 && metric + 1e-6 < criteria.minEu) ok = false;
    if (criteria.requireStable) {
        if (!stats.stableHull || !stats.stableComponents) ok = false;
        if (stats.hullHeatRate > 0.02) ok = false;
        if (stats.componentMaxRate > 0.02) ok = false;
    }
    bool hotTempOk = true;
    if (hotEnrich) {
        double endPct = stats.hullCapacity > 0.0 ? stats.hullHeatEnd * 100.0 / stats.hullCapacity : 0.0;
        if (!hasHeat) hotTempOk = false;
        if (threshold > limitHull) hotTempOk = false;
        if (threshold < minHull) hotTempOk = false;
        if (endPct < limitPct - 10.0) hotTempOk = false;
        if (std::fabs(stats.hullHeatRate) > 0.05) hotTempOk = false;
        if (!hotTempOk) ok = false;
    }
    if (criteria.requireNoBreak) {
        if (stats.componentLifeTicks < stats.fuelLifeTicks && stats.componentLifeTicks < 1e16)
            ok = false;
    }
    feasible = ok;
    if (!ok) {
        if (stats.meltdown) message = "Validation: layout melts down under long simulation.";
        else if (stats.componentBroken) message = "Validation: a component breaks during long simulation.";
        else if (stats.componentMaxFill > 0.85) message = "Validation: a component gets too close to overflowing.";
        else if (stats.maxHullPct > limitPct + hullTolV) message = "Validation: hull heat exceeds the limit.";
        else if (enrichment && (missingBreedingAdjacency(layout) > 0 || unproductiveBreedingCells(layout) > 0))
            message = "Validation: breeder rods and breeding cells must all touch each other.";
        else if (enrichment && heatingCellUsable(*ver, criteria.fluidMode) && !layoutHasHeatingCell(layout))
            message = "Validation: breeder needs at least one heating cell stack.";
        else if (enrichment && stats.productiveBreedingCells <= fuelElements)
            message = "Validation: breeder must have more productive breeding cells than fuel rods.";
        else if (hotEnrich && !hotTempOk) message = "Validation: breeder did not hold the target temperature safely.";
        else if (criteria.requireStable && (!stats.stableHull || !stats.stableComponents || stats.hullHeatRate > 0.02 || stats.componentMaxRate > 0.02))
            message = "Validation: layout is not thermally stable over a long run.";
        else message = "Validation: criteria not met over a long run.";
    } else {
        message = "Generated layout meets the criteria.";
    }
}

GeneratorResult Generator::run()
{
    GeneratorResult result;
    if (fuelIds.empty()) {
        result.message = "No fuel rods are available for the selected version and fuel mode.";
        return result;
    }
    if (allIds.empty()) {
        result.message = "No components available.";
        return result;
    }

    uint32_t rng = criteria.seed;
    if (rng == 0) {
        rng = (uint32_t)std::chrono::duration_cast<std::chrono::microseconds>(
                    std::chrono::steady_clock::now().time_since_epoch()).count();
        rng ^= (uint32_t)(uintptr_t)this;
    }

    int totalEvals = totalEvaluationsForEffort(criteria.effort);
    int restarts = restartsForEffort(criteria.effort);
    int itersPerRestart = std::max(50, totalEvals / restarts);
    int horizon = searchHorizonForEffort(criteria.effort);
    if (criteria.objective == "enrichment" && enrichmentHotCapable(*ver, criteria.fluidMode) &&
        !directHullHeating(*ver)) {
        // Indirect heating (Legacy / Classic Era A) needs time to warm the
        // coolant/exchanger network up to the target hull temperature.
        horizon = std::max(horizon, 1000);
    }

    struct Candidate {
        double raw;
        double penalized;
        Layout layout;
    };
    std::vector<Candidate> top;
    Candidate bestAny;
    bestAny.raw = -1e18; bestAny.penalized = -1e18;
    bool haveAny = false;
    bool cancelled = false;

    auto betterCandidate = [](const Candidate &a, const Candidate &b) {
        return a.raw > b.raw;
    };
    auto sameLayout = [](const Layout &a, const Layout &b, int w) {
        for (int y = 0; y < 6; ++y)
            for (int x = 0; x < w; ++x) {
                const LayoutCell &ca = a.at(x, y);
                const LayoutCell &cb = b.at(x, y);
                if (ca.compId != cb.compId || ca.stackSize != cb.stackSize ||
                    ca.initialHeat != cb.initialHeat || ca.pumpDirs != cb.pumpDirs)
                    return false;
            }
        return true;
    };

    auto consider = [&](const Layout &layout, const Eval &e) {
        if (!haveAny || e.penalized > bestAny.penalized) {
            bestAny.raw = e.raw;
            bestAny.penalized = e.penalized;
            bestAny.layout = layout;
            haveAny = true;
        }
        if (e.feasible) {
            ++feasibleFound;
            int w = 3 + criteria.chambers;
            int dupIndex = -1;
            for (size_t i = 0; i < top.size(); ++i) {
                if (sameLayout(top[i].layout, layout, w)) { dupIndex = (int)i; break; }
            }
            if (dupIndex >= 0) {
                if (e.raw > top[dupIndex].raw) {
                    top[dupIndex].raw = e.raw;
                    top[dupIndex].penalized = e.penalized;
                    top[dupIndex].layout = layout;
                    std::sort(top.begin(), top.end(), betterCandidate);
                }
            } else {
                Candidate c;
                c.raw = e.raw;
                c.penalized = e.penalized;
                c.layout = layout;
                top.push_back(c);
                std::sort(top.begin(), top.end(), betterCandidate);
                if (top.size() > 12) top.pop_back();
            }
        }
    };

    double T0 = 40.0;
    if (criteria.objective == "efficiency") T0 = 2.0;
    else if (criteria.objective == "target_eu") T0 = 100.0;
    else if (criteria.objective == "min_fuel") T0 = 1500.0;

    auto report = [&](int evaluatedNow) {
        if (!progress) return;
        int pct = totalEvals > 0 ? (int)((double)evaluatedNow * 100.0 / (double)totalEvals) : 0;
        if (pct > 99) pct = 99;
        if (pct < 0) pct = 0;
        progress(pct, evaluatedNow, (int)top.size());
    };

    auto evaluateAndCount = [&](const Layout &l) -> Eval {
        Eval e = evaluate(l, horizon);
        ++evaluated;
        consider(l, e);
        int reportInterval = std::max(20, totalEvals / 2000);
        if ((evaluated % reportInterval) == 0) report(evaluated);
        return e;
    };

    auto mutate = [&](Layout &l) {
        int w = 3 + criteria.chambers;
        int move = (int)(nextRand(rng) % 100);
        auto randCell = [&]() -> int {
            int x = (int)(nextRand(rng) % w);
            int y = (int)(nextRand(rng) % 6);
            return y * 9 + x;
        };
        auto pick = [&](const std::vector<int> &v) -> int {
            if (v.empty()) return 0;
            return v[nextRand(rng) % v.size()];
        };
        auto countFuel = [&]() -> int {
            int n = 0;
            for (int y = 0; y < 6; ++y)
                for (int x = 0; x < w; ++x) {
                    const ComponentSpec *s = componentById(l.at(x, y).compId);
                    if (s && s->cat == CompCategory::Fuel) ++n;
                }
            return n;
        };
        auto setCell = [&](int cellIndex, int id) {
            l.cells[cellIndex].compId = id;
            l.cells[cellIndex].initialHeat = 0;
            int stack = 1;
            const ComponentSpec *ns = componentById(id);
            if (ns && ns->cat == CompCategory::HeatingCell) {
                int cap = layoutMaxHullCapacity(l);
                double limitHull = std::min(criteria.maxHullPct, 70.0) / 100.0 * (double)cap;
                int targetStack = (int)std::floor(limitHull / 1000.0);
                if (targetStack < 1) targetStack = 1;
                if (targetStack > 64) targetStack = 64;
                if ((nextRand(rng) % 100) < 40) {
                    int delta = (int)(nextRand(rng) % 3) - 1;
                    stack = targetStack + delta;
                } else {
                    int range = std::min(64, std::max(8, targetStack + 4));
                    stack = 1 + (int)(nextRand(rng) % (uint32_t)range);
                }
                if (stack < 1) stack = 1;
                if (stack > 64) stack = 64;
            }
            l.cells[cellIndex].stackSize = stack;
            l.cells[cellIndex].hasAutomationThreshold = false;
            l.cells[cellIndex].hasReactorPause = false;
        };

        if (criteria.objective == "enrichment") {
            int breedingId = 0;
            for (size_t i = 0; i < coolerIds.size(); ++i) {
                const ComponentSpec *cs = componentById(coolerIds[i]);
                if (!cs) continue;
                if (cs->cat == CompCategory::DepletedIsotope || cs->cat == CompCategory::Lithium) {
                    breedingId = coolerIds[i];
                    if (cs->key == "depleted_isotope_cell" || cs->key == "lithium_cell") break;
                }
            }
            int platingId = 0;
            for (size_t i = 0; i < coolerIds.size(); ++i) {
                const ComponentSpec *cs = componentById(coolerIds[i]);
                if (cs && cs->cat == CompCategory::Plating && cs->maxHeatAdd >= 2000) { platingId = coolerIds[i]; break; }
            }
            if (!platingId) {
                for (size_t i = 0; i < coolerIds.size(); ++i) {
                    const ComponentSpec *cs = componentById(coolerIds[i]);
                    if (cs && cs->cat == CompCategory::Plating) { platingId = coolerIds[i]; break; }
                }
            }
            int sub = (int)(nextRand(rng) % 100);
            if (sub < 22 && platingId) {
                // Toggle a heat-capacity plating on an empty/plating cell.
                int a = randCell();
                const ComponentSpec *os = componentById(l.cells[a].compId);
                if (!os) { setCell(a, platingId); return; }
                if (os->cat == CompCategory::Plating) { setCell(a, 0); return; }
                for (int tries = 0; tries < 8; ++tries) {
                    int b = randCell();
                    if (l.cells[b].compId == 0) { setCell(b, platingId); return; }
                }
                return;
            }
            if (sub < 47 && breedingId) {
                // Add a breeding cell next to a fuel rod (replacing a cooler if needed).
                static const int off[4][2] = {{-1,0},{1,0},{0,-1},{0,1}};
                for (int tries = 0; tries < 12; ++tries) {
                    int a = randCell();
                    const ComponentSpec *fs = componentById(l.cells[a].compId);
                    if (!fs || fs->cat != CompCategory::Fuel) continue;
                    int ax = a % 9, ay = a / 9;
                    int d = (int)(nextRand(rng) % 4);
                    int nx = ax + off[d][0], ny = ay + off[d][1];
                    if (nx < 0 || nx >= w || ny < 0 || ny >= 6) continue;
                    const ComponentSpec *ns = componentById(l.at(nx, ny).compId);
                    if (ns && (ns->cat == CompCategory::Fuel || ns->cat == CompCategory::HeatingCell ||
                               ns->cat == CompCategory::DepletedIsotope || ns->cat == CompCategory::Lithium))
                        continue;
                    setCell(ny * 9 + nx, breedingId);
                    return;
                }
                return;
            }
            if (sub < 67 && fuelIds.size() > 1) {
                // Upgrade/downgrade a fuel rod size in place.
                int a = randCell();
                const ComponentSpec *fs = componentById(l.cells[a].compId);
                if (fs && fs->cat == CompCategory::Fuel) {
                    int oldId = l.cells[a].compId;
                    int newId = oldId;
                    for (int tries = 0; tries < 4 && newId == oldId; ++tries)
                        newId = pick(fuelIds);
                    if (newId != oldId) setCell(a, newId);
                }
                return;
            }
            if (sub < 82) {
                // Remove a non-essential cooler to keep the layout minimal.
                int a = randCell();
                const ComponentSpec *cs = componentById(l.cells[a].compId);
                if (cs && (cs->cat == CompCategory::Coolant || cs->cat == CompCategory::Condensator ||
                           cs->cat == CompCategory::Exchanger || cs->cat == CompCategory::HeatPump ||
                           cs->cat == CompCategory::Reflector)) {
                    setCell(a, 0);
                }
                return;
            }
        }

        if (criteria.objective != "enrichment" && (nextRand(rng) % 100) < 30) {
            int sub = (int)(nextRand(rng) % 100);
            if (sub < 50 && fuelIds.size() > 1) {
                int a = randCell();
                const ComponentSpec *fs = componentById(l.cells[a].compId);
                if (fs && fs->cat == CompCategory::Fuel) {
                    int oldId = l.cells[a].compId;
                    int newId = oldId;
                    for (int tries = 0; tries < 4 && newId == oldId; ++tries) newId = pick(fuelIds);
                    if (newId != oldId) setCell(a, newId);
                }
                return;
            }
            if (sub >= 50 && !coolerIds.empty()) {
                static const int off[4][2] = {{-1,0},{1,0},{0,-1},{0,1}};
                for (int tries = 0; tries < 10; ++tries) {
                    int a = randCell();
                    const ComponentSpec *fs = componentById(l.cells[a].compId);
                    if (!fs || fs->cat != CompCategory::Fuel) continue;
                    int ax = a % 9, ay = a / 9;
                    int d = (int)(nextRand(rng) % 4);
                    int nx = ax + off[d][0], ny = ay + off[d][1];
                    if (nx < 0 || nx >= w || ny < 0 || ny >= 6) continue;
                    const ComponentSpec *ns = componentById(l.at(nx, ny).compId);
                    if (ns && (ns->cat == CompCategory::Fuel || ns->cat == CompCategory::HeatingCell))
                        continue;
                    setCell(ny * 9 + nx, pick(coolerIds));
                    return;
                }
                return;
            }
        }

        if (move < 10) {
            int a = randCell();
            int b = randCell();
            if (a != b) {
                LayoutCell tmp = l.cells[a];
                l.cells[a] = l.cells[b];
                l.cells[b] = tmp;
                l.cells[a].initialHeat = 0;
                l.cells[b].initialHeat = 0;
            }
            return;
        }
        if (move < 17) {
            int a = randCell();
            int ax = a % 9, ay = a / 9;
            static const int off[4][2] = {{-1,0},{1,0},{0,-1},{0,1}};
            int d = (int)(nextRand(rng) % 4);
            int nx = ax + off[d][0], ny = ay + off[d][1];
            if (nx >= 0 && nx < w && ny >= 0 && ny < 6) {
                int nid = l.at(nx, ny).compId;
                const ComponentSpec *ns = componentById(nid);
                if (ns && ns->cat == CompCategory::Fuel && criteria.maxFuelItems > 0) {
                    const ComponentSpec *os = componentById(l.cells[a].compId);
                    if (!(os && os->cat == CompCategory::Fuel) && countFuel() >= criteria.maxFuelItems)
                        return;
                }
                setCell(a, nid);
            }
            return;
        }

        int a = randCell();
        const ComponentSpec *oldSpec = componentById(l.cells[a].compId);
        bool oldFuel = oldSpec && oldSpec->cat == CompCategory::Fuel;

        int kind = (int)(nextRand(rng) % 100);
        int newId = 0;
        if (kind < 32 && !fuelIds.empty()) newId = pick(fuelIds);
        else if (kind < 90 && !coolerIds.empty()) newId = pick(coolerIds);
        else newId = 0;

        const ComponentSpec *newSpec = componentById(newId);
        bool newFuel = newSpec && newSpec->cat == CompCategory::Fuel;
        if (newFuel && !oldFuel && criteria.maxFuelItems > 0 && countFuel() >= criteria.maxFuelItems) {
            newId = 0;
        }
        if (oldFuel && !newFuel && countFuel() <= 1) {
            // Never remove the last fuel rod.
            newId = pick(fuelIds);
        }
        setCell(a, newId);
    };

    for (int r = 0; r < restarts; ++r) {
        if (cancelled) break;
        if (cancel && cancel()) { cancelled = true; break; }
        Layout cur = makeSeed(r, rng);
        if (criteria.objective == "enrichment") repairEnrichmentLayout(cur);
        rng = nextRand(rng);
        if (rng == 0) rng = 0x13579bdfu;
        Eval curE = evaluateAndCount(cur);

        int iters = itersPerRestart;
        for (int it = 0; it < iters; ++it) {
            if (cancel && cancel()) { cancelled = true; break; }
            Layout cand = cur;
            mutate(cand);
            if (criteria.objective == "enrichment") repairEnrichmentLayout(cand);
            Eval ce = evaluateAndCount(cand);
            double progressFrac = (double)it / (double)std::max(1, iters);
            double T = T0 * (1.0 - progressFrac) + 0.05;
            double diff = ce.penalized - curE.penalized;
            if (diff >= 0.0 || rand01(rng) < std::exp(diff / std::max(1e-6, T))) {
                cur = cand;
                curE = ce;
            }
        }
        if (cancelled) break;
    }
    if (progress) progress(100, evaluated, (int)top.size());
    result.evaluated = evaluated;

    int w = 3 + criteria.chambers;
    (void)w;

    if (!top.empty()) {
        std::string lastMsg;
        for (size_t i = 0; i < top.size(); ++i) {
            SimStats stats;
            bool feasible = false;
            std::string msg;
            validateFinal(top[i].layout, stats, feasible, msg);
            if (feasible) {
                result.ok = true;
                result.feasible = true;
                result.layout = top[i].layout;
                result.layout.recycleBreeding = (criteria.objective == "enrichment");
                result.stats = stats;
                result.score = top[i].raw;
                result.message = cancelled ? "Generation cancelled; returning best validated layout." : msg;
                return result;
            }
            lastMsg = msg;
        }
        // None of the top candidates passed long validation. Return the best
        // one anyway with its long-run stats and explain.
        SimStats stats;
        bool feasible = false;
        std::string msg;
        validateFinal(top[0].layout, stats, feasible, msg);
        result.ok = true;
        result.feasible = feasible;
        result.layout = top[0].layout;
        result.layout.recycleBreeding = (criteria.objective == "enrichment");
        result.stats = stats;
        result.score = top[0].raw;
        result.message = msg.empty() ? lastMsg : msg;
        return result;
    }

    if (haveAny) {
        SimStats stats;
        bool feasible = false;
        std::string msg;
        validateFinal(bestAny.layout, stats, feasible, msg);
        result.ok = true;
        result.feasible = feasible;
        result.layout = bestAny.layout;
        result.layout.recycleBreeding = (criteria.objective == "enrichment");
        result.stats = stats;
        result.score = bestAny.raw;
        result.message = std::string("No layout fully satisfied the criteria. Closest attempt: ") + msg;
        return result;
    }

    result.message = "Generator did not produce a layout.";
    return result;
}

} // namespace ic2
