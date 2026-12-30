#include "simulator.h"

#include <algorithm>
#include <cmath>
#include <cstring>

namespace ic2 {

static int clampInt(int v, int lo, int hi)
{
    return v < lo ? lo : (v > hi ? hi : v);
}

static double round1(double v)
{
    return std::floor(v * 10.0 + 0.5) / 10.0;
}

static long long triangular(long long n)
{
    return n * (n + 1) / 2;
}

ReactorSim::ReactorSim(const Layout& layout, const VersionProfile& ver, bool fluidMode,
                       bool producing, int initialHullOverride, bool recycleBreeding)
    : layout(layout),
      ver(ver),
      width(clampInt(layout.chambers, 0, 6) + 3),
      fluidMode(fluidMode),
      steamMode(fluidMode && ver.classicSteam),
      producing(producing),
      recycleBreeding(recycleBreeding),
      hullHeat(initialHullOverride >= 0 ? initialHullOverride : layout.initialHullHeat),
      maxHeat(10000),
      hem(1.0),
      tickOutput(0.0),
      tickEu(0.0),
      tickGenerated(0),
      emitHeatBuffer(0),
      tickHotCoolant(0.0),
      tickHu(0.0),
      tickSteam(0.0),
      tickBreedPulses(0),
      tickBreedProgress(0.0),
      tickBreedCycles(0),
      ticks(0),
      meltdown(false),
      meltdownTick(-1),
      firstBreakRecorded(false),
      firstBreakTick(-1),
      firstBreakX(-1),
      firstBreakY(-1)
{
    if (hullHeat < 0) hullHeat = 0;

    for (int y = 0; y < 6; ++y) {
        for (int x = 0; x < 9; ++x) {
            int i = idx(x, y);
            grid[i] = Cell();
            if (x >= width) continue;
            const LayoutCell &lc = layout.at(x, y);
            const ComponentSpec *spec = componentById(lc.compId);
            if (!spec) continue;
            if (!componentActive(*spec, ver, fluidMode)) continue; // ignored in this version/mode
            Cell &c = grid[i];
            c.compId = lc.compId;
            c.spec = spec;
            c.alive = true;
            c.stackSize = (spec->cat == CompCategory::HeatingCell)
                    ? clampInt(lc.stackSize > 0 ? lc.stackSize : 1, 1, 64) : 1;
            c.pumpDirs = lc.pumpDirs;
            c.heat = 0;
            c.damage = 0;

            switch (spec->cat) {
            case CompCategory::Coolant:
            case CompCategory::Vent:
            case CompCategory::Exchanger: {
                int cap = effectiveCapacity(*spec, ver);
                c.heat = clampInt(lc.initialHeat, 0, std::max(0, cap - 1));
                break;
            }
            case CompCategory::Condensator: {
                int cap = effectiveCapacity(*spec, ver);
                c.damage = clampInt(lc.initialHeat, 0, std::max(0, cap - 1));
                break;
            }
            case CompCategory::DepletedIsotope: {
                int mode = effectiveDepletedMode(*spec, ver);
                int life = effectiveDepletedLife(*spec, ver);
                if (mode == 1 || mode == 3) c.damage = life;
                else c.damage = 0;
                break;
            }
            default:
                break;
            }
            c.peakHeat = c.heat;
            c.peakDamage = c.damage;
        }
    }
}

void ReactorSim::recordBreak(int x, int y, const Cell &c)
{
    if (firstBreakRecorded) return;
    firstBreakRecorded = true;
    firstBreakTick = ticks + 1;
    firstBreakX = x;
    firstBreakY = y;
    firstBreakName = c.spec ? c.spec->name : std::string("Component");
}

void ReactorSim::destroyCell(int x, int y)
{
    if (!inBounds(x, y)) return;
    Cell &c = grid[idx(x, y)];
    if (!c.alive) return;
    recordBreak(x, y, c);
    c.alive = false;
    c.compId = 0;
    c.spec = nullptr;
    c.heat = 0;
    c.damage = 0;
}

bool ReactorSim::canStoreHeat(const Cell &c) const
{
    if (!c.alive || !c.spec) return false;
    switch (c.spec->cat) {
    case CompCategory::Coolant:
    case CompCategory::Vent:
    case CompCategory::Exchanger:
        return true;
    case CompCategory::Condensator: {
        int cap = effectiveCapacity(*c.spec, ver);
        if (ver.family == Family::Experimental) return c.damage < cap;
        return c.damage + 1 < cap;
    }
    default:
        return false;
    }
}

int ReactorSim::currentHeatForExchange(const Cell &c) const
{
    if (!c.alive || !c.spec) return 0;
    switch (c.spec->cat) {
    case CompCategory::Coolant:
    case CompCategory::Vent:
    case CompCategory::Exchanger:
        return c.heat;
    case CompCategory::Condensator:
        return 0; // IC2's condenser reports 0 current heat to neighbours
    default:
        return 0;
    }
}

int ReactorSim::maxHeatOf(const Cell &c) const
{
    if (!c.alive || !c.spec) return 0;
    switch (c.spec->cat) {
    case CompCategory::Coolant:
    case CompCategory::Vent:
    case CompCategory::Exchanger:
    case CompCategory::Condensator:
        return effectiveCapacity(*c.spec, ver);
    default:
        return 0;
    }
}

int ReactorSim::alterHeat(int x, int y, int amount)
{
    Cell *c = cellAt(x, y);
    if (!c) return amount;
    return alterHeatCell(*c, x, y, amount);
}

int ReactorSim::alterHeatCell(Cell &c, int x, int y, int amount)
{
    if (!c.alive || !c.spec) return amount;

    switch (c.spec->cat) {
    case CompCategory::Coolant:
    case CompCategory::Vent:
    case CompCategory::Exchanger: {
        int cap = effectiveCapacity(*c.spec, ver);
        int myHeat = c.heat + amount;
        if (myHeat > cap) {
            int ret = cap - myHeat + 1;
            destroyCell(x, y);
            return ret;
        }
        int ret = 0;
        if (myHeat < 0) {
            ret = myHeat;
            myHeat = 0;
        }
        c.heat = myHeat;
        if (c.heat > c.peakHeat) c.peakHeat = c.heat;
        return ret;
    }
    case CompCategory::Condensator: {
        int cap = effectiveCapacity(*c.spec, ver);
        if (ver.family == Family::Experimental) {
            if (amount < 0) return amount;
            int can = cap - c.damage;
            if (can > amount) can = amount;
            amount -= can;
            c.damage += can;
        } else {
            int can = cap - (c.damage + 1);
            if (can > amount) can = amount;
            amount -= can;
            c.damage += can;
            if (c.damage < 0) c.damage = 0;
        }
        if (c.damage > c.peakDamage) c.peakDamage = c.damage;
        return amount;
    }
    default:
        return amount;
    }
}

double ReactorSim::fuelPulseValue(const Cell &c) const
{
    if (!c.spec || c.spec->cat != CompCategory::Fuel) return 0.0;
    if (steamMode && ver.classicSteam) return 0.0;
    FuelStats fs = fuelStatsFor(*c.spec, ver);
    if (fs.moxStyle) {
        double ratio = maxHeat > 0 ? (double)hullHeat / (double)maxHeat : 0.0;
        return fs.energyPerPulse * (1.0 + 4.0 * ratio);
    }
    return fs.energyPerPulse;
}

void ReactorSim::wearReflector(int x, int y)
{
    Cell *c = cellAt(x, y);
    if (!c || !c->spec || c->spec->cat != CompCategory::Reflector) return;
    int life = effectiveReflectorLife(*c->spec, ver);
    if (life <= 0) return; // Exp iridium (truly infinite)
    const bool iridium = c->spec->isIridium;
    if (ver.family == Family::Classic1192) {
        // Classic 1.19.2 checks the damage before incrementing; iridium is
        // unbreakable-but-stops at max damage, regular reflectors break.
        if (c->damage >= life) {
            if (!iridium) destroyCell(x, y);
            return;
        }
        c->damage += 1;
        return;
    }
    if (iridium) {
        // Classic Era B iridium reflector: stops at max damage, never breaks.
        if (c->damage + 1 > life) return;
        c->damage += 1;
        return;
    }
    if (ver.family == Family::Classic) {
        if (c->damage + 1 > life) destroyCell(x, y);
        else c->damage += 1;
    } else {
        if (c->damage + 1 >= life) destroyCell(x, y);
        else c->damage += 1;
    }
}

void ReactorSim::updateDepleted(int x, int y)
{
    Cell *c = cellAt(x, y);
    if (!c || !c->spec || c->spec->cat != CompCategory::DepletedIsotope) return;
    int mode = effectiveDepletedMode(*c->spec, ver);
    if (mode == 0) mode = 1;
    int life = effectiveDepletedLife(*c->spec, ver);
    int denom = (mode == 3) ? 1000 : 3000;
    int gain = 1 + hullHeat / denom;
    tickBreedPulses += 1;
    tickBreedProgress += (double)gain;
    c->breedPulses += 1;

    if (mode == 1 || mode == 3) {
        int lvl = c->damage - gain;
        if (lvl <= 0) {
            if (recycleBreeding) {
                c->damage = life;
                tickBreedCycles += 1;
            } else {
                destroyCell(x, y);
            }
        } else {
            c->damage = lvl;
        }
    } else {
        // Exp 1.12.2 depleted isotope fuel rod counts upward + heat/3000.
        int lvl = c->damage + gain;
        if (lvl >= life) {
            if (recycleBreeding) {
                c->damage = 0;
                tickBreedCycles += 1;
            } else {
                destroyCell(x, y);
            }
        } else {
            c->damage = lvl;
        }
    }
}

void ReactorSim::updateLithium(int x, int y)
{
    Cell *c = cellAt(x, y);
    if (!c || !c->spec || c->spec->cat != CompCategory::Lithium) return;
    int gain = 1 + hullHeat / 3000;
    tickBreedPulses += 1;
    tickBreedProgress += (double)gain;
    c->breedPulses += 1;
    int lvl = c->damage + gain;
    if (lvl >= 10000) {
        if (recycleBreeding) {
            c->damage = 0;
            tickBreedCycles += 1;
        } else {
            destroyCell(x, y);
        }
    } else {
        c->damage = lvl;
    }
}

bool ReactorSim::acceptPulse(int tx, int ty, int sx, int sy, Phase phase)
{
    Cell *tp = cellAt(tx, ty);
    if (!tp) return false;
    Cell &t = *tp;
    if (!t.spec) return false;

    bool energyPhase = (phase == LegacyCombined || phase == EnergyOnly);
    bool heatPhase = (phase == LegacyCombined || phase == HeatOnly);

    switch (t.spec->cat) {
    case CompCategory::Fuel:
        if (energyPhase) {
            tickOutput += fuelPulseValue(t);
        }
        return true;

    case CompCategory::Reflector: {
        const bool isClassicC = (ver.family == Family::Classic1192);
        int life = effectiveReflectorLife(*t.spec, ver);
        // Classic iridium is unbreakable-but-stops: once exhausted it returns
        // false and no longer counts as a pulse/reflector.
        if (t.spec->isIridium && life > 0 && t.damage >= life) return false;

        if (steamMode && ver.classicSteam) {
            if (isClassicC) {
                if (phase == EnergyOnly) wearReflector(tx, ty);
            } else {
                if (phase == LegacyCombined || phase == HeatOnly) wearReflector(tx, ty);
            }
            return true;
        }

        if (isClassicC) {
            if (phase == HeatOnly) return true; // heat pass: pulseable, no output/wear
            // Energy pass (also the Classic 1.19.2 damageTick pass).
            if (phase == EnergyOnly) {
                tickOutput += 1.0; // Classic reflectors are flat +1, never bounce
                wearReflector(tx, ty);
            }
            return true;
        }

        if (phase == LegacyCombined) {
            tickOutput += 1.0;
            wearReflector(tx, ty);
            return true;
        }
        if (energyPhase) {
            if (ver.reflectorBounce) {
                Cell *sp = cellAt(sx, sy);
                if (sp && sp->spec && sp->spec->cat == CompCategory::Fuel) {
                    tickOutput += fuelPulseValue(*sp);
                } else {
                    tickOutput += 1.0;
                }
            } else {
                tickOutput += 1.0;
            }
        } else if (heatPhase) {
            wearReflector(tx, ty);
        }
        return true;
    }

    case CompCategory::DepletedIsotope: {
        bool doUpdate = false;
        if (ver.family == Family::Classic || ver.family == Family::Classic1192) {
            if (!ver.twoPass) {
                doUpdate = (phase == LegacyCombined);
            } else if (steamMode) {
                // Classic steam reactors only update on their damage tick:
                // Era A/B heat pass, Era C energy pass.
                doUpdate = (ver.family == Family::Classic1192) ? (phase == EnergyOnly)
                                                               : (phase == HeatOnly);
            } else {
                // Classic electric isotopic cells update in both passes.
                doUpdate = (phase == HeatOnly || phase == EnergyOnly);
            }
        } else {
            doUpdate = heatPhase; // Legacy combined / Exp heat pass
        }
        if (doUpdate) updateDepleted(tx, ty);
        return true;
    }

    case CompCategory::Lithium:
        if (heatPhase) updateLithium(tx, ty);
        return true;

    default:
        return false;
    }
}

void ReactorSim::distributeHeat(int x, int y, int heat, const int (*off)[2], int offCount)
{
    int acceptors[8];
    int acceptorCount = 0;
    for (int i = 0; i < offCount; ++i) {
        int nx = x + off[i][0];
        int ny = y + off[i][1];
        Cell *n = cellAt(nx, ny);
        if (n && canStoreHeat(*n)) acceptors[acceptorCount++] = idx(nx, ny);
    }

    int pos = 0;
    while (pos < acceptorCount && heat > 0) {
        int share = heat / (acceptorCount - pos);
        heat -= share;
        int ai = acceptors[pos++];
        int ax = ai % 9;
        int ay = ai / 9;
        Cell *a = cellAt(ax, ay);
        if (!a) continue;
        int ret = alterHeatCell(*a, ax, ay, share);
        heat += ret;
    }
    if (heat > 0) hullHeat += heat;
}

void ReactorSim::processFuel(int x, int y, Phase phase)
{
    Cell *cp = cellAt(x, y);
    if (!cp || !cp->spec || cp->spec->cat != CompCategory::Fuel) return;
    if (!producing) return;

    const ComponentSpec &spec = *cp->spec;
    FuelStats fs = fuelStatsFor(spec, ver);
    int rods = fs.rods > 0 ? fs.rods : 1;
    int pulseRate = fs.pulseRate > 0 ? fs.pulseRate : 1;
    int connPulses = fs.connectionPulses > 0 ? fs.connectionPulses : 1;
    int base = (1 + rods / 2) * pulseRate;

    static const int off4[4][2] = {{-1,0},{1,0},{0,-1},{0,1}};
    static const int off8[8][2] = {{-1,0},{1,0},{0,-1},{0,1},{-1,-1},{1,-1},{-1,1},{1,1}};
    // Classic Era C Ender Pearl pulse ray: diagonals + full row (±1..±9) +
    // full column (±1..±6), in the same order as EnderUranium.
    static const int offRay[34][2] = {
        {-1,-1},{1,-1},{-1,1},{1,1},
        {1,0},{-1,0},{2,0},{-2,0},{3,0},{-3,0},{4,0},{-4,0},{5,0},{-5,0},
        {6,0},{-6,0},{7,0},{-7,0},{8,0},{-8,0},{9,0},{-9,0},
        {0,1},{0,-1},{0,2},{0,-2},{0,3},{0,-3},{0,4},{0,-4},{0,5},{0,-5},
        {0,6},{0,-6}
    };
    const int (*pulseOff)[2];
    int pulseCount;
    if (fs.rayPulse) {
        pulseOff = offRay;
        pulseCount = 34;
    } else if (fs.pulseArea == 8) {
        pulseOff = off8;
        pulseCount = 8;
    } else {
        pulseOff = off4;
        pulseCount = 4;
    }
    const int (*heatOff)[2] = (fs.heatArea == 8) ? off8 : off4;
    const int heatCount = (fs.heatArea == 8) ? 8 : 4;

    bool energyPhase = (phase == LegacyCombined || phase == EnergyOnly);
    bool heatPhase = (phase == LegacyCombined || phase == HeatOnly);
    bool damagePhase = (phase == LegacyCombined)
            || (phase == EnergyOnly && ver.rodDamageInEnergyPass)
            || (phase == HeatOnly && !ver.rodDamageInEnergyPass);

    auto computeHeat = [&](int pulses) -> int {
        long long tri = triangular(pulses);
        double h = (double)tri * 4.0 * fs.heatModifier;
        int heat = (int)h;
        if (fs.moxStyle && fluidMode && ver.supportsFluid && maxHeat > 0 &&
            (double)hullHeat / (double)maxHeat > 0.5) {
            heat *= 2;
        }
        return heat;
    };

    if (phase == LegacyCombined) {
        for (int it = 0; it < rods; ++it) {
            int pulses = base;
            if (energyPhase) {
                double selfVal = fuelPulseValue(*cp);
                tickOutput += selfVal * (double)base;
            }
            for (int r = 0; r < pulseRate; ++r) {
                for (int a = 0; a < pulseCount; ++a) {
                    int nx = x + pulseOff[a][0];
                    int ny = y + pulseOff[a][1];
                    if (acceptPulse(nx, ny, x, y, LegacyCombined)) pulses += connPulses;
                }
            }
            if (heatPhase) {
                int heat = computeHeat(pulses);
                tickGenerated += heat;
                distributeHeat(x, y, heat, heatOff, heatCount);
            }
        }
    } else {
        if (energyPhase) {
            for (int it = 0; it < rods; ++it) {
                tickOutput += fuelPulseValue(*cp) * (double)base;
                for (int r = 0; r < pulseRate; ++r) {
                    for (int a = 0; a < pulseCount; ++a) {
                        int nx = x + pulseOff[a][0];
                        int ny = y + pulseOff[a][1];
                        acceptPulse(nx, ny, x, y, EnergyOnly);
                    }
                }
            }
        }
        if (heatPhase) {
            for (int it = 0; it < rods; ++it) {
                int pulses = base;
                for (int r = 0; r < pulseRate; ++r) {
                    for (int a = 0; a < pulseCount; ++a) {
                        int nx = x + pulseOff[a][0];
                        int ny = y + pulseOff[a][1];
                        if (acceptPulse(nx, ny, x, y, HeatOnly)) pulses += connPulses;
                    }
                }
                int heat = computeHeat(pulses);
                tickGenerated += heat;
                distributeHeat(x, y, heat, heatOff, heatCount);
            }
        }
    }

    if (damagePhase) {
        Cell *c = cellAt(x, y);
        if (!c) return;
        int dur = fs.durability;
        if (dur <= 0 || dur >= 0x70000000) return;
        bool replace = false;
        if (ver.family == Family::Classic1192) {
            if (c->damage >= dur) replace = true;
            else c->damage += 1;
        } else {
            if (c->damage >= dur - 1) replace = true;
            else c->damage += 1;
        }
        if (replace) destroyCell(x, y);
    }
}

void ReactorSim::processVent(int x, int y, Phase phase)
{
    bool heatPhase = (phase == LegacyCombined || phase == HeatOnly);
    if (!heatPhase) return;
    Cell *cp = cellAt(x, y);
    if (!cp || !cp->spec || cp->spec->cat != CompCategory::Vent) return;
    const ComponentSpec spec = *cp->spec; // copy; cell may be destroyed during processing
    const int selfVent = effectiveSelfVent(spec, ver);
    const int reactorVent = effectiveReactorVent(spec, ver);

    if (steamMode && ver.classicSteam) {
        if (spec.electricVent) return; // electric vents are rejected by steam reactors
        if (spec.steamVent) {
            // Steam vent: drain hull like a heat vent, then boil water with its stored heat.
            if (reactorVent > 0) {
                int drain = std::min(hullHeat, reactorVent);
                if (drain > 0) {
                    int rheat = hullHeat - drain;
                    if (alterHeat(x, y, drain) > 0) return;
                    hullHeat = rheat;
                }
            }
            Cell *sc = cellAt(x, y);
            if (!sc) return;
            int heat = sc->heat;
            if (heat < 100) return;
            int cap = effectiveCapacity(spec, ver);
            double heatLevel = (double)heat / (double)std::max(1, cap - 100);
            double mult = ver.steamReactorMultiplier > 0.0 ? ver.steamReactorMultiplier : 1.0;
            double lvl = (double)selfVent * heatLevel / 40.0 * mult;
            if (lvl <= 0.0) return;
            int steam = (int)(160.0 * lvl);
            if (steam <= 0) return;
            tickSteam += steam;
            tickOutput += (double)steam / 3.2;
            double consume = (double)steam / 160.0;
            // The vent consumes consume*40/mult heat, accumulated as a double
            // heatStorage exactly like ReactorHeatVentItem.
            double hs = sc->aux + consume * 40.0 / mult;
            int removeInt = (int)hs;
            int oldHeat = sc->heat;
            int removed = std::min(oldHeat, removeInt);
            sc->heat = oldHeat - removed;
            sc->aux = hs - (double)removed;
            return;
        }
        // normal heat vent falls through
    }

    if (spec.electricVent) {
        bool prod = producing;
        int rd = prod ? reactorVent : reactorVent / 2;
        if (rd > 0) {
            int drain = std::min(hullHeat, rd);
            if (drain > 0) {
                int rheat = hullHeat - drain;
                if (alterHeat(x, y, drain) > 0) return;
                hullHeat = rheat;
            }
        }
        if (prod) tickOutput -= (double)selfVent * 0.005;
        int sv = prod ? selfVent : selfVent / 2;
        if (sv > 0) alterHeat(x, y, -sv);
        return;
    }

    if (reactorVent > 0) {
        int drain = std::min(hullHeat, reactorVent);
        if (drain > 0) {
            int rheat = hullHeat - drain;
            if (alterHeat(x, y, drain) > 0) return;
            hullHeat = rheat;
        }
    }
    int self = alterHeat(x, y, -selfVent);
    if (ver.family == Family::Experimental && self <= 0) {
        emitHeatBuffer += self + selfVent;
    }
}

void ReactorSim::processComponentVent(int x, int y, Phase phase)
{
    bool heatPhase = (phase == LegacyCombined || phase == HeatOnly);
    if (!heatPhase) return;
    Cell *cp = cellAt(x, y);
    if (!cp || !cp->spec || cp->spec->cat != CompCategory::ComponentVent) return;
    int side = cp->spec->sideVent;
    static const int off[4][2] = {{-1,0},{1,0},{0,-1},{0,1}};
    for (int i = 0; i < 4; ++i) {
        int nx = x + off[i][0];
        int ny = y + off[i][1];
        Cell *n = cellAt(nx, ny);
        if (!n || !canStoreHeat(*n)) continue;
        int ret = alterHeat(nx, ny, -side);
        if (ver.family == Family::Experimental && ret <= 0) {
            emitHeatBuffer += ret + side;
        }
    }
}

void ReactorSim::processHeatingCell(int x, int y)
{
    Cell *cp = cellAt(x, y);
    if (!cp || !cp->spec || cp->spec->cat != CompCategory::HeatingCell) return;
    if (!componentActive(*cp->spec, ver, fluidMode)) return;
    if (steamMode && ver.classicSteam) return; // rejected in Classic steam reactors

    int stack = cp->stackSize > 0 ? cp->stackSize : 1;
    int want = 1000 * stack;
    if (hullHeat >= want) return;

    // Classic Era B/C (1.10.2+) adds heat directly to the hull instead of
    // pushing it into adjacent components.
    bool heatHull = (ver.family == Family::Classic1192)
            || (ver.family == Family::Classic && ver.enrichedVersion >= 2);
    if (heatHull) {
        hullHeat += stack;
        return;
    }

    static const int off[4][2] = {{1,0},{-1,0},{0,1},{0,-1}};
    for (int i = 0; i < 4; ++i) {
        int nx = x + off[i][0];
        int ny = y + off[i][1];
        Cell *n = cellAt(nx, ny);
        if (!n || !canStoreHeat(*n)) continue;
        int add = stack; // heatPer = 1
        int curr = currentHeatForExchange(*n);
        if (add > want - curr) add = want - curr;
        if (add > 0) alterHeat(nx, ny, add);
    }
}

void ReactorSim::processExchanger(int x, int y, Phase phase)
{
    bool heatPhase = (phase == LegacyCombined || phase == HeatOnly);
    if (!heatPhase) return;
    Cell *cp = cellAt(x, y);
    if (!cp || !cp->spec) return;
    if (cp->spec->cat != CompCategory::Exchanger && cp->spec->cat != CompCategory::HeatPump) return;
    const ComponentSpec &spec = *cp->spec;
    if (ver.family == Family::Classic1192) {
        if (spec.cat == CompCategory::HeatPump) {
            processHeatPump(x, y);
            return;
        }
        if (spec.key.find("balancer") != std::string::npos) {
            processBalancer(x, y);
            return;
        }
    }
    const bool expAlg = (ver.family == Family::Experimental);
    int myHeat = 0;
    static const int off[4][2] = {{-1,0},{1,0},{0,-1},{0,1}};

    if (!expAlg) {
        // Legacy / Classic average-fill algorithm
        int selfMax = maxHeatOf(*cp);
        double med = selfMax > 0 ? (double)currentHeatForExchange(*cp) / (double)selfMax : 0.0;
        int c = 1;
        if (spec.switchReactor > 0) {
            ++c;
            med += (double)hullHeat / (double)std::max(1, maxHeat);
        }
        int acceptorIdx[4];
        int acceptorCount = 0;
        if (spec.switchSide > 0) {
            for (int i = 0; i < 4; ++i) {
                int nx = x + off[i][0];
                int ny = y + off[i][1];
                Cell *n = cellAt(nx, ny);
                if (!n || !canStoreHeat(*n)) continue;
                int nMax = maxHeatOf(*n);
                if (nMax <= 0) continue;
                acceptorIdx[acceptorCount++] = idx(nx, ny);
                med += (double)currentHeatForExchange(*n) / (double)nMax;
            }
        }
        med /= (double)(c + acceptorCount);

        if (spec.switchSide > 0) {
            for (int i = 0; i < acceptorCount; ++i) {
                int ai = acceptorIdx[i];
                int ax = ai % 9;
                int ay = ai / 9;
                Cell *n = cellAt(ax, ay);
                if (!n) continue;
                int nMax = maxHeatOf(*n);
                int nCur = currentHeatForExchange(*n);
                int add = (int)(med * (double)nMax) - nCur;
                if (add > spec.switchSide) add = spec.switchSide;
                if (add < -spec.switchSide) add = -spec.switchSide;
                myHeat -= add;
                int ret = alterHeatCell(*n, ax, ay, add);
                myHeat += ret;
            }
        }
        if (spec.switchReactor > 0) {
            int add = (int)(med * (double)maxHeat) - hullHeat;
            if (add > spec.switchReactor) add = spec.switchReactor;
            if (add < -spec.switchReactor) add = -spec.switchReactor;
            myHeat -= add;
            hullHeat += add;
        }
        alterHeat(x, y, myHeat);
        return;
    }

    // Experimental exchanger algorithm
    if (spec.switchSide > 0) {
        for (int i = 0; i < 4; ++i) {
            int nx = x + off[i][0];
            int ny = y + off[i][1];
            Cell *n = cellAt(nx, ny);
            if (!n || !canStoreHeat(*n)) continue;
            Cell *sc = cellAt(x, y);
            if (!sc) break;
            int selfMax = maxHeatOf(*sc);
            if (selfMax <= 0) break;
            double mymed = (double)currentHeatForExchange(*sc) * 100.0 / (double)selfMax;
            int nMax = maxHeatOf(*n);
            if (nMax <= 0) continue;
            double nmed = (double)currentHeatForExchange(*n) * 100.0 / (double)nMax;
            int add = (int)((double)nMax / 100.0 * (nmed + mymed / 2.0));
            if (add > spec.switchSide) add = spec.switchSide;
            double sum = nmed + mymed / 2.0;
            if (sum < 1.0) add = spec.switchSide / 2;
            if (sum < 0.75) add = spec.switchSide / 4;
            if (sum < 0.5) add = spec.switchSide / 8;
            if (sum < 0.25) add = 1;
            double rn = round1(nmed);
            double rm = round1(mymed);
            if (rn > rm) add = -add;
            else if (rn == rm) add = 0;
            myHeat -= add;
            int ret = alterHeatCell(*n, nx, ny, add);
            myHeat += ret;
        }
    }
    if (spec.switchReactor > 0) {
        Cell *sc = cellAt(x, y);
        if (sc) {
            int selfMax = maxHeatOf(*sc);
            if (selfMax > 0) {
                double mymed = (double)currentHeatForExchange(*sc) * 100.0 / (double)selfMax;
                double rmed = (double)hullHeat * 100.0 / (double)std::max(1, maxHeat);
                int add = (int)std::floor((double)maxHeat / 100.0 * (rmed + mymed / 2.0) + 0.5);
                if (add > spec.switchReactor) add = spec.switchReactor;
                double sum = rmed + mymed / 2.0;
                // Note: the threshold steps intentionally use switchSide, matching IC2.
                if (sum < 1.0) add = spec.switchSide / 2;
                if (sum < 0.75) add = spec.switchSide / 4;
                if (sum < 0.5) add = spec.switchSide / 8;
                if (sum < 0.25) add = 1;
                double rr = round1(rmed);
                double rm = round1(mymed);
                if (rr > rm) add = -add;
                else if (rr == rm) add = 0;
                myHeat -= add;
                hullHeat += add;
            }
        }
    }
    alterHeat(x, y, myHeat);
}

void ReactorSim::processBalancer(int x, int y)
{
    Cell *cp = cellAt(x, y);
    if (!cp || !cp->spec || cp->spec->cat != CompCategory::Exchanger) return;
    const ComponentSpec &spec = *cp->spec;
    static const int off[4][2] = {{-1,0},{1,0},{0,-1},{0,1}};

    int insertIdx[4], extractIdx[4];
    double insertAvg[4], extractAvg[4];
    int nInsert = 0, nExtract = 0;
    for (int i = 0; i < 4; ++i) {
        int nx = x + off[i][0];
        int ny = y + off[i][1];
        Cell *n = cellAt(nx, ny);
        if (!n || !canStoreHeat(*n)) continue;
        int nMax = maxHeatOf(*n);
        if (nMax <= 0) continue;
        double avg = (double)currentHeatForExchange(*n) / (double)nMax;
        if (avg <= 0.25) {
            insertIdx[nInsert] = idx(nx, ny);
            insertAvg[nInsert] = avg;
            ++nInsert;
        } else if (avg >= 0.75) {
            extractIdx[nExtract] = idx(nx, ny);
            extractAvg[nExtract] = avg;
            ++nExtract;
        }
    }

    int myHeat = 0;
    auto processStep = [&](bool absorb, const int *idxs, const double *avgs, int count) {
        Cell *sc = cellAt(x, y);
        if (!sc) return;
        int selfMax = maxHeatOf(*sc);
        if (selfMax <= 0) return;
        int side = spec.switchSide;
        int react = spec.switchReactor;
        double med = (double)currentHeatForExchange(*sc) / (double)selfMax;
        int c = 1;
        bool didReactor = false;
        if (react > 0) {
            double avg = (double)hullHeat / (double)std::max(1, maxHeat);
            if (absorb ? (avg >= 0.75) : (avg <= 0.25)) {
                ++c;
                med += avg;
                didReactor = true;
            }
        }
        if (side > 0) {
            for (int i = 0; i < count; ++i) med += avgs[i];
        }
        med /= (double)(c + count);

        if (side > 0) {
            for (int i = 0; i < count; ++i) {
                int ai = idxs[i];
                int ax = ai % 9;
                int ay = ai / 9;
                Cell *n = cellAt(ax, ay);
                if (!n) continue;
                int nMax = maxHeatOf(*n);
                if (nMax <= 0) continue;
                int nCur = currentHeatForExchange(*n);
                int add = (int)(med * (double)nMax) - nCur;
                if (add > side) add = side;
                if (add < -side) add = -side;
                myHeat -= add;
                int ret = alterHeatCell(*n, ax, ay, add);
                myHeat += ret;
            }
        }
        if (react > 0 && didReactor) {
            int add = (int)(med * (double)maxHeat) - hullHeat;
            if (add > react) add = react;
            if (add < -react) add = -react;
            myHeat -= add;
            hullHeat += add;
        }
    };

    processStep(false, insertIdx, insertAvg, nInsert);
    processStep(true, extractIdx, extractAvg, nExtract);
    alterHeat(x, y, myHeat);
}

void ReactorSim::processHeatPump(int x, int y)
{
    Cell *cp = cellAt(x, y);
    if (!cp || !cp->spec) return;
    const int dirs = cp->pumpDirs;
    if (dirs == 0 || dirs == 15) return;
    const int transferRate = 72;

    int sendIdx[4], pullIdx[4];
    int nSend = 0, nPull = 0;
    int heatToSend = 0;

    auto checkSide = [&](int px, int py, bool provide) -> int {
        Cell *n = cellAt(px, py);
        if (!n || !canStoreHeat(*n)) return 0;
        if (provide) {
            int heat = std::min(currentHeatForExchange(*n), transferRate);
            if (heat > 0) pullIdx[nPull++] = idx(px, py);
            return heat;
        }
        sendIdx[nSend++] = idx(px, py);
        return 0;
    };

    heatToSend += checkSide(x, y - 1, (dirs & 1) != 0);
    heatToSend += checkSide(x, y + 1, (dirs & 2) != 0);
    heatToSend += checkSide(x - 1, y, (dirs & 4) != 0);
    heatToSend += checkSide(x + 1, y, (dirs & 8) != 0);
    if (nPull == 0 || nSend == 0 || heatToSend <= 0) return;

    int toAdd = heatToSend / nSend;
    heatToSend = 0;
    for (int i = 0; i < nSend; ++i) {
        int ai = sendIdx[i];
        int ax = ai % 9, ay = ai / 9;
        Cell *n = cellAt(ax, ay);
        if (!n) continue;
        int ret = alterHeatCell(*n, ax, ay, toAdd);
        heatToSend += toAdd - ret;
    }

    toAdd = heatToSend / nPull;
    for (int i = 0; i < nPull; ++i) {
        int ai = pullIdx[i];
        int ax = ai % 9, ay = ai / 9;
        Cell *n = cellAt(ax, ay);
        if (!n) continue;
        int ret = alterHeatCell(*n, ax, ay, -toAdd);
        heatToSend -= toAdd - ret;
    }

    if (heatToSend > 0) {
        for (int i = 0; heatToSend > 0 && i < 8 && nPull > 0; ++i) {
            int ai = pullIdx[i % nPull];
            int ax = ai % 9, ay = ai / 9;
            Cell *n = cellAt(ax, ay);
            if (!n) continue;
            int ret = alterHeatCell(*n, ax, ay, -1);
            heatToSend -= 1 - ret;
        }
    }
}

void ReactorSim::processCell(int x, int y, Phase phase)
{
    Cell *cp = cellAt(x, y);
    if (!cp || !cp->spec) return;
    bool heatPhase = (phase == LegacyCombined || phase == HeatOnly);
    switch (cp->spec->cat) {
    case CompCategory::Fuel:
        processFuel(x, y, phase);
        break;
    case CompCategory::Vent:
        processVent(x, y, phase);
        break;
    case CompCategory::ComponentVent:
        processComponentVent(x, y, phase);
        break;
    case CompCategory::Exchanger:
    case CompCategory::HeatPump:
        processExchanger(x, y, phase);
        break;
    case CompCategory::Plating:
        if (heatPhase) {
            const ComponentSpec &spec = *cp->spec;
            maxHeat += spec.maxHeatAdd;
            hem *= spec.hemMod;
        }
        break;
    case CompCategory::HeatingCell:
        if (heatPhase) processHeatingCell(x, y);
        break;
    case CompCategory::Reflector:
    case CompCategory::Coolant:
    case CompCategory::Condensator:
    case CompCategory::DepletedIsotope:
    case CompCategory::Lithium:
        // Passive components; pulses and heat exchanges are driven by neighbours.
        break;
    default:
        break;
    }
}

void ReactorSim::step()
{
    tickOutput = 0.0;
    tickEu = 0.0;
    tickGenerated = 0;
    emitHeatBuffer = 0;
    tickHotCoolant = 0.0;
    tickHu = 0.0;
    tickSteam = 0.0;
    tickBreedPulses = 0;
    tickBreedProgress = 0.0;
    tickBreedCycles = 0;
    maxHeat = 10000;
    hem = 1.0;

    if (!ver.twoPass) {
        for (int y = 0; y < 6; ++y)
            for (int x = 0; x < width; ++x)
                processCell(x, y, LegacyCombined);
    } else if (ver.heatPassFirst) {
        for (int y = 0; y < 6; ++y)
            for (int x = 0; x < width; ++x)
                processCell(x, y, HeatOnly);
        for (int y = 0; y < 6; ++y)
            for (int x = 0; x < width; ++x)
                processCell(x, y, EnergyOnly);
    } else {
        for (int y = 0; y < 6; ++y)
            for (int x = 0; x < width; ++x)
                processCell(x, y, EnergyOnly);
        for (int y = 0; y < 6; ++y)
            for (int x = 0; x < width; ++x)
                processCell(x, y, HeatOnly);
    }

    if (fluidMode && ver.family == Family::Experimental && ver.supportsFluid) {
        double mod = ver.fluidModifier > 0 ? ver.fluidModifier : 1.0;
        int hu = (int)(mod * (double)emitHeatBuffer);
        int fluidOut = hu / 20;
        int leftover = hu % 20;
        emitHeatBuffer = (int)((double)leftover / mod);
        hullHeat += emitHeatBuffer;
        tickHotCoolant += fluidOut;
        tickHu += hu;
        tickEu = 0.0;
    } else if (fluidMode && ver.legacySteam) {
        tickSteam += std::floor(tickOutput * ver.euMultiplier * 3.2);
        tickEu = 0.0;
    } else if (fluidMode && ver.classicSteam) {
        // Classic steam reactors output steam only; there is no EU output block.
        tickEu = 0.0;
    } else {
        tickEu = tickOutput * ver.euMultiplier;
    }

    if (hullHeat < 0) hullHeat = 0;

    if (hullHeat >= 4000 && maxHeat > 0 && (double)hullHeat / (double)maxHeat >= 1.0) {
        meltdown = true;
        meltdownTick = ticks + 1;
    }
    ++ticks;
}

ReactorSim::Snapshot ReactorSim::snapshot() const
{
    Snapshot s;
    s.hull = hullHeat;
    for (int i = 0; i < 54; ++i) {
        s.heat[i] = grid[i].heat;
        s.damage[i] = grid[i].damage;
        s.alive[i] = grid[i].alive ? 1 : 0;
    }
    return s;
}

double ReactorSim::explosionPowerForLayout(const Layout& layout) const
{
    double boomPower = 10.0;
    double boomMod = 1.0;
    double platingHem = 1.0;
    int w = clampInt(layout.chambers, 0, 6) + 3;
    for (int y = 0; y < 6; ++y) {
        for (int x = 0; x < w; ++x) {
            const ComponentSpec *spec = componentById(layout.at(x, y).compId);
            if (!spec) continue;
            if (!componentActive(*spec, ver, fluidMode)) continue;
            double f = 0.0;
            if (spec->cat == CompCategory::Fuel) {
                FuelStats fs = fuelStatsFor(*spec, ver);
                f = fs.explosionPerRod * (double)std::max(1, spec->rods);
            } else if (spec->cat == CompCategory::Reflector) {
                f = -1.0;
            } else if (spec->cat == CompCategory::Plating) {
                platingHem *= spec->hemMod;
                f = (spec->explosionMod > 0.0 && spec->explosionMod < 1.0) ? spec->explosionMod : 0.0;
            } else if (spec->cat == CompCategory::HeatingCell) {
                int stack = layout.at(x, y).stackSize > 0 ? layout.at(x, y).stackSize : 1;
                stack = clampInt(stack, 1, 64);
                f = stack / 10.0;
            }
            if (f > 0.0 && f < 1.0) boomMod *= f;
            else boomPower += f;
        }
    }
    boomPower *= platingHem * boomMod;
    if (boomPower < 0.0) boomPower = 0.0;
    if (boomPower > 45.0) boomPower = 45.0;
    return boomPower;
}

SimStats ReactorSim::buildStats(const Layout& layout, int horizon, int window,
                                bool collectCells, const Snapshot *startSnap,
                                const Snapshot *endSnap, int windowTicks,
                                double sumEu, double sumOutput, double sumGenerated,
                                double sumHu, double sumHuRaw, double sumSteam,
                                double sumBreedPulses, double sumBreedProgress,
                                double sumBreedCycles,
                                int hullStart, int hullMax, int simulated) const
{
    (void)horizon;
    (void)window;
    SimStats st;
    st.valid = true;
    st.meltdown = meltdown;
    st.meltdownTick = meltdown ? (meltdownTick > 0 ? meltdownTick : simulated) : -1;
    st.ticksSimulated = simulated;
    st.fluidMode = fluidMode;
    st.steamMode = steamMode;
    st.hullHeatStart = hullStart;
    st.hullHeatEnd = hullHeat;
    st.hullHeatMax = hullMax;
    st.hullCapacity = maxHeat > 0 ? maxHeat : 10000;
    st.maxHullPct = st.hullCapacity > 0 ? (double)hullMax * 100.0 / st.hullCapacity : 0.0;
    st.initialHullHeat = hullStart;

    int wt = windowTicks > 0 ? windowTicks : 1;
    st.euPerTick = sumEu / (double)wt;
    st.outputUnitsPerTick = sumOutput / (double)wt;
    st.heatGeneratedPerTick = sumGenerated / (double)wt;
    st.hotCoolantPerTick = sumHu / (double)wt;
    st.steamPerTick = sumSteam / (double)wt;
    st.huPerTick = sumHuRaw / (double)wt;
    st.breedingPulsesPerTick = sumBreedPulses / (double)wt;
    st.breedingProgressPerTick = sumBreedProgress / (double)wt;
    st.breedingCyclesPerTick = sumBreedCycles / (double)wt;
    st.breedingCells = 0;
    st.productiveBreedingCells = 0;
    for (int y = 0; y < 6; ++y) {
        for (int x = 0; x < width; ++x) {
            const Cell &bc = grid[idx(x, y)];
            if (!bc.alive || !bc.spec) continue;
            if (bc.spec->cat == CompCategory::DepletedIsotope || bc.spec->cat == CompCategory::Lithium) {
                ++st.breedingCells;
                if (bc.breedPulses > 0) ++st.productiveBreedingCells;
            }
        }
    }

    if (startSnap && endSnap) {
        st.hullHeatDelta = (double)endSnap->hull - (double)startSnap->hull;
        st.hullHeatRate = st.hullHeatDelta / (double)wt;
    }

    st.stableHull = !meltdown && st.hullHeatRate <= 0.05 && st.hullHeatEnd <= st.hullCapacity;
    st.stableComponents = true;
    st.componentBroken = firstBreakRecorded;
    st.firstBreakTick = firstBreakRecorded ? firstBreakTick : -1;
    st.firstBreakName = firstBreakName;
    st.firstBreakX = firstBreakX;
    st.firstBreakY = firstBreakY;

    st.fuelItems = layout.fuelItemCount();
    st.fuelElements = layout.fuelElementCount();
    st.fuelLifeTicks = 1e18;
    st.componentLifeTicks = 1e18;
    st.componentMaxFill = 0.0;
    st.componentMaxRate = 0.0;

    for (int y = 0; y < 6; ++y) {
        for (int x = 0; x < width; ++x) {
            int i = idx(x, y);
            const Cell &c = grid[i];
            if (!c.alive || !c.spec) continue;

            double hRate = 0.0;
            double dRate = 0.0;
            if (startSnap && endSnap && startSnap->alive[i]) {
                hRate = (double)(endSnap->heat[i] - startSnap->heat[i]) / (double)wt;
                dRate = (double)(endSnap->damage[i] - startSnap->damage[i]) / (double)wt;
            }

            int stored = 0;
            int cap = 0;
            bool wearCell = false;
            int maxDamage = 0;
            if (c.spec->cat == CompCategory::Coolant ||
                c.spec->cat == CompCategory::Vent ||
                c.spec->cat == CompCategory::Exchanger) {
                stored = c.heat;
                cap = effectiveCapacity(*c.spec, ver);
                if (cap > 0) st.componentMaxFill = std::max(st.componentMaxFill, (double)c.peakHeat / (double)cap);
            } else if (c.spec->cat == CompCategory::Condensator) {
                stored = c.damage;
                cap = effectiveCapacity(*c.spec, ver);
                if (cap > 0) st.componentMaxFill = std::max(st.componentMaxFill, (double)c.peakDamage / (double)cap);
            } else if (c.spec->cat == CompCategory::Fuel) {
                FuelStats fs = fuelStatsFor(*c.spec, ver);
                wearCell = true;
                maxDamage = fs.durability;
            } else if (c.spec->cat == CompCategory::Reflector) {
                wearCell = true;
                maxDamage = effectiveReflectorLife(*c.spec, ver); // 0 = infinite
            } else if (c.spec->cat == CompCategory::DepletedIsotope) {
                wearCell = true;
                maxDamage = effectiveDepletedLife(*c.spec, ver);
            } else if (c.spec->cat == CompCategory::Lithium) {
                wearCell = true;
                maxDamage = 10000;
            }

            double life = -1.0;
            if (c.spec->cat == CompCategory::Fuel) {
                double rate = dRate > 0.001 ? dRate : 1.0;
                int remaining = maxDamage > 0 ? std::max(0, maxDamage - c.damage) : 0;
                life = remaining > 0 ? (double)remaining / rate : 0.0;
                if (life < st.fuelLifeTicks) st.fuelLifeTicks = life;
            } else if (c.spec->cat == CompCategory::Reflector) {
                if (maxDamage > 0) {
                    if (dRate > 0.001) {
                        int remaining = std::max(0, maxDamage - c.damage);
                        life = (double)remaining / dRate;
                    } else {
                        life = -1.0; // not being pulsed
                    }
                } else {
                    life = -1.0; // Exp iridium is infinite
                }
            } else if (c.spec->cat == CompCategory::DepletedIsotope) {
                if (recycleBreeding) {
                    life = -1.0; // recycled on completion; never breaks
                } else {
                    int dmode = effectiveDepletedMode(*c.spec, ver);
                    if (dmode == 1 || dmode == 3) {
                        if (dRate < -0.001) life = (double)std::max(0, c.damage) / (-dRate);
                        else life = -1.0;
                    } else {
                        if (dRate > 0.001) life = (double)std::max(0, maxDamage - c.damage) / dRate;
                        else life = -1.0;
                    }
                }
            } else if (c.spec->cat == CompCategory::Lithium) {
                if (recycleBreeding) {
                    life = -1.0;
                } else {
                    if (dRate > 0.001) life = (double)std::max(0, maxDamage - c.damage) / dRate;
                    else life = -1.0;
                }
            } else if (cap > 0) {
                double rate = (c.spec->cat == CompCategory::Condensator) ? dRate : hRate;
                if (rate > 0.001) {
                    life = (double)std::max(0, cap - stored) / rate;
                } else {
                    life = -1.0;
                }
            }

            if (c.spec->cat != CompCategory::Fuel) {
                if (life >= 0.0 && life < st.componentLifeTicks) {
                    st.componentLifeTicks = life;
                    st.componentLifeName = c.spec->name;
                }
                double compStoredRate = hRate;
                if (c.spec->cat == CompCategory::Condensator) {
                    compStoredRate = dRate;
                }
                if (cap > 0) {
                    if (compStoredRate > st.componentMaxRate) st.componentMaxRate = compStoredRate;
                    if (compStoredRate > 0.05) st.stableComponents = false;
                }
            }

            if (c.spec->cat == CompCategory::Fuel) {
                if (dRate > 0.05) { /* normal wear */ }
            }

            if (collectCells) {
                CellReport r;
                r.x = x; r.y = y;
                r.compId = c.compId;
                r.key = c.spec->key;
                r.name = c.spec->name;
                r.shortName = c.spec->shortName;
                r.color = c.spec->color;
                r.category = categoryName(c.spec->cat);
                r.stackSize = c.stackSize;
                r.heat = stored;
                r.maxHeat = cap;
                r.damage = c.damage;
                r.maxDamage = maxDamage;
                r.heatRate = hRate;
                r.damageRate = dRate;
                r.lifetimeTicks = life;
                r.wearCell = wearCell;
                r.breedPulses = c.breedPulses;
                st.cells.push_back(r);
            }
        }
    }

    if (firstBreakRecorded) {
        st.stableComponents = false;
    }
    st.stable = !meltdown && st.stableHull && st.stableComponents;
    double primaryRate = st.euPerTick;
    if (primaryRate <= 0.0001) {
        if (st.hotCoolantPerTick > 0.0001) primaryRate = st.hotCoolantPerTick;
        else if (st.steamPerTick > 0.0001) primaryRate = st.steamPerTick;
    }
    if (st.componentLifeTicks < 1e17) {
        double cycle = std::min(st.fuelLifeTicks, st.componentLifeTicks);
        st.totalEuPerFuelCycle = primaryRate * cycle;
    } else if (st.fuelLifeTicks < 1e17) {
        st.totalEuPerFuelCycle = primaryRate * st.fuelLifeTicks;
    } else {
        st.totalEuPerFuelCycle = 0.0;
    }
    st.efficiency = primaryRate / (double)std::max(1, st.fuelElements);
    st.explosionPower = explosionPowerForLayout(layout);
    return st;
}

SimStats ReactorSim::run(int horizonTicks, bool collectCells, int window)
{
    if (horizonTicks < 1) horizonTicks = 1;
    if (window < 1) window = 1;
    if (window > horizonTicks) window = horizonTicks;

    Snapshot initial = snapshot();
    Snapshot startSnap = initial;
    bool haveStart = false;
    int warm = horizonTicks - window;
    int hullStart = hullHeat;
    int hullMax = hullHeat;
    int simulated = 0;

    double totEu = 0.0, totOutput = 0.0, totGen = 0.0, totHu = 0.0, totHuRaw = 0.0, totSteam = 0.0;
    double totBreedPulses = 0.0, totBreedProgress = 0.0, totBreedCycles = 0.0;
    double winEu = 0.0, winOutput = 0.0, winGen = 0.0, winHu = 0.0, winHuRaw = 0.0, winSteam = 0.0;
    double winBreedPulses = 0.0, winBreedProgress = 0.0, winBreedCycles = 0.0;
    int winTicks = 0;

    for (int t = 0; t < horizonTicks; ++t) {
        if (t == warm) {
            startSnap = snapshot();
            haveStart = true;
        }
        step();
        simulated++;
        if (hullHeat > hullMax) hullMax = hullHeat;
        totEu += tickEu;
        totOutput += tickOutput;
        totGen += (double)tickGenerated;
        totHu += tickHotCoolant;
        totHuRaw += tickHu;
        totSteam += tickSteam;
        totBreedPulses += (double)tickBreedPulses;
        totBreedProgress += tickBreedProgress;
        totBreedCycles += (double)tickBreedCycles;
        if (t >= warm) {
            winEu += tickEu;
            winOutput += tickOutput;
            winGen += (double)tickGenerated;
            winHu += tickHotCoolant;
            winHuRaw += tickHu;
            winSteam += tickSteam;
            winBreedPulses += (double)tickBreedPulses;
            winBreedProgress += tickBreedProgress;
            winBreedCycles += (double)tickBreedCycles;
            winTicks++;
        }
        if (meltdown) break;
    }

    if (!haveStart) {
        startSnap = initial;
        winEu = totEu; winOutput = totOutput; winGen = totGen;
        winHu = totHu; winHuRaw = totHuRaw; winSteam = totSteam;
        winBreedPulses = totBreedPulses; winBreedProgress = totBreedProgress;
        winBreedCycles = totBreedCycles;
        winTicks = simulated;
    }
    if (winTicks <= 0) winTicks = 1;
    Snapshot endSnap = snapshot();

    return buildStats(layout, horizonTicks, window, collectCells,
                      &startSnap, &endSnap, winTicks,
                      winEu, winOutput, winGen, winHu, winHuRaw, winSteam,
                      winBreedPulses, winBreedProgress, winBreedCycles,
                      hullStart, hullMax, simulated);
}

SimStats simulateLayout(const Layout& layout, const VersionProfile& ver,
                        int horizonTicks, bool collectCells,
                        bool fluidMode, int initialHullOverride,
                        bool recycleBreeding)
{
    ReactorSim sim(layout, ver, fluidMode, true, initialHullOverride, recycleBreeding);
    return sim.run(horizonTicks, collectCells, 100);
}

} // namespace ic2
