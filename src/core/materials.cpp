#include "materials.h"

#include <algorithm>

namespace ic2 {

typedef std::map<std::string, double> MatMap;

static void addMat(MatMap &a, const std::string &key, double amount)
{
    if (amount <= 0.0) return;
    a[key] += amount;
}

static void addAll(MatMap &a, const MatMap &b, double factor = 1.0)
{
    for (MatMap::const_iterator it = b.begin(); it != b.end(); ++it)
        addMat(a, it->first, it->second * factor);
}

static MatMap scaleMat(const MatMap &a, double factor)
{
    MatMap r;
    addAll(r, a, factor);
    return r;
}

static MatMap expBasicCircuit()
{
    MatMap m;
    addMat(m, "iron", 1.0);
    addMat(m, "redstone", 2.0);
    addMat(m, "copper", 2.0);
    addMat(m, "rubber", 6.0);
    return m;
}

static MatMap expAlloy()
{
    MatMap m;
    addMat(m, "iron", 1.5);
    addMat(m, "bronze", 1.5);
    addMat(m, "tin", 1.5);
    return m;
}

static MatMap expIridiumPlate()
{
    MatMap m;
    addMat(m, "iridium", 4.0);
    addAll(m, expAlloy(), 4.0);
    addMat(m, "diamond", 1.0);
    return m;
}

static MatMap expCoolantCell()
{
    MatMap m;
    addMat(m, "tin", 1.0 / 3.0);
    addMat(m, "distilled_water", 1.0);
    addMat(m, "lapis", 1.0);
    return m;
}

static MatMap expCoil()
{
    MatMap m;
    addMat(m, "iron", 1.0);
    addMat(m, "copper", 2.6666666666666665);
    return m;
}

static MatMap expMotor()
{
    MatMap m;
    addMat(m, "iron", 1.0);
    addAll(m, expCoil(), 2.0);
    addMat(m, "tin", 1.0); // 2 * 0.5 tin item casing
    return m;
}

static MatMap expFuel(const std::string &fuelMat, int rods)
{
    MatMap single;
    addMat(single, "iron", 1.0);
    addMat(single, fuelMat, 1.0);
    MatMap r;
    if (rods == 1) return single;
    if (rods == 2) {
        addMat(r, "iron", 1.0);
        addAll(r, single, 2.0);
        return r;
    }
    addMat(r, "iron", 3.0);
    addMat(r, "copper", 2.0);
    addAll(r, single, 4.0);
    return r;
}

static MatMap expRecipeFor(const std::string &key)
{
    MatMap m;
    if (key == "uranium_single") return expFuel("uranium", 1);
    if (key == "uranium_dual") return expFuel("uranium", 2);
    if (key == "uranium_quad") return expFuel("uranium", 4);
    if (key == "mox_single") return expFuel("mox", 1);
    if (key == "mox_dual") return expFuel("mox", 2);
    if (key == "mox_quad") return expFuel("mox", 4);

    if (key == "neutron_reflector") {
        addMat(m, "copper", 1.0); addMat(m, "tin", 4.0); addMat(m, "coal", 4.0); return m;
    }
    if (key == "thick_neutron_reflector") {
        addMat(m, "copper", 9.0); addMat(m, "tin", 16.0); addMat(m, "coal", 16.0); return m;
    }
    if (key == "iridium_reflector") {
        addMat(m, "copper", 36.0); addMat(m, "tin", 64.0); addMat(m, "coal", 64.0); // 6 thick
        addMat(m, "copper", 18.0);
        addAll(m, expIridiumPlate(), 1.0);
        return m;
    }

    MatMap heatVent;
    {
        addAll(heatVent, expMotor(), 1.0);
        addMat(heatVent, "iron", 4.0);
        addMat(heatVent, "iron", 1.5); // 4 iron bars (0.375 each)
    }
    if (key == "heat_vent") return heatVent;
    if (key == "advanced_heat_vent") {
        addAll(m, heatVent, 2.0);
        addMat(m, "iron", 2.25); // 6 iron bars
        addMat(m, "diamond", 1.0);
        return m;
    }
    if (key == "reactor_heat_vent") {
        addAll(m, heatVent, 1.0);
        addMat(m, "copper", 8.0);
        return m;
    }
    if (key == "component_heat_vent") {
        addAll(m, heatVent, 1.0);
        addMat(m, "tin", 4.0);
        addMat(m, "iron", 1.5);
        return m;
    }
    if (key == "overclocked_heat_vent") {
        addAll(m, expRecipeFor("reactor_heat_vent"), 1.0);
        addMat(m, "gold", 4.0);
        return m;
    }

    if (key == "coolant_10k") {
        addAll(m, expCoolantCell(), 1.0);
        addMat(m, "tin", 4.0);
        return m;
    }
    if (key == "coolant_30k") {
        addAll(m, expRecipeFor("coolant_10k"), 3.0);
        addMat(m, "tin", 6.0);
        return m;
    }
    if (key == "coolant_60k") {
        addAll(m, expRecipeFor("coolant_30k"), 2.0);
        addMat(m, "tin", 6.0);
        addMat(m, "iron", 1.0);
        return m;
    }

    if (key == "heat_exchanger") {
        addAll(m, expBasicCircuit(), 1.0);
        addMat(m, "tin", 3.0);
        addMat(m, "copper", 5.0);
        return m;
    }
    if (key == "advanced_heat_exchanger") {
        addAll(m, expRecipeFor("heat_exchanger"), 2.0);
        addAll(m, expBasicCircuit(), 2.0);
        addMat(m, "copper", 1.0);
        addMat(m, "lapis", 4.0);
        return m;
    }
    if (key == "reactor_heat_exchanger") {
        addAll(m, expRecipeFor("heat_exchanger"), 1.0);
        addMat(m, "copper", 8.0);
        return m;
    }
    if (key == "component_heat_exchanger") {
        addAll(m, expRecipeFor("heat_exchanger"), 1.0);
        addMat(m, "gold", 4.0);
        return m;
    }

    if (key == "reactor_plating") {
        addMat(m, "lead", 1.0);
        addAll(m, expAlloy(), 1.0);
        return m;
    }
    if (key == "heat_capacity_plating") {
        addAll(m, expRecipeFor("reactor_plating"), 1.0);
        addMat(m, "copper", 8.0);
        return m;
    }
    if (key == "containment_plating") {
        addAll(m, expRecipeFor("reactor_plating"), 1.0);
        addAll(m, expAlloy(), 2.0);
        return m;
    }

    if (key == "rsh_condensator") {
        addAll(m, expRecipeFor("heat_vent"), 1.0);
        addAll(m, expRecipeFor("heat_exchanger"), 1.0);
        addMat(m, "redstone", 7.0);
        return m;
    }
    if (key == "lzh_condensator") {
        addAll(m, expRecipeFor("rsh_condensator"), 2.0);
        addAll(m, expRecipeFor("reactor_heat_vent"), 1.0);
        addAll(m, expRecipeFor("reactor_heat_exchanger"), 1.0);
        addMat(m, "lapis", 9.0);
        addMat(m, "redstone", 4.0);
        return m;
    }

    if (key == "depleted_isotope_cell") {
        addMat(m, "iron", 1.0);
        addMat(m, "uranium", 1.0);
        return m;
    }
    if (key == "lithium_cell") {
        addMat(m, "empty_cell", 1.0);
        addMat(m, "lithium", 1.0);
        return m;
    }

    // Planner-only GT entries (approximate planner recipes).
    if (key == "thorium_single") { addMat(m, "iron", 1.0); addMat(m, "thorium", 3.0); return m; }
    if (key == "thorium_dual") { addMat(m, "iron", 1.0); addAll(m, expRecipeFor("thorium_single"), 2.0); return m; }
    if (key == "thorium_quad") { addMat(m, "iron", 3.0); addMat(m, "copper", 2.0); addAll(m, expRecipeFor("thorium_single"), 4.0); return m; }
    if (key == "naquadah_single" || key == "gtnh_naquadah_single") { addMat(m, "iron", 1.0); addMat(m, "naquadah", 3.0); return m; }
    if (key == "naquadah_dual" || key == "gtnh_naquadah_dual") { addMat(m, "iron", 1.0); addAll(m, expRecipeFor("naquadah_single"), 2.0); return m; }
    if (key == "naquadah_quad" || key == "gtnh_naquadah_quad") { addMat(m, "iron", 3.0); addMat(m, "copper", 2.0); addAll(m, expRecipeFor("naquadah_single"), 4.0); return m; }
    if (key == "gtnh_naquadria_single") { addMat(m, "iron", 1.0); addMat(m, "naquadria", 3.0); return m; }
    if (key == "gtnh_naquadria_dual") { addMat(m, "iron", 1.0); addAll(m, expRecipeFor("gtnh_naquadria_single"), 2.0); return m; }
    if (key == "gtnh_naquadria_quad") { addMat(m, "iron", 3.0); addMat(m, "copper", 2.0); addAll(m, expRecipeFor("gtnh_naquadria_single"), 4.0); return m; }
    if (key == "tiberium_single") { addMat(m, "iron", 1.0); addMat(m, "tiberium", 3.0); return m; }
    if (key == "tiberium_dual") { addMat(m, "iron", 1.0); addAll(m, expRecipeFor("tiberium_single"), 2.0); return m; }
    if (key == "tiberium_quad") { addMat(m, "iron", 3.0); addMat(m, "copper", 2.0); addAll(m, expRecipeFor("tiberium_single"), 4.0); return m; }
    if (key == "coaxium_single") { addMat(m, "iridium", 4.0); addMat(m, "diamond", 36.0); addMat(m, "coaxium", 3.0); return m; }
    if (key == "coaxium_dual") { addAll(m, expRecipeFor("coaxium_single"), 2.0); addMat(m, "iron", 1.0); return m; }
    if (key == "coaxium_quad") { addAll(m, expRecipeFor("coaxium_single"), 4.0); addMat(m, "iron", 3.0); addMat(m, "copper", 2.0); return m; }
    if (key == "caesium_single") { addMat(m, "iron", 1.0); addMat(m, "caesium", 3.0); return m; }
    if (key == "caesium_dual") { addMat(m, "iron", 1.0); addAll(m, expRecipeFor("caesium_single"), 2.0); return m; }
    if (key == "caesium_quad") { addMat(m, "iron", 3.0); addMat(m, "copper", 2.0); addAll(m, expRecipeFor("caesium_single"), 4.0); return m; }
    if (key == "the_core") { addMat(m, "iridium", 64.0); addMat(m, "diamond", 128.0); addMat(m, "naquadria", 32.0); return m; }
    if (key.find("helium") != std::string::npos) { addMat(m, "empty_cell", 1.0); addMat(m, "helium", 1.0); addMat(m, "tin", 4.0); return m; }
    if (key.find("nak") != std::string::npos) { addMat(m, "empty_cell", 1.0); addMat(m, "sodium", 1.0); addMat(m, "potassium", 1.0); return m; }
    if (key.find("space") != std::string::npos) { addMat(m, "empty_cell", 1.0); addMat(m, "lapis", 4.0); addMat(m, "tin", 8.0); return m; }

    if (key == "depleted_uranium_rod") return expFuel("uranium", 1);
    if (key == "plutonium_single") { addMat(m, "iron", 1.0); addMat(m, "plutonium", 3.0); return m; }
    if (key == "plutonium_dual") { addMat(m, "iron", 1.0); addAll(m, expRecipeFor("plutonium_single"), 2.0); return m; }
    if (key == "plutonium_quad") { addMat(m, "iron", 3.0); addMat(m, "copper", 2.0); addAll(m, expRecipeFor("plutonium_single"), 4.0); return m; }

    return m;
}

static MatMap classicBaseRecipe(const std::string &key)
{
    MatMap m;
    // Fuel cells use the familiar casing + uranium/MOX pattern.
    if (key == "uranium_single") return expFuel("uranium", 1);
    if (key == "uranium_dual") return expFuel("uranium", 2);
    if (key == "uranium_quad") return expFuel("uranium", 4);

    // Enriched Classic fuels: base uranium rod plus enrichment material.
    struct Enr { const char *kind; const char *res; double perElement; };
    const Enr enr[] = {
        {"redstone", "redstone", 4.0},
        {"blaze", "blaze_powder", 4.0},
        {"ender", "ender_pearl", 1.0},
        {"netherstar", "nether_star", 1.0},
        {"charcoal", "charcoal", 4.0}
    };
    for (int e = 0; e < 5; ++e) {
        for (int rods = 1; rods <= 4; rods *= 2) {
            std::string suffix = rods == 1 ? "_single" : (rods == 2 ? "_dual" : "_quad");
            if (key == std::string(enr[e].kind) + suffix) {
                MatMap base = expFuel("uranium", rods);
                addAll(m, base, 1.0);
                addMat(m, enr[e].res, enr[e].perElement * rods);
                return m;
            }
        }
    }
    if (key == "depleted_redstone") { addAll(m, expFuel("uranium", 1), 1.0); addMat(m, "redstone", 4.0); return m; }
    if (key == "depleted_blaze") { addAll(m, expFuel("uranium", 1), 1.0); addMat(m, "blaze_powder", 4.0); return m; }
    if (key == "depleted_ender") { addAll(m, expFuel("uranium", 1), 1.0); addMat(m, "ender_pearl", 1.0); return m; }
    if (key == "depleted_netherstar") { addAll(m, expFuel("uranium", 1), 1.0); addMat(m, "nether_star", 1.0); return m; }
    if (key == "depleted_charcoal") { addAll(m, expFuel("uranium", 1), 1.0); addMat(m, "charcoal", 4.0); return m; }

    // V3 planner build-cost coefficients (Legacy / Classic).
    if (key == "neutron_reflector") { addMat(m, "copper", 8.0); addMat(m, "tin", 4.0); addMat(m, "coal", 4.0); return m; }
    if (key == "thick_neutron_reflector") { addMat(m, "copper", 40.0); addMat(m, "tin", 16.0); addMat(m, "coal", 16.0); return m; }
    if (key == "iridium_reflector") {
        addMat(m, "copper", 292.0); addMat(m, "tin", 137.0); addMat(m, "iron", 6.0);
        addMat(m, "coal", 128.0); addMat(m, "iridium", 4.0); addMat(m, "diamond", 1.0);
        addMat(m, "bronze", 6.0);
        return m;
    }
    if (key == "heat_vent") { addMat(m, "iron", 5.5); return m; }
    if (key == "reactor_heat_vent") { addMat(m, "iron", 5.5); addMat(m, "copper", 16.0); return m; }
    if (key == "overclocked_heat_vent") { addMat(m, "iron", 5.5); addMat(m, "copper", 16.0); addMat(m, "gold", 2.0); return m; }
    if (key == "advanced_heat_vent") { addMat(m, "iron", 13.25); addMat(m, "diamond", 1.0); return m; }
    if (key == "component_heat_vent") { addMat(m, "iron", 7.0); addMat(m, "tin", 4.0); return m; }
    if (key == "coolant_10k") { addMat(m, "tin", 4.5); return m; }
    if (key == "coolant_30k") { addMat(m, "tin", 19.5); return m; }
    if (key == "coolant_60k") { addMat(m, "tin", 45.0); addMat(m, "copper", 8.0); return m; }
    if (key == "heat_exchanger") { addMat(m, "iron", 1.0); addMat(m, "tin", 3.0); addMat(m, "copper", 11.0); addMat(m, "rubber", 6.0); addMat(m, "redstone", 2.0); return m; }
    if (key == "reactor_heat_exchanger") { addMat(m, "iron", 1.0); addMat(m, "tin", 3.0); addMat(m, "copper", 27.0); addMat(m, "rubber", 6.0); addMat(m, "redstone", 2.0); return m; }
    if (key == "component_heat_exchanger") { addMat(m, "iron", 1.0); addMat(m, "tin", 3.0); addMat(m, "copper", 11.0); addMat(m, "rubber", 6.0); addMat(m, "redstone", 2.0); addMat(m, "gold", 4.0); return m; }
    if (key == "advanced_heat_exchanger") { addMat(m, "iron", 4.0); addMat(m, "tin", 6.0); addMat(m, "copper", 30.0); addMat(m, "rubber", 24.0); addMat(m, "redstone", 10.0); addMat(m, "glass", 6.0); addMat(m, "diamond", 1.0); return m; }
    if (key == "reactor_plating") { addMat(m, "iron", 1.5); addMat(m, "bronze", 1.5); addMat(m, "tin", 1.5); addMat(m, "copper", 8.0); return m; }
    if (key == "heat_capacity_plating") { addMat(m, "iron", 1.5); addMat(m, "bronze", 1.5); addMat(m, "tin", 1.5); addMat(m, "copper", 24.0); return m; }
    if (key == "containment_plating") { addMat(m, "iron", 4.5); addMat(m, "bronze", 4.5); addMat(m, "tin", 4.5); addMat(m, "copper", 8.0); return m; }
    if (key == "rsh_condensator") { addMat(m, "iron", 6.5); addMat(m, "tin", 3.0); addMat(m, "copper", 11.0); addMat(m, "rubber", 6.0); addMat(m, "redstone", 9.0); return m; }
    if (key == "lzh_condensator") { addMat(m, "iron", 19.5); addMat(m, "tin", 9.0); addMat(m, "copper", 65.0); addMat(m, "rubber", 18.0); addMat(m, "redstone", 24.0); addMat(m, "lapis", 9.0); return m; }
    if (key == "depleted_isotope_cell") { addMat(m, "empty_cell", 1.0); addMat(m, "coal", 1.0); return m; }
    if (key == "lithium_cell") { addMat(m, "empty_cell", 1.0); addMat(m, "lithium", 1.0); return m; }
    if (key == "heating_cell") { addMat(m, "iron", 1.0); addMat(m, "tin", 0.5); addMat(m, "copper", 11.0); addMat(m, "lava", 1.0); return m; }

    // Electric / steam / Classic 1.19.2 additions.
    if (key == "electric_heat_vent") { addAll(m, classicBaseRecipe("heat_vent"), 1.0); addMat(m, "copper", 4.0); addMat(m, "gold", 2.0); addMat(m, "redstone", 4.0); return m; }
    if (key == "electric_reactor_heat_vent") { addAll(m, classicBaseRecipe("reactor_heat_vent"), 1.0); addMat(m, "copper", 4.0); addMat(m, "gold", 2.0); addMat(m, "redstone", 4.0); return m; }
    if (key == "electric_overclocked_heat_vent") { addAll(m, classicBaseRecipe("overclocked_heat_vent"), 1.0); addMat(m, "copper", 4.0); addMat(m, "gold", 2.0); addMat(m, "redstone", 4.0); return m; }
    if (key == "electric_advanced_heat_vent") { addAll(m, classicBaseRecipe("advanced_heat_vent"), 1.0); addMat(m, "copper", 4.0); addMat(m, "gold", 2.0); addMat(m, "redstone", 4.0); return m; }
    if (key == "steam_heat_vent") return classicBaseRecipe("heat_vent");
    if (key == "steam_reactor_heat_vent") return classicBaseRecipe("reactor_heat_vent");
    if (key == "steam_overclocked_heat_vent") return classicBaseRecipe("overclocked_heat_vent");
    if (key == "steam_advanced_heat_vent") return classicBaseRecipe("advanced_heat_vent");
    if (key == "heat_balancer") { addAll(m, classicBaseRecipe("heat_exchanger"), 1.0); addMat(m, "gold", 4.0); addMat(m, "redstone", 2.0); return m; }
    if (key == "reactor_heat_balancer") { addAll(m, classicBaseRecipe("reactor_heat_exchanger"), 1.0); addMat(m, "gold", 4.0); addMat(m, "redstone", 2.0); return m; }
    if (key == "component_heat_balancer") { addAll(m, classicBaseRecipe("component_heat_exchanger"), 1.0); addMat(m, "gold", 4.0); addMat(m, "redstone", 2.0); return m; }
    if (key == "advanced_heat_balancer") { addAll(m, classicBaseRecipe("advanced_heat_exchanger"), 1.0); addMat(m, "gold", 4.0); addMat(m, "redstone", 2.0); return m; }
    if (key == "heat_pump") { addAll(m, classicBaseRecipe("component_heat_exchanger"), 1.0); addMat(m, "gold", 4.0); addMat(m, "lapis", 4.0); return m; }

    return m;
}

std::map<std::string, double> componentMaterialRecipe(const ComponentSpec& spec,
                                                      const VersionProfile& ver,
                                                      int stackSize)
{
    std::string key = spec.key;
    MatMap m;
    if (ver.family == Family::Experimental) {
        m = expRecipeFor(key);
        if (m.empty()) m = classicBaseRecipe(key);
    } else {
        m = classicBaseRecipe(key);
    }
    if (key == "heating_cell") {
        int s = std::max(1, std::min(64, stackSize));
        m = scaleMat(m, (double)s);
    }
    return m;
}

std::string materialDisplayName(const std::string &key)
{
    if (key == "copper") return "Copper";
    if (key == "tin") return "Tin";
    if (key == "uranium") return "Uranium";
    if (key == "iron") return "Iron";
    if (key == "diamond") return "Diamond";
    if (key == "gold") return "Gold";
    if (key == "lava") return "Lava";
    if (key == "redstone") return "Redstone";
    if (key == "lapis") return "Lapis Lazuli";
    if (key == "coal") return "Coal";
    if (key == "rubber") return "Rubber";
    if (key == "glass") return "Glass";
    if (key == "lead") return "Lead";
    if (key == "bronze") return "Bronze";
    if (key == "iridium") return "Iridium";
    if (key == "glowstone") return "Glowstone Dust";
    if (key == "distilled_water") return "Distilled Water";
    if (key == "empty_cell") return "Empty Cell";
    if (key == "mox") return "MOX Fuel";
    if (key == "thorium") return "Thorium";
    if (key == "plutonium") return "Plutonium";
    if (key == "naquadah") return "Enriched Naquadah";
    if (key == "naquadria") return "Naquadria";
    if (key == "coaxium") return "Coaxium";
    if (key == "caesium") return "Caesium";
    if (key == "tiberium") return "Tiberium";
    if (key == "helium") return "Helium";
    if (key == "sodium") return "Sodium";
    if (key == "potassium") return "Potassium";
    if (key == "lithium") return "Lithium";
    if (key == "blaze_powder") return "Blaze Powder";
    if (key == "ender_pearl") return "Ender Pearl";
    if (key == "nether_star") return "Nether Star";
    if (key == "charcoal") return "Charcoal";
    if (key == "graphite") return "Graphite";
    if (key == "aluminium") return "Aluminium";
    if (key == "beryllium") return "Beryllium";
    return key;
}

int materialSortOrder(const std::string &key)
{
    static const char *order[] = {
        "copper", "tin", "uranium", "iron", "diamond", "gold", "lava",
        "redstone", "lapis", "coal", "rubber", "glass", "lead", "bronze",
        "iridium", "glowstone", "distilled_water", "empty_cell", "mox",
        "thorium", "plutonium", "naquadah", "naquadria", "coaxium", "caesium",
        "tiberium", "helium", "sodium", "potassium", "lithium", "blaze_powder",
        "ender_pearl", "nether_star", "charcoal", "graphite", "aluminium", "beryllium"
    };
    for (size_t i = 0; i < sizeof(order)/sizeof(order[0]); ++i)
        if (key == order[i]) return (int)i;
    return 1000;
}

} // namespace ic2
