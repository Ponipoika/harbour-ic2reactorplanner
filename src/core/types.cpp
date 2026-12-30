#include "types.h"

#include <algorithm>

namespace ic2 {

static std::vector<VersionProfile> buildVersions()
{
    std::vector<VersionProfile> v;

    auto base = [](int idx, const char *key, const char *name, const char *shortName,
                   const char *familyName, Family fam) {
        VersionProfile p;
        p.index = idx;
        p.key = key;
        p.name = name;
        p.shortName = shortName;
        p.familyName = familyName;
        p.family = fam;
        return p;
    };

    // 0: Legacy 1.4.7 / 1.5.1 / 1.5.2 are behaviourally identical for vanilla
    // reactors (only API and float-vs-short output changed; steam is gated in 1.5.x).
    {
        VersionProfile p = base(v.size(), "legacy_1_4_1_5", "IC2 Legacy 1.4.7–1.5.2", "1.4.7–1.5.2", "Legacy", Family::Legacy);
        p.rodLife = 10000;
        p.twoPass = false;
        p.reflectorBounce = false;
        p.reflectorLife = 10000; p.thickReflectorLife = 40000;
        p.supportsFluid = true; p.legacySteam = true;
        p.hasHeatingCell = true;
        p.hasDepletedIsotope = true; p.depletedIsotopeLife = 10000; p.depletedIsotopeMode = 1;
        p.euMultiplier = 5.0;
        v.push_back(p);
    }

    // 1..4: IC2 Experimental (kept separate: fluid modifier, reflector durability,
    // iridium reflector and depleted isotope differ).
    {
        VersionProfile p = base(v.size(), "exp_1_6_4", "IC2 Exp 1.6.4", "1.6.4", "Experimental", Family::Experimental);
        p.rodLife = 20000; p.moxLife = 10000;
        p.twoPass = true; p.reflectorBounce = true;
        p.reflectorLife = 10000; p.thickReflectorLife = 40000;
        p.hasMox = true; p.hasLithium = true;
        p.supportsFluid = false;
        v.push_back(p);
    }
    {
        VersionProfile p = base(v.size(), "exp_1_7_10", "IC2 Exp 1.7.10", "1.7.10", "Experimental", Family::Experimental);
        p.rodLife = 20000; p.moxLife = 10000;
        p.twoPass = true; p.reflectorBounce = true;
        p.reflectorLife = 10000; p.thickReflectorLife = 40000;
        p.hasMox = true; p.hasLithium = true;
        p.supportsFluid = true; p.fluidModifier = 2.0; p.steamReactorMultiplier = 1.0;
        p.tier = 4;
        v.push_back(p);
    }
    {
        VersionProfile p = base(v.size(), "exp_1_10_2", "IC2 Exp 1.10.2", "1.10.2", "Experimental", Family::Experimental);
        p.rodLife = 20000; p.moxLife = 10000;
        p.twoPass = true; p.reflectorBounce = true;
        p.reflectorLife = 30000; p.thickReflectorLife = 120000;
        p.hasIridiumReflector = true;
        p.hasMox = true; p.hasLithium = true;
        p.supportsFluid = true; p.fluidModifier = 40.0;
        p.tier = 4;
        v.push_back(p);
    }
    {
        VersionProfile p = base(v.size(), "exp_1_12_2", "IC2 Exp 1.12.2", "1.12.2", "Experimental", Family::Experimental);
        p.rodLife = 20000; p.moxLife = 10000;
        p.twoPass = true; p.reflectorBounce = true;
        p.rodDamageInEnergyPass = true;
        p.reflectorLife = 30000; p.thickReflectorLife = 120000;
        p.hasIridiumReflector = true;
        p.hasMox = true; p.hasLithium = true;
        p.hasHeatingCell = false; // Exp removed Heating Cell; it lives in Classic
        p.hasDepletedIsotope = true; p.depletedIsotopeLife = 10000; p.depletedIsotopeMode = 2;
        p.supportsFluid = true; p.fluidModifier = 40.0;
        p.tier = 5;
        v.push_back(p);
    }

    // 5: Classic 1.6.4 build5 (Era A code)
    {
        VersionProfile p = base(v.size(), "classic_1_6_4", "IC2 Classic 1.6.4", "1.6.4", "Classic", Family::Classic);
        p.rodLife = 10000;
        p.twoPass = false;
        p.reflectorLife = 10000; p.thickReflectorLife = 40000;
        p.hasHeatingCell = true;
        p.hasDepletedIsotope = true; p.depletedIsotopeLife = 10000; p.depletedIsotopeMode = 1;
        p.euMultiplier = 5.0; p.steamReactorMultiplier = 1.0;
        v.push_back(p);
    }
    // 6: Classic 1.7.10 (Era A)
    {
        VersionProfile p = base(v.size(), "classic_1_7_10", "IC2 Classic 1.7.10", "1.7.10", "Classic", Family::Classic);
        p.rodLife = 10000;
        p.twoPass = true;
        p.reflectorBounce = false;
        p.reflectorLife = 10000; p.thickReflectorLife = 40000;
        p.hasHeatingCell = true;
        p.hasDepletedIsotope = false;
        p.hasElectricVents = true; p.hasSteamVents = true;
        p.supportsFluid = true; p.classicSteam = true;
        p.enrichedVersion = 1;
        p.hasIridiumReflector = false;
        p.euMultiplier = 5.0; p.steamReactorMultiplier = 1.0;
        p.tier = 4;
        v.push_back(p);
    }
    // 7: Classic 1.10.2 / 1.12.2 are the same Era B code generation.
    {
        VersionProfile p = base(v.size(), "classic_1_10_12", "IC2 Classic 1.10.2–1.12.2", "1.10.2–1.12.2", "Classic", Family::Classic);
        p.rodLife = 10000;
        p.twoPass = true;
        p.reflectorBounce = false;
        p.reflectorLife = 10000; p.thickReflectorLife = 40000;
        p.hasHeatingCell = true;
        p.hasDepletedIsotope = true; p.depletedIsotopeLife = 2500; p.depletedIsotopeMode = 3;
        p.hasElectricVents = true; p.hasSteamVents = true;
        p.supportsFluid = true; p.classicSteam = true;
        p.enrichedVersion = 2;
        p.hasIridiumReflector = true;
        p.euMultiplier = 5.0; p.steamReactorMultiplier = 1.0;
        p.tier = 4;
        v.push_back(p);
    }
    // 8: Classic 1.19.2 (Era C)
    {
        VersionProfile p = base(v.size(), "classic_1_19_2", "IC2 Classic 1.19.2", "1.19.2", "Classic 1.19.2", Family::Classic1192);
        p.rodLife = 10000;
        p.twoPass = true;
        p.heatPassFirst = true;
        p.rodDamageInEnergyPass = true;
        p.reflectorBounce = false;
        p.reflectorLife = 10000; p.thickReflectorLife = 40000;
        p.hasIridiumReflector = true;
        p.hasHeatingCell = true;
        p.hasDepletedIsotope = true; p.depletedIsotopeLife = 2500; p.depletedIsotopeMode = 3;
        p.hasElectricVents = true; p.hasSteamVents = true;
        p.hasBalancers = true; p.hasHeatPump = true; p.hasHeatSpreader = true;
        p.supportsFluid = true; p.classicSteam = true;
        p.enrichedVersion = 3;
        p.euMultiplier = 20.0; p.steamReactorMultiplier = 2.0;
        v.push_back(p);
    }

    return v;
}

const std::vector<VersionProfile>& versions()
{
    static const std::vector<VersionProfile> v = buildVersions();
    return v;
}

const VersionProfile* versionByIndex(int idx)
{
    const auto &v = versions();
    if (idx < 0 || idx >= (int)v.size()) return nullptr;
    return &v[idx];
}

int versionIndexByKey(const std::string& key)
{
    const auto &v = versions();
    for (size_t i = 0; i < v.size(); ++i) {
        if (v[i].key == key) return (int)i;
    }
    if (key == "legacy_1_4_7" || key == "legacy_1_5_1" || key == "legacy_1_5_2")
        return versionIndexByKey("legacy_1_4_1_5");
    if (key == "classic_1_10_2" || key == "classic_1_12_2")
        return versionIndexByKey("classic_1_10_12");
    return -1;
}

const VersionProfile* versionByKey(const std::string& key)
{
    int idx = versionIndexByKey(key);
    return idx >= 0 ? versionByIndex(idx) : nullptr;
}

static std::vector<ComponentSpec> buildComponents()
{
    std::vector<ComponentSpec> c;
    c.push_back(ComponentSpec()); // index 0 = empty

    auto add = [&](const char *key, const char *name, const char *sn, const char *color,
                   CompCategory cat, int expId) -> ComponentSpec& {
        ComponentSpec s;
        s.id = (int)c.size();
        s.key = key;
        s.name = name;
        s.shortName = sn;
        s.color = color;
        s.cat = cat;
        s.expId = expId;
        c.push_back(s);
        return c.back();
    };

    // Uranium fuel rods
    {
        ComponentSpec &s = add("uranium_single", "Uranium Fuel Rod", "U1", "#e05a47", CompCategory::Fuel, 1);
        s.standardUranium = true; s.rods = 1; s.energyPerPulse = 1.0; s.heatModifier = 1.0;
    }
    {
        ComponentSpec &s = add("uranium_dual", "Dual Uranium Fuel Rod", "U2", "#e05a47", CompCategory::Fuel, 2);
        s.standardUranium = true; s.rods = 2; s.energyPerPulse = 1.0; s.heatModifier = 1.0;
    }
    {
        ComponentSpec &s = add("uranium_quad", "Quad Uranium Fuel Rod", "U4", "#e05a47", CompCategory::Fuel, 3);
        s.standardUranium = true; s.rods = 4; s.energyPerPulse = 1.0; s.heatModifier = 1.0;
    }
    // MOX (Experimental)
    {
        ComponentSpec &s = add("mox_single", "MOX Fuel Rod", "M1", "#b05ad9", CompCategory::Fuel, 4);
        s.moxFuel = true; s.rods = 1; s.energyPerPulse = 1.0; s.heatModifier = 1.0;
    }
    {
        ComponentSpec &s = add("mox_dual", "Dual MOX Fuel Rod", "M2", "#b05ad9", CompCategory::Fuel, 5);
        s.moxFuel = true; s.rods = 2; s.energyPerPulse = 1.0; s.heatModifier = 1.0;
    }
    {
        ComponentSpec &s = add("mox_quad", "Quad MOX Fuel Rod", "M4", "#b05ad9", CompCategory::Fuel, 6);
        s.moxFuel = true; s.rods = 4; s.energyPerPulse = 1.0; s.heatModifier = 1.0;
    }

    // Classic enriched fuels
    struct EnrDef { const char *kind; const char *name; const char *prefix; int kindId; };
    const EnrDef enr[] = {
        {"redstone", "Redstone Enriched Uranium", "RS", 1},
        {"blaze", "Blaze Enriched Uranium", "BL", 2},
        {"ender", "Ender Pearl Enriched Uranium", "EP", 3},
        {"netherstar", "Nether Star Enriched Uranium", "NS", 4},
        {"charcoal", "Charcoal Enriched Uranium", "CH", 5}
    };
    for (int e = 0; e < 5; ++e) {
        for (int r = 0; r < 3; ++r) {
            const int rods = r == 0 ? 1 : (r == 1 ? 2 : 4);
            std::string key = std::string(enr[e].kind) + (r == 0 ? "_single" : (r == 1 ? "_dual" : "_quad"));
            std::string name = std::string(enr[e].name) + (r == 0 ? " Cell" : (r == 1 ? " Dual Cell" : " Quad Cell"));
            std::string sn = std::string(enr[e].prefix) + (r == 0 ? "1" : (r == 1 ? "2" : "4"));
            ComponentSpec &s = add(key.c_str(), name.c_str(), sn.c_str(), "#d97b4a", CompCategory::Fuel, 0);
            s.enrichedKind = enr[e].kindId;
            s.rods = rods;
            s.pulseArea = (enr[e].kindId == 3) ? 8 : 4;
            s.plannerOnly = false;
        }
    }

    // Reflectors
    {
        ComponentSpec &s = add("neutron_reflector", "Neutron Reflector", "R", "#5b8fd9", CompCategory::Reflector, 7);
        s.reflectorLife = 10000;
    }
    {
        ComponentSpec &s = add("thick_neutron_reflector", "Thick Neutron Reflector", "TR", "#4a7bc0", CompCategory::Reflector, 8);
        s.reflectorLife = 40000;
    }
    {
        ComponentSpec &s = add("iridium_reflector", "Iridium Neutron Reflector", "IR", "#8fa8d9", CompCategory::Reflector, 35);
        s.isIridium = true;
    }

    // Vents
    {
        ComponentSpec &s = add("heat_vent", "Heat Vent", "V", "#45b36b", CompCategory::Vent, 9);
        s.capacity = 1000; s.selfVent = 6;
    }
    {
        ComponentSpec &s = add("advanced_heat_vent", "Advanced Heat Vent", "AV", "#37a67c", CompCategory::Vent, 10);
        s.capacity = 1000; s.selfVent = 12;
    }
    {
        ComponentSpec &s = add("reactor_heat_vent", "Reactor Heat Vent", "RV", "#2f9c70", CompCategory::Vent, 11);
        s.capacity = 1000; s.selfVent = 5; s.reactorVent = 5;
    }
    {
        ComponentSpec &s = add("component_heat_vent", "Component Heat Vent", "CV", "#57c78a", CompCategory::ComponentVent, 12);
        s.sideVent = 4;
    }
    {
        ComponentSpec &s = add("overclocked_heat_vent", "Overclocked Heat Vent", "OV", "#d9b44a", CompCategory::Vent, 13);
        s.capacity = 1000; s.selfVent = 20; s.reactorVent = 36;
    }

    // Coolant cells
    {
        ComponentSpec &s = add("coolant_10k", "10k Coolant Cell", "10k", "#3fb8c9", CompCategory::Coolant, 14);
        s.capacity = 10000;
    }
    {
        ComponentSpec &s = add("coolant_30k", "30k Coolant Cell", "30k", "#35a8ba", CompCategory::Coolant, 15);
        s.capacity = 30000;
    }
    {
        ComponentSpec &s = add("coolant_60k", "60k Coolant Cell", "60k", "#2b98aa", CompCategory::Coolant, 16);
        s.capacity = 60000;
    }

    // Heat exchangers
    {
        ComponentSpec &s = add("heat_exchanger", "Heat Exchanger", "EX", "#d8c34a", CompCategory::Exchanger, 17);
        s.capacity = 2500; s.switchSide = 12; s.switchReactor = 4;
    }
    {
        ComponentSpec &s = add("advanced_heat_exchanger", "Advanced Heat Exchanger", "AEX", "#c9b13b", CompCategory::Exchanger, 18);
        s.capacity = 10000; s.switchSide = 24; s.switchReactor = 8;
    }
    {
        ComponentSpec &s = add("reactor_heat_exchanger", "Reactor Heat Exchanger", "REX", "#b8a030", CompCategory::Exchanger, 19);
        s.capacity = 5000; s.switchSide = 0; s.switchReactor = 72;
    }
    {
        ComponentSpec &s = add("component_heat_exchanger", "Component Heat Exchanger", "CEX", "#e2d160", CompCategory::Exchanger, 20);
        s.capacity = 5000; s.switchSide = 36; s.switchReactor = 0;
    }

    // Plating
    {
        ComponentSpec &s = add("reactor_plating", "Reactor Plating", "P", "#9aa3ad", CompCategory::Plating, 21);
        s.maxHeatAdd = 1000; s.hemMod = 0.95; s.explosionMod = 0.95;
    }
    {
        ComponentSpec &s = add("heat_capacity_plating", "Heat-Capacity Reactor Plating", "HP", "#8b95a0", CompCategory::Plating, 22);
        s.maxHeatAdd = 2000; s.hemMod = 0.99; s.explosionMod = 0.99;
    }
    {
        ComponentSpec &s = add("containment_plating", "Containment Reactor Plating", "CP", "#77818d", CompCategory::Plating, 23);
        s.maxHeatAdd = 500; s.hemMod = 0.90; s.explosionMod = 0.90;
    }

    // Condensators
    {
        ComponentSpec &s = add("rsh_condensator", "RSH-Condensator", "RSH", "#16a085", CompCategory::Condensator, 24);
        s.capacity = 20000;
    }
    {
        ComponentSpec &s = add("lzh_condensator", "LZH-Condensator", "LZH", "#128a74", CompCategory::Condensator, 25);
        s.capacity = 100000;
    }

    // Special reactor items
    {
        ComponentSpec &s = add("depleted_isotope_cell", "Depleted Isotope Cell", "ISO", "#c17fb3", CompCategory::DepletedIsotope, 0);
        s.depletedLife = 10000;
    }
    {
        add("lithium_cell", "Lithium Cell", "LI", "#c4d7e8", CompCategory::Lithium, 0);
    }
    {
        ComponentSpec &s = add("heating_cell", "Heating Cell", "HC", "#e08b5a", CompCategory::HeatingCell, 0);
        s.durability = 1000;
    }

    // Classic depleted enriched fuel rods (Era A/B/C). These breed back into
    // the matching re-enriched rod while pulsed (countdown 1 + hull/3000).
    struct DepletedRodDef { const char *key; const char *name; const char *sn; int life; };
    const DepletedRodDef depRods[] = {
        {"depleted_uranium_rod", "Depleted Uranium Fuel Rod", "DU", 10000},
        {"depleted_redstone", "Depleted Redstone Enriched Rod", "DRS", 8000},
        {"depleted_blaze", "Depleted Blaze Enriched Rod", "DBL", 10000},
        {"depleted_ender", "Depleted Ender Pearl Enriched Rod", "DEP", 5000},
        {"depleted_netherstar", "Depleted Nether Star Enriched Rod", "DNS", 20000},
        {"depleted_charcoal", "Depleted Charcoal Enriched Rod", "DCH", 15000}
    };
    for (const auto &d : depRods) {
        ComponentSpec &s = add(d.key, d.name, d.sn, "#7f9db8", CompCategory::DepletedIsotope, 0);
        s.depletedLife = d.life;
        s.depletedMode = 1; // countdown, 1 + hull/3000 per pulse
    }

    // Classic electric vents
    {
        ComponentSpec &s = add("electric_heat_vent", "Electric Heat Vent", "EV", "#48a9d9", CompCategory::Vent, 0);
        s.capacity = 10000; s.selfVent = 12; s.electricVent = true;
    }
    {
        ComponentSpec &s = add("electric_reactor_heat_vent", "Electric Reactor Heat Vent", "ERV", "#3d9bc9", CompCategory::Vent, 0);
        s.capacity = 10000; s.selfVent = 10; s.reactorVent = 10; s.electricVent = true;
    }
    {
        ComponentSpec &s = add("electric_overclocked_heat_vent", "Electric Overclocked Heat Vent", "EOV", "#d9b44a", CompCategory::Vent, 0);
        s.capacity = 10000; s.selfVent = 40; s.reactorVent = 72; s.electricVent = true;
    }
    {
        ComponentSpec &s = add("electric_advanced_heat_vent", "Electric Advanced Heat Vent", "EAV", "#40b8a5", CompCategory::Vent, 0);
        s.capacity = 10000; s.selfVent = 24; s.electricVent = true;
    }

    // Classic steam vents
    {
        ComponentSpec &s = add("steam_heat_vent", "Steam Heat Vent", "SV", "#c6d1dc", CompCategory::Vent, 0);
        s.capacity = 1100; s.selfVent = 6; s.steamVent = true;
    }
    {
        ComponentSpec &s = add("steam_reactor_heat_vent", "Steam Reactor Heat Vent", "SRV", "#b9c6d3", CompCategory::Vent, 0);
        s.capacity = 1100; s.selfVent = 5; s.reactorVent = 5; s.steamVent = true;
    }
    {
        ComponentSpec &s = add("steam_overclocked_heat_vent", "Steam Overclocked Heat Vent", "SOV", "#d9b44a", CompCategory::Vent, 0);
        s.capacity = 1100; s.selfVent = 20; s.reactorVent = 36; s.steamVent = true;
    }
    {
        ComponentSpec &s = add("steam_advanced_heat_vent", "Steam Advanced Heat Vent", "SAV", "#aebcca", CompCategory::Vent, 0);
        s.capacity = 1100; s.selfVent = 12; s.steamVent = true;
    }

    // Classic 1.19.2 balancers and pump
    {
        ComponentSpec &s = add("heat_balancer", "Heat Balancer", "HB", "#e4c95b", CompCategory::Exchanger, 0);
        s.capacity = 2500; s.switchSide = 18; s.switchReactor = 12;
    }
    {
        ComponentSpec &s = add("reactor_heat_balancer", "Reactor Heat Balancer", "RHB", "#d4b84a", CompCategory::Exchanger, 0);
        s.capacity = 5000; s.switchSide = 0; s.switchReactor = 108;
    }
    {
        ComponentSpec &s = add("component_heat_balancer", "Component Heat Balancer", "CHB", "#efdb75", CompCategory::Exchanger, 0);
        s.capacity = 5000; s.switchSide = 54; s.switchReactor = 0;
    }
    {
        ComponentSpec &s = add("advanced_heat_balancer", "Advanced Heat Balancer", "AHB", "#c7ad3e", CompCategory::Exchanger, 0);
        s.capacity = 10000; s.switchSide = 36; s.switchReactor = 24;
    }
    {
        ComponentSpec &s = add("heat_pump", "Heat Pump", "PUMP", "#b6a24a", CompCategory::HeatPump, 0);
        s.capacity = 0; s.switchSide = 72; s.switchReactor = 0;
    }

    // ---- Planner-only / GregTech catalogue entries, kept so desktop planner
    // tokens containing them still load and simulate. ----
    struct GT { const char *key; const char *name; const char *sn; int expId; int rods; int dur; double epp; double heatMod; int pulseArea; bool mox; };
    const GT gtFuels[] = {
        {"thorium_single", "Thorium Fuel Rod (GT)", "TH1", 26, 1, 50000, 0.2, 0.25, 4, false},
        {"thorium_dual", "Dual Thorium Fuel Rod (GT)", "TH2", 27, 2, 50000, 0.2, 0.5, 4, false},
        {"thorium_quad", "Quad Thorium Fuel Rod (GT)", "TH4", 28, 4, 50000, 0.2, 1.0, 4, false},
        {"naquadah_single", "Naquadah Fuel Rod (GT)", "NQ1", 36, 1, 100000, 1.0, 1.0, 4, true},
        {"naquadah_dual", "Dual Naquadah Fuel Rod (GT)", "NQ2", 37, 2, 100000, 1.0, 2.0, 4, true},
        {"naquadah_quad", "Quad Naquadah Fuel Rod (GT)", "NQ4", 38, 4, 100000, 1.0, 4.0, 4, true},
        {"coaxium_single", "Coaxium Fuel Rod", "CX1", 39, 1, 20000, 1.0, 0.0, 4, false},
        {"coaxium_dual", "Dual Coaxium Fuel Rod", "CX2", 40, 2, 20000, 1.0, 0.0, 4, false},
        {"coaxium_quad", "Quad Coaxium Fuel Rod", "CX4", 41, 4, 20000, 1.0, 0.0, 4, false},
        {"caesium_single", "Caesium Fuel Rod", "CS1", 42, 1, 10861, 2.0, 0.5, 4, false},
        {"caesium_dual", "Dual Caesium Fuel Rod", "CS2", 43, 2, 10861, 2.0, 3.0, 4, false},
        {"caesium_quad", "Quad Caesium Fuel Rod", "CS4", 44, 4, 10861, 2.0, 12.0, 4, false},
        {"gtnh_naquadah_single", "Naquadah Fuel Rod (GTNH)", "GQ1", 45, 1, 100000, 1.0, 1.0, 4, false},
        {"gtnh_naquadah_dual", "Dual Naquadah Fuel Rod (GTNH)", "GQ2", 46, 2, 100000, 1.0, 2.0, 4, false},
        {"gtnh_naquadah_quad", "Quad Naquadah Fuel Rod (GTNH)", "GQ4", 47, 4, 100000, 1.0, 4.0, 4, false},
        {"gtnh_naquadria_single", "Naquadria Fuel Rod (GTNH)", "GR1", 48, 1, 100000, 1.0, 1.0, 4, true},
        {"gtnh_naquadria_dual", "Dual Naquadria Fuel Rod (GTNH)", "GR2", 49, 2, 100000, 1.0, 2.0, 4, true},
        {"gtnh_naquadria_quad", "Quad Naquadria Fuel Rod (GTNH)", "GR4", 50, 4, 100000, 1.0, 4.0, 4, true},
        {"tiberium_single", "Tiberium Fuel Rod (GTNH)", "TB1", 51, 1, 50000, 1.0, 0.5, 4, false},
        {"tiberium_dual", "Dual Tiberium Fuel Rod (GTNH)", "TB2", 52, 2, 50000, 1.0, 1.0, 4, false},
        {"tiberium_quad", "Quad Tiberium Fuel Rod (GTNH)", "TB4", 53, 4, 50000, 1.0, 2.0, 4, false},
        {"the_core", "The Core (GTNH)", "CORE", 54, 32, 100000, 22.667, 408.0, 4, false}
    };
    for (const auto &g : gtFuels) {
        ComponentSpec &s = add(g.key, g.name, g.sn, "#cf7b5e", CompCategory::Fuel, g.expId);
        s.plannerOnly = true;
        s.rods = g.rods;
        s.durability = g.dur;
        s.energyPerPulse = g.epp;
        s.heatModifier = g.heatMod;
        s.pulseArea = g.pulseArea;
        s.moxFuel = g.mox;
    }
    // V3 planner "plutonium" fuel family (energy x2, heat x2.25, durability 20000)
    struct V3Plut { const char *key; const char *name; const char *sn; int rods; };
    const V3Plut v3plut[] = {
        {"plutonium_single", "Plutonium Cell (V3 planner)", "PU1", 1},
        {"plutonium_dual", "Dual Plutonium Cell (V3 planner)", "PU2", 2},
        {"plutonium_quad", "Quad Plutonium Cell (V3 planner)", "PU4", 4}
    };
    for (const auto &g : v3plut) {
        ComponentSpec &s = add(g.key, g.name, g.sn, "#b06ad9", CompCategory::Fuel, 0);
        s.plannerOnly = true;
        s.rods = g.rods;
        s.durability = 20000;
        s.energyPerPulse = 2.0;
        s.heatModifier = 2.25;
    }
    struct GTCool { const char *key; const char *name; const char *sn; int expId; int cap; };
    const GTCool gtCool[] = {
        {"helium60k", "Helium Coolant Cell 60k", "H60k", 29, 60000},
        {"helium180k", "Helium Coolant Cell 180k", "H180k", 30, 180000},
        {"helium360k", "Helium Coolant Cell 360k", "H360k", 31, 360000},
        {"nak60k", "NaK Coolant Cell 60k", "S60k", 32, 60000},
        {"nak180k", "NaK Coolant Cell 180k", "S180k", 33, 180000},
        {"nak360k", "NaK Coolant Cell 360k", "S360k", 34, 360000},
        {"space180k", "Space Coolant Cell 180k", "SP180k", 55, 180000},
        {"space360k", "Space Coolant Cell 360k", "SP360k", 56, 360000},
        {"space540k", "Space Coolant Cell 540k", "SP540k", 57, 540000},
        {"space1080k", "Space Coolant Cell 1080k", "SP1080k", 58, 1080000}
    };
    for (const auto &g : gtCool) {
        ComponentSpec &s = add(g.key, g.name, g.sn, "#2ba0b5", CompCategory::Coolant, g.expId);
        s.plannerOnly = true;
        s.capacity = g.cap;
    }

    return c;
}

const std::vector<ComponentSpec>& components()
{
    static const std::vector<ComponentSpec> c = []() {
        std::vector<ComponentSpec> list = buildComponents();
        return list;
    }();
    return c;
}

const ComponentSpec* componentById(int id)
{
    const auto &c = components();
    if (id <= 0 || id >= (int)c.size()) return nullptr;
    return &c[id];
}

const ComponentSpec* componentByKey(const std::string& key)
{
    const auto &c = components();
    for (size_t i = 1; i < c.size(); ++i) {
        if (c[i].key == key) return &c[i];
    }
    return nullptr;
}

int componentIdByKey(const std::string& key)
{
    const ComponentSpec *s = componentByKey(key);
    return s ? s->id : 0;
}


bool componentAvailable(const ComponentSpec& spec, const VersionProfile& ver)
{
    if (spec.plannerOnly) return false;
    const std::string &k = spec.key;
    if (spec.cat == CompCategory::Fuel) {
        if (spec.standardUranium) return true;
        if (spec.moxFuel) return ver.hasMox;
        if (spec.enrichedKind) return ver.enrichedVersion != 0;
    }
    if (k == "iridium_reflector") return ver.hasIridiumReflector;
    if (spec.electricVent) return ver.hasElectricVents;
    if (spec.steamVent) return ver.hasSteamVents;
    if (k == "heat_balancer" || k == "reactor_heat_balancer" ||
        k == "component_heat_balancer" || k == "advanced_heat_balancer")
        return ver.hasBalancers;
    if (k == "heat_pump") return ver.hasHeatPump;
    if (k == "lithium_cell") return ver.hasLithium;
    if (k == "heating_cell") return ver.hasHeatingCell;
    if (k == "depleted_isotope_cell") return ver.hasDepletedIsotope;
    if (spec.cat == CompCategory::DepletedIsotope) return ver.enrichedVersion != 0;
    if (k == "component_heat_vent") {
        // component heat vent exists everywhere, renamed Heat Spreader in 1.19.2
        return true;
    }
    return true;
}

bool componentActive(const ComponentSpec& spec, const VersionProfile& ver, bool fluidMode)
{
    if (!componentAvailable(spec, ver)) return false;
    if (spec.cat == CompCategory::HeatingCell) {
        if (ver.family == Family::Experimental) return false; // Heating Cell removed in Exp
        if (fluidMode && ver.classicSteam) return false;      // rejected in Classic steam reactors
        if (!ver.hasHeatingCell) return false;
    }
    return true;
}

FuelStats fuelStatsFor(const ComponentSpec& spec, const VersionProfile& ver)
{
    FuelStats f;
    f.rods = spec.rods > 0 ? spec.rods : 1;
    f.heatModifier = spec.heatModifier;
    f.energyPerPulse = spec.energyPerPulse;
    f.pulseArea = spec.pulseArea;
    f.heatArea = 4;
    f.connectionPulses = 1;
    f.rayPulse = false;
    f.pulseRate = spec.pulseRate;
    f.moxStyle = spec.moxFuel;
    f.durability = spec.durability;
    f.explosionPerRod = 2.0;

    if (spec.standardUranium) {
        f.durability = ver.rodLife;
        f.energyPerPulse = 1.0;
        f.heatModifier = 1.0;
        f.pulseArea = 4;
        f.heatArea = 4;
        f.pulseRate = 1;
        f.connectionPulses = 1;
        f.moxStyle = false;
        f.explosionPerRod = 2.0;
    } else if (spec.moxFuel && spec.enrichedKind == 0 && spec.durability == 0) {
        f.durability = ver.moxLife;
        f.energyPerPulse = 1.0;
        f.heatModifier = 1.0;
        f.pulseArea = 4;
        f.heatArea = 4;
        f.pulseRate = 1;
        f.connectionPulses = 1;
        f.moxStyle = true;
        f.explosionPerRod = 2.0;
    } else if (spec.enrichedKind != 0) {
        // Classic enriched fuel families. ev: 1 = Era A (1.7.10),
        // 2 = Era B (1.10.2/1.12.2), 3 = Era C (1.19.2).
        const int ev = ver.enrichedVersion;
        f.pulseArea = (spec.enrichedKind == 3) ? 8 : 4;
        f.heatArea = (spec.enrichedKind == 3) ? 8 : 4;
        f.moxStyle = false;
        switch (spec.enrichedKind) {
        case 1: // Redstone
            f.pulseRate = 2;
            f.energyPerPulse = 1.0;
            f.durability = 8000;
            f.heatModifier = 0.5;
            f.connectionPulses = 1;
            f.explosionPerRod = 2.0;
            break;
        case 2: // Blaze
            f.pulseRate = 1;
            f.energyPerPulse = 1.0;
            f.durability = 10000;
            f.heatModifier = 4.0;
            f.connectionPulses = 1;
            f.explosionPerRod = ev == 1 ? 8.0 : 6.0;
            break;
        case 3: // Ender Pearl
            f.pulseRate = 1;
            f.energyPerPulse = (ev == 3) ? 2.0 : 1.0;
            f.durability = 5000;
            f.heatModifier = (ev == 3) ? 0.25 : 1.0;
            f.connectionPulses = 1;
            f.rayPulse = (ev == 3); // 1.19.2 row/column ray pulse pattern
            f.explosionPerRod = 2.0;
            break;
        case 4: // Nether Star
            f.pulseRate = 2;
            f.connectionPulses = 3;
            f.energyPerPulse = 5.0;
            f.durability = 20000;
            f.heatModifier = 1.2;
            f.explosionPerRod = 2.0;
            break;
        case 5: // Charcoal
            f.pulseRate = 1;
            f.energyPerPulse = 0.6;
            f.durability = (ev == 3) ? 20000 : 15000;
            f.heatModifier = (ev == 3) ? 0.6 : 1.0;
            f.connectionPulses = 1;
            f.explosionPerRod = 2.0;
            break;
        default:
            break;
        }
    } else if (spec.plannerOnly) {
        // GT planner fuel entries use their explicit durability and pulse stats
        f.durability = spec.durability;
        f.moxStyle = spec.moxFuel;
        f.pulseArea = spec.pulseArea;
        f.heatArea = spec.pulseArea;
        f.connectionPulses = 1;
    }
    return f;
}

int effectiveDurability(const ComponentSpec& spec, const VersionProfile& ver)
{
    if (spec.standardUranium) return ver.rodLife;
    if (spec.moxFuel && spec.enrichedKind == 0 && spec.durability == 0) return ver.moxLife;
    if (spec.enrichedKind != 0) {
        const int ev = ver.enrichedVersion;
        switch (spec.enrichedKind) {
        case 1: return 8000;
        case 2: return 10000;
        case 3: return 5000;
        case 4: return 20000;
        case 5: return ev == 3 ? 20000 : 15000;
        default: return 0;
        }
    }
    if (spec.durability > 0) return spec.durability;
    return 0;
}

int effectiveCapacity(const ComponentSpec& spec, const VersionProfile&)
{
    return spec.capacity;
}

int effectiveReflectorLife(const ComponentSpec& spec, const VersionProfile& ver)
{
    if (spec.isIridium) {
        // Exp 1.10.2/1.12.2 iridium is truly infinite; Classic's 320k variant
        // is unbreakable-but-stops (see Master Table 5.2).
        if (ver.family == Family::Classic || ver.family == Family::Classic1192)
            return 320000;
        return 0; // infinite / never wears
    }
    if (spec.key == "neutron_reflector") return ver.reflectorLife;
    if (spec.key == "thick_neutron_reflector") return ver.thickReflectorLife;
    return spec.reflectorLife;
}

int effectiveSelfVent(const ComponentSpec& spec, const VersionProfile& ver)
{
    int v = spec.selfVent;
    if (ver.family == Family::Classic1192 && spec.steamVent) v *= 2;
    return v;
}

int effectiveReactorVent(const ComponentSpec& spec, const VersionProfile& ver)
{
    int v = spec.reactorVent;
    if (ver.family == Family::Classic1192 && spec.steamVent) v *= 2;
    return v;
}

bool isEnrichedDepletedRod(const ComponentSpec& spec)
{
    return spec.cat == CompCategory::DepletedIsotope && spec.key != "depleted_isotope_cell";
}

int effectiveDepletedMode(const ComponentSpec& spec, const VersionProfile& ver)
{
    if (spec.key == "depleted_isotope_cell") return ver.depletedIsotopeMode;
    return spec.depletedMode;
}

int effectiveDepletedLife(const ComponentSpec& spec, const VersionProfile& ver)
{
    if (spec.key == "depleted_isotope_cell") {
        return ver.depletedIsotopeLife > 0 ? ver.depletedIsotopeLife : (ver.depletedIsotopeMode == 3 ? 2500 : 10000);
    }
    if (spec.key == "depleted_uranium_rod") return ver.rodLife > 0 ? ver.rodLife : 10000;
    if (spec.key == "depleted_redstone") return 8000;
    if (spec.key == "depleted_blaze") return 10000;
    if (spec.key == "depleted_ender") return 5000;
    if (spec.key == "depleted_netherstar") return 20000;
    if (spec.key == "depleted_charcoal") return ver.enrichedVersion == 3 ? 20000 : 15000;
    return spec.depletedLife > 0 ? spec.depletedLife : 10000;
}

std::string categoryName(CompCategory cat)
{
    switch (cat) {
    case CompCategory::Empty: return "empty";
    case CompCategory::Fuel: return "fuel";
    case CompCategory::Reflector: return "reflector";
    case CompCategory::Coolant: return "coolant";
    case CompCategory::Condensator: return "condensator";
    case CompCategory::Vent: return "vent";
    case CompCategory::ComponentVent: return "component_vent";
    case CompCategory::Exchanger: return "exchanger";
    case CompCategory::Plating: return "plating";
    case CompCategory::DepletedIsotope: return "depleted_isotope";
    case CompCategory::Lithium: return "lithium";
    case CompCategory::HeatingCell: return "heating_cell";
    case CompCategory::HeatPump: return "heat_pump";
    }
    return "unknown";
}

int Layout::usedChambers() const
{
    int maxX = 2;
    for (int y = 0; y < 6; ++y) {
        for (int x = 0; x < 9; ++x) {
            if (cells[y * 9 + x].compId != 0) {
                if (x > maxX) maxX = x;
            }
        }
    }
    int c = maxX - 2;
    if (c < 0) c = 0;
    if (c > 6) c = 6;
    return c;
}

int Layout::componentCount() const
{
    int n = 0;
    for (const auto &c : cells) if (c.compId != 0) ++n;
    return n;
}

int Layout::fuelItemCount() const
{
    int n = 0;
    for (const auto &c : cells) {
        const ComponentSpec *s = componentById(c.compId);
        if (s && s->cat == CompCategory::Fuel) ++n;
    }
    return n;
}

int Layout::fuelElementCount() const
{
    int n = 0;
    for (const auto &c : cells) {
        const ComponentSpec *s = componentById(c.compId);
        if (s && s->cat == CompCategory::Fuel) n += s->rods;
    }
    return n;
}

} // namespace ic2
