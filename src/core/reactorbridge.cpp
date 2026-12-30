#include "reactorbridge.h"
#include "tokencodec.h"
#include "simulator.h"

#include <QMetaObject>
#include <QString>
#include <QVariant>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QSaveFile>
#include <QStandardPaths>
#include <QCoreApplication>
#include <QLocale>
#include <cmath>
#include <algorithm>
#include <vector>

using namespace ic2;

static const char *const kComponentNameMarkers[] = {
    QT_TRANSLATE_NOOP("Components", "Uranium Fuel Rod"),
    QT_TRANSLATE_NOOP("Components", "Dual Uranium Fuel Rod"),
    QT_TRANSLATE_NOOP("Components", "Quad Uranium Fuel Rod"),
    QT_TRANSLATE_NOOP("Components", "MOX Fuel Rod"),
    QT_TRANSLATE_NOOP("Components", "Dual MOX Fuel Rod"),
    QT_TRANSLATE_NOOP("Components", "Quad MOX Fuel Rod"),
    QT_TRANSLATE_NOOP("Components", "Neutron Reflector"),
    QT_TRANSLATE_NOOP("Components", "Thick Neutron Reflector"),
    QT_TRANSLATE_NOOP("Components", "Iridium Neutron Reflector"),
    QT_TRANSLATE_NOOP("Components", "Heat Vent"),
    QT_TRANSLATE_NOOP("Components", "Advanced Heat Vent"),
    QT_TRANSLATE_NOOP("Components", "Reactor Heat Vent"),
    QT_TRANSLATE_NOOP("Components", "Component Heat Vent"),
    QT_TRANSLATE_NOOP("Components", "Overclocked Heat Vent"),
    QT_TRANSLATE_NOOP("Components", "10k Coolant Cell"),
    QT_TRANSLATE_NOOP("Components", "30k Coolant Cell"),
    QT_TRANSLATE_NOOP("Components", "60k Coolant Cell"),
    QT_TRANSLATE_NOOP("Components", "Heat Exchanger"),
    QT_TRANSLATE_NOOP("Components", "Advanced Heat Exchanger"),
    QT_TRANSLATE_NOOP("Components", "Reactor Heat Exchanger"),
    QT_TRANSLATE_NOOP("Components", "Component Heat Exchanger"),
    QT_TRANSLATE_NOOP("Components", "Reactor Plating"),
    QT_TRANSLATE_NOOP("Components", "Heat-Capacity Reactor Plating"),
    QT_TRANSLATE_NOOP("Components", "Containment Reactor Plating"),
    QT_TRANSLATE_NOOP("Components", "RSH-Condensator"),
    QT_TRANSLATE_NOOP("Components", "LZH-Condensator"),
    QT_TRANSLATE_NOOP("Components", "Depleted Isotope Cell"),
    QT_TRANSLATE_NOOP("Components", "Lithium Cell"),
    QT_TRANSLATE_NOOP("Components", "Heating Cell"),
    QT_TRANSLATE_NOOP("Components", "Electric Heat Vent"),
    QT_TRANSLATE_NOOP("Components", "Electric Reactor Heat Vent"),
    QT_TRANSLATE_NOOP("Components", "Electric Overclocked Heat Vent"),
    QT_TRANSLATE_NOOP("Components", "Electric Advanced Heat Vent"),
    QT_TRANSLATE_NOOP("Components", "Steam Heat Vent"),
    QT_TRANSLATE_NOOP("Components", "Steam Reactor Heat Vent"),
    QT_TRANSLATE_NOOP("Components", "Steam Overclocked Heat Vent"),
    QT_TRANSLATE_NOOP("Components", "Steam Advanced Heat Vent"),
    QT_TRANSLATE_NOOP("Components", "Heat Balancer"),
    QT_TRANSLATE_NOOP("Components", "Reactor Heat Balancer"),
    QT_TRANSLATE_NOOP("Components", "Component Heat Balancer"),
    QT_TRANSLATE_NOOP("Components", "Advanced Heat Balancer"),
    QT_TRANSLATE_NOOP("Components", "Heat Pump"),
    QT_TRANSLATE_NOOP("Components", "Redstone Enriched Uranium Cell"),
    QT_TRANSLATE_NOOP("Components", "Redstone Enriched Uranium Dual Cell"),
    QT_TRANSLATE_NOOP("Components", "Redstone Enriched Uranium Quad Cell"),
    QT_TRANSLATE_NOOP("Components", "Blaze Enriched Uranium Cell"),
    QT_TRANSLATE_NOOP("Components", "Blaze Enriched Uranium Dual Cell"),
    QT_TRANSLATE_NOOP("Components", "Blaze Enriched Uranium Quad Cell"),
    QT_TRANSLATE_NOOP("Components", "Ender Pearl Enriched Uranium Cell"),
    QT_TRANSLATE_NOOP("Components", "Ender Pearl Enriched Uranium Dual Cell"),
    QT_TRANSLATE_NOOP("Components", "Ender Pearl Enriched Uranium Quad Cell"),
    QT_TRANSLATE_NOOP("Components", "Nether Star Enriched Uranium Cell"),
    QT_TRANSLATE_NOOP("Components", "Nether Star Enriched Uranium Dual Cell"),
    QT_TRANSLATE_NOOP("Components", "Nether Star Enriched Uranium Quad Cell"),
    QT_TRANSLATE_NOOP("Components", "Charcoal Enriched Uranium Cell"),
    QT_TRANSLATE_NOOP("Components", "Charcoal Enriched Uranium Dual Cell"),
    QT_TRANSLATE_NOOP("Components", "Charcoal Enriched Uranium Quad Cell"),
    QT_TRANSLATE_NOOP("Components", "Depleted Uranium Fuel Rod"),
    QT_TRANSLATE_NOOP("Components", "Depleted Redstone Enriched Rod"),
    QT_TRANSLATE_NOOP("Components", "Depleted Blaze Enriched Rod"),
    QT_TRANSLATE_NOOP("Components", "Depleted Ender Pearl Enriched Rod"),
    QT_TRANSLATE_NOOP("Components", "Depleted Nether Star Enriched Rod"),
    QT_TRANSLATE_NOOP("Components", "Depleted Charcoal Enriched Rod"),
    QT_TRANSLATE_NOOP("Components", "Thorium Fuel Rod (GT)"),
    QT_TRANSLATE_NOOP("Components", "Dual Thorium Fuel Rod (GT)"),
    QT_TRANSLATE_NOOP("Components", "Quad Thorium Fuel Rod (GT)"),
    QT_TRANSLATE_NOOP("Components", "Naquadah Fuel Rod (GT)"),
    QT_TRANSLATE_NOOP("Components", "Dual Naquadah Fuel Rod (GT)"),
    QT_TRANSLATE_NOOP("Components", "Quad Naquadah Fuel Rod (GT)"),
    QT_TRANSLATE_NOOP("Components", "Coaxium Fuel Rod"),
    QT_TRANSLATE_NOOP("Components", "Dual Coaxium Fuel Rod"),
    QT_TRANSLATE_NOOP("Components", "Quad Coaxium Fuel Rod"),
    QT_TRANSLATE_NOOP("Components", "Caesium Fuel Rod"),
    QT_TRANSLATE_NOOP("Components", "Dual Caesium Fuel Rod"),
    QT_TRANSLATE_NOOP("Components", "Quad Caesium Fuel Rod"),
    QT_TRANSLATE_NOOP("Components", "Naquadah Fuel Rod (GTNH)"),
    QT_TRANSLATE_NOOP("Components", "Dual Naquadah Fuel Rod (GTNH)"),
    QT_TRANSLATE_NOOP("Components", "Quad Naquadah Fuel Rod (GTNH)"),
    QT_TRANSLATE_NOOP("Components", "Naquadria Fuel Rod (GTNH)"),
    QT_TRANSLATE_NOOP("Components", "Dual Naquadria Fuel Rod (GTNH)"),
    QT_TRANSLATE_NOOP("Components", "Quad Naquadria Fuel Rod (GTNH)"),
    QT_TRANSLATE_NOOP("Components", "Tiberium Fuel Rod (GTNH)"),
    QT_TRANSLATE_NOOP("Components", "Dual Tiberium Fuel Rod (GTNH)"),
    QT_TRANSLATE_NOOP("Components", "Quad Tiberium Fuel Rod (GTNH)"),
    QT_TRANSLATE_NOOP("Components", "The Core (GTNH)"),
    QT_TRANSLATE_NOOP("Components", "Plutonium Cell (V3 planner)"),
    QT_TRANSLATE_NOOP("Components", "Dual Plutonium Cell (V3 planner)"),
    QT_TRANSLATE_NOOP("Components", "Quad Plutonium Cell (V3 planner)"),
    QT_TRANSLATE_NOOP("Components", "Helium Coolant Cell 60k"),
    QT_TRANSLATE_NOOP("Components", "Helium Coolant Cell 180k"),
    QT_TRANSLATE_NOOP("Components", "Helium Coolant Cell 360k"),
    QT_TRANSLATE_NOOP("Components", "NaK Coolant Cell 60k"),
    QT_TRANSLATE_NOOP("Components", "NaK Coolant Cell 180k"),
    QT_TRANSLATE_NOOP("Components", "NaK Coolant Cell 360k"),
    QT_TRANSLATE_NOOP("Components", "Space Coolant Cell 180k"),
    QT_TRANSLATE_NOOP("Components", "Space Coolant Cell 360k"),
    QT_TRANSLATE_NOOP("Components", "Space Coolant Cell 540k"),
    QT_TRANSLATE_NOOP("Components", "Space Coolant Cell 1080k")
};

static const char *const kMaterialNameMarkers[] = {
    QT_TRANSLATE_NOOP("Materials", "Copper"),
    QT_TRANSLATE_NOOP("Materials", "Tin"),
    QT_TRANSLATE_NOOP("Materials", "Uranium"),
    QT_TRANSLATE_NOOP("Materials", "Iron"),
    QT_TRANSLATE_NOOP("Materials", "Diamond"),
    QT_TRANSLATE_NOOP("Materials", "Gold"),
    QT_TRANSLATE_NOOP("Materials", "Lava"),
    QT_TRANSLATE_NOOP("Materials", "Redstone"),
    QT_TRANSLATE_NOOP("Materials", "Lapis Lazuli"),
    QT_TRANSLATE_NOOP("Materials", "Coal"),
    QT_TRANSLATE_NOOP("Materials", "Rubber"),
    QT_TRANSLATE_NOOP("Materials", "Glass"),
    QT_TRANSLATE_NOOP("Materials", "Lead"),
    QT_TRANSLATE_NOOP("Materials", "Bronze"),
    QT_TRANSLATE_NOOP("Materials", "Iridium"),
    QT_TRANSLATE_NOOP("Materials", "Glowstone Dust"),
    QT_TRANSLATE_NOOP("Materials", "Distilled Water"),
    QT_TRANSLATE_NOOP("Materials", "Empty Cell"),
    QT_TRANSLATE_NOOP("Materials", "MOX Fuel"),
    QT_TRANSLATE_NOOP("Materials", "Thorium"),
    QT_TRANSLATE_NOOP("Materials", "Plutonium"),
    QT_TRANSLATE_NOOP("Materials", "Enriched Naquadah"),
    QT_TRANSLATE_NOOP("Materials", "Naquadria"),
    QT_TRANSLATE_NOOP("Materials", "Coaxium"),
    QT_TRANSLATE_NOOP("Materials", "Caesium"),
    QT_TRANSLATE_NOOP("Materials", "Tiberium"),
    QT_TRANSLATE_NOOP("Materials", "Helium"),
    QT_TRANSLATE_NOOP("Materials", "Sodium"),
    QT_TRANSLATE_NOOP("Materials", "Potassium"),
    QT_TRANSLATE_NOOP("Materials", "Lithium"),
    QT_TRANSLATE_NOOP("Materials", "Blaze Powder"),
    QT_TRANSLATE_NOOP("Materials", "Ender Pearl"),
    QT_TRANSLATE_NOOP("Materials", "Nether Star"),
    QT_TRANSLATE_NOOP("Materials", "Charcoal"),
    QT_TRANSLATE_NOOP("Materials", "Graphite"),
    QT_TRANSLATE_NOOP("Materials", "Aluminium"),
    QT_TRANSLATE_NOOP("Materials", "Beryllium")
};

static const char *const kVersionNameMarkers[] = {
    QT_TRANSLATE_NOOP("Versions", "IC2 Legacy 1.4.7–1.5.2"),
    QT_TRANSLATE_NOOP("Versions", "IC2 Exp 1.6.4"),
    QT_TRANSLATE_NOOP("Versions", "IC2 Exp 1.7.10"),
    QT_TRANSLATE_NOOP("Versions", "IC2 Exp 1.10.2"),
    QT_TRANSLATE_NOOP("Versions", "IC2 Exp 1.12.2"),
    QT_TRANSLATE_NOOP("Versions", "IC2 Classic 1.6.4"),
    QT_TRANSLATE_NOOP("Versions", "IC2 Classic 1.7.10"),
    QT_TRANSLATE_NOOP("Versions", "IC2 Classic 1.10.2–1.12.2"),
    QT_TRANSLATE_NOOP("Versions", "IC2 Classic 1.19.2"),
    QT_TRANSLATE_NOOP("Versions", "Legacy"),
    QT_TRANSLATE_NOOP("Versions", "Experimental"),
    QT_TRANSLATE_NOOP("Versions", "Classic"),
    QT_TRANSLATE_NOOP("Versions", "Classic 1.19.2")
};

struct LanguageChoice {
    const char *code;
    const char *name;
};

static const LanguageChoice kLanguageChoices[] = {
    {"ca_ES", "Català"},
    {"cs_CZ", "Čeština"},
    {"da_DK", "Dansk"},
    {"de_DE", "Deutsch"},
    {"et_EE", "Eesti"},
    {"en_GB", "English (UK)"},
    {"en_US", "English (US)"},
    {"es_ES", "Español (España)"},
    {"es_BO", "Español (Bolivia)"},
    {"fr_FR", "Français"},
    {"it_IT", "Italiano"},
    {"lv_LV", "Latviešu"},
    {"lt_LT", "Lietuvių"},
    {"hu_HU", "Magyar"},
    {"nl_NL", "Nederlands"},
    {"nb_NO", "Norsk bokmål"},
    {"pl_PL", "Polski"},
    {"pt_PT", "Português (Portugal)"},
    {"pt_BR", "Português (Brasil)"},
    {"ro_RO", "Română"},
    {"sk_SK", "Slovenčina"},
    {"sl_SI", "Slovenščina"},
    {"fi_FI", "Suomi"},
    {"sv_SE", "Svenska"},
    {"vi_VN", "Tiếng Việt"},
    {"tr_TR", "Türkçe"},
    {"nl_BE", "Nederlands (België)"},
    {"el_GR", "Ελληνικά"},
    {"bg_BG", "Български"},
    {"ru_RU", "Русский"},
    {"tt_RU", "Татарча"},
    {"uk_UA", "Українська"},
    {"mr_IN", "मराठी"},
    {"hi_IN", "हिन्दी"},
    {"bn_IN", "বাংলা"},
    {"pa_IN", "ਪੰਜਾਬੀ"},
    {"gu_IN", "ગુજરાતી"},
    {"ta_IN", "தமிழ்"},
    {"te_IN", "తెలుగు"},
    {"kn_IN", "ಕನ್ನಡ"},
    {"ml_IN", "മലയാളം"},
    {"ja_JP", "日本語"},
    {"zh_CN", "简体中文"},
    {"zh_TW", "繁體中文（台灣）"},
    {"zh_HK", "繁體中文（香港）"}
};

static QStringList languageCodes()
{
    QStringList codes;
    for (size_t i = 0; i < sizeof(kLanguageChoices) / sizeof(kLanguageChoices[0]); ++i)
        codes.append(QString::fromLatin1(kLanguageChoices[i].code));
    return codes;
}

static void touchTranslationMarkers()
{
    Q_UNUSED(kComponentNameMarkers);
    Q_UNUSED(kMaterialNameMarkers);
    Q_UNUSED(kVersionNameMarkers);
}

static QString translateComponentName(const QString &english)
{
    return QCoreApplication::translate("Components", english.toUtf8().constData());
}

static QString translateComponentName(const std::string &english)
{
    return translateComponentName(QString::fromStdString(english));
}

static QString translateMaterialName(const std::string &key)
{
    return QCoreApplication::translate("Materials", materialDisplayName(key).c_str());
}

static QString translateCoreMessage(const QString &msg)
{
    if (msg.isEmpty()) return msg;
    if (msg == "Validation: layout melts down under long simulation.")
        return QCoreApplication::translate("Core", "Validation: layout melts down under long simulation.");
    if (msg == "Validation: a component breaks during long simulation.")
        return QCoreApplication::translate("Core", "Validation: a component breaks during long simulation.");
    if (msg == "Validation: a component gets too close to overflowing.")
        return QCoreApplication::translate("Core", "Validation: a component gets too close to overflowing.");
    if (msg == "Validation: hull heat exceeds the limit.")
        return QCoreApplication::translate("Core", "Validation: hull heat exceeds the limit.");
    if (msg == "Validation: breeder rods and breeding cells must all touch each other.")
        return QCoreApplication::translate("Core", "Validation: breeder rods and breeding cells must all touch each other.");
    if (msg == "Validation: breeder needs at least one heating cell stack.")
        return QCoreApplication::translate("Core", "Validation: breeder needs at least one heating cell stack.");
    if (msg == "Validation: breeder must have more productive breeding cells than fuel rods.")
        return QCoreApplication::translate("Core", "Validation: breeder must have more productive breeding cells than fuel rods.");
    if (msg == "Validation: breeder did not hold the target temperature safely.")
        return QCoreApplication::translate("Core", "Validation: breeder did not hold the target temperature safely.");
    if (msg == "Validation: layout is not thermally stable over a long run.")
        return QCoreApplication::translate("Core", "Validation: layout is not thermally stable over a long run.");
    if (msg == "Validation: criteria not met over a long run.")
        return QCoreApplication::translate("Core", "Validation: criteria not met over a long run.");
    if (msg == "Generated layout meets the criteria.")
        return QCoreApplication::translate("Core", "Generated layout meets the criteria.");
    if (msg == "No fuel rods are available for the selected version and fuel mode.")
        return QCoreApplication::translate("Core", "No fuel rods are available for the selected version and fuel mode.");
    if (msg == "No components available.")
        return QCoreApplication::translate("Core", "No components available.");
    if (msg == "Generation cancelled; returning best validated layout.")
        return QCoreApplication::translate("Core", "Generation cancelled; returning best validated layout.");
    if (msg == "Generator did not produce a layout.")
        return QCoreApplication::translate("Core", "Generator did not produce a layout.");
    if (msg == "Not an old-style reactor code")
        return QCoreApplication::translate("Core", "Not an old-style reactor code");
    if (msg == "Reactor code is truncated")
        return QCoreApplication::translate("Core", "Reactor code is truncated");
    if (msg == "Invalid component id in reactor code")
        return QCoreApplication::translate("Core", "Invalid component id in reactor code");
    if (msg == "Invalid number in reactor code")
        return QCoreApplication::translate("Core", "Invalid number in reactor code");
    if (msg == "Unclosed parameter list")
        return QCoreApplication::translate("Core", "Unclosed parameter list");
    if (msg == "Unexpected trailing data in reactor code")
        return QCoreApplication::translate("Core", "Unexpected trailing data in reactor code");
    if (msg == "Invalid Talonius planner code")
        return QCoreApplication::translate("Core", "Invalid Talonius planner code");
    if (msg == "Invalid base64 in reactor code")
        return QCoreApplication::translate("Core", "Invalid base64 in reactor code");
    if (msg == "Unsupported exp planner code revision")
        return QCoreApplication::translate("Core", "Unsupported exp planner code revision");
    if (msg == "Empty reactor code")
        return QCoreApplication::translate("Core", "Empty reactor code");
    if (msg == "Unrecognised reactor code format")
        return QCoreApplication::translate("Core", "Unrecognised reactor code format");

    static const QRegularExpression unknownComp("^Unknown component id (\\d+) at \\((\\d+),(\\d+)\\)$");
    QRegularExpressionMatch m = unknownComp.match(msg);
    if (m.hasMatch()) {
        return QCoreApplication::translate("Core", "Unknown component id %1 at (%2,%3)")
                .arg(m.captured(1)).arg(m.captured(2)).arg(m.captured(3));
    }
    static const QRegularExpression unknownV3("^Unknown V3 component id (\\d+) at \\((\\d+),(\\d+)\\)$");
    m = unknownV3.match(msg);
    if (m.hasMatch()) {
        return QCoreApplication::translate("Core", "Unknown V3 component id %1 at (%2,%3)")
                .arg(m.captured(1)).arg(m.captured(2)).arg(m.captured(3));
    }
    static const QRegularExpression unknownExp("^Unknown exp planner component id (\\d+) at \\((\\d+),(\\d+)\\)$");
    m = unknownExp.match(msg);
    if (m.hasMatch()) {
        return QCoreApplication::translate("Core", "Unknown exp planner component id %1 at (%2,%3)")
                .arg(m.captured(1)).arg(m.captured(2)).arg(m.captured(3));
    }

    const QString noLayoutPrefix = "No layout fully satisfied the criteria. Closest attempt: ";
    if (msg.startsWith(noLayoutPrefix)) {
        return QCoreApplication::translate("Core", "No layout fully satisfied the criteria. Closest attempt: %1")
                .arg(translateCoreMessage(msg.mid(noLayoutPrefix.length())));
    }
    const QString erpPrefix = "erp format cannot represent: ";
    if (msg.startsWith(erpPrefix)) {
        return QCoreApplication::translate("Core", "erp format cannot represent: %1")
                .arg(translateComponentName(msg.mid(erpPrefix.length())));
    }
    const QString oldHexPrefix = "Old hex format cannot represent: ";
    if (msg.startsWith(oldHexPrefix)) {
        return QCoreApplication::translate("Core", "Old hex format cannot represent: %1")
                .arg(translateComponentName(msg.mid(oldHexPrefix.length())));
    }
    const QString v3Prefix = "V3 planner code cannot represent: ";
    if (msg.startsWith(v3Prefix)) {
        return QCoreApplication::translate("Core", "V3 planner code cannot represent: %1")
                .arg(translateComponentName(msg.mid(v3Prefix.length())));
    }
    return msg;
}

void GeneratorWorker::run()
{
    Generator gen(criteria,
                  [this](int percent, int evaluated, int feasibleCount) {
                      emit progress(percent, evaluated, feasibleCount);
                  },
                  [this]() { return cancelFlag.load(); });
    result = gen.run();
}

static QString fmtDouble(double v, int prec = 2)
{
    if (!std::isfinite(v)) return "∞";
    return QString::number(v, 'f', prec);
}

static QString fmtMaterial(double v)
{
    if (!std::isfinite(v)) return "0";
    QString s = QString::number(v, 'f', 2);
    if (s.contains('.')) {
        while (s.endsWith('0')) s.chop(1);
        if (s.endsWith('.')) s.chop(1);
    }
    return s;
}

static QString materialListText(const std::map<std::string, double> &recipe)
{
    std::vector<std::pair<int, std::string> > keys;
    for (std::map<std::string, double>::const_iterator it = recipe.begin(); it != recipe.end(); ++it)
        keys.push_back(std::make_pair(materialSortOrder(it->first), it->first));
    std::sort(keys.begin(), keys.end());
    QStringList parts;
    for (size_t i = 0; i < keys.size(); ++i) {
        const std::string &k = keys[i].second;
        parts << QString("%1 %2").arg(translateMaterialName(k))
                                 .arg(fmtMaterial(recipe.at(k)));
    }
    return parts.join(", ");
}

ReactorBridge::ReactorBridge(QObject *parent)
    : QObject(parent),
      m_versionIndex(-1),
      m_chambers(0),
      m_fluidMode(false),
      m_selectedComponentId(0),
      m_selectedComponentName(QCoreApplication::translate("ReactorBridge", "Eraser")),
      m_selectedStackSize(1),
      m_lastMessage(QCoreApplication::translate("ReactorBridge", "Select a brush above the grid, or use the generator.")),
      m_progress(0),
      m_generationAttempts(0),
      m_generationTotalAttempts(0),
      m_generationStatus(""),
      m_worker(nullptr),
      m_schemaSeq(0),
      m_language(),
      m_lastMessageIsDefault(true)
{
    touchTranslationMarkers();
    loadLanguagePreference();
    m_versionIndex = versionIndexByKey("exp_1_12_2");
    if (m_versionIndex < 0) m_versionIndex = 0;

    // Small, valid starter layout: one uranium rod surrounded by four heat vents.
    m_layout.chambers = m_chambers;
    m_layout.fluidMode = m_fluidMode;
    int rod = componentIdByKey("uranium_single");
    int vent = componentIdByKey("heat_vent");
    m_layout.at(1, 2).compId = rod;
    m_layout.at(0, 2).compId = vent;
    m_layout.at(2, 2).compId = vent;
    m_layout.at(1, 1).compId = vent;
    m_layout.at(1, 3).compId = vent;

    rebuildComponents();
    loadSchemas();
    simulate();
}

ReactorBridge::~ReactorBridge()
{
    if (m_worker) {
        m_worker->disconnect(this);
        m_worker->cancelFlag.store(true);
        m_worker->wait();
        delete m_worker;
        m_worker = nullptr;
    }
}

const VersionProfile* ReactorBridge::currentVersion() const
{
    const VersionProfile *v = versionByIndex(m_versionIndex);
    return v ? v : versionByIndex(0);
}

QVariantList ReactorBridge::versions() const
{
    QVariantList out;
    const auto &vs = ic2::versions();
    for (size_t i = 0; i < vs.size(); ++i) {
        const VersionProfile &p = vs[i];
        QVariantMap m;
        m["index"] = p.index;
        m["key"] = QString::fromStdString(p.key);
        m["name"] = QCoreApplication::translate("Versions", p.name.c_str());
        m["shortName"] = QString::fromStdString(p.shortName);
        m["family"] = QCoreApplication::translate("Versions", p.familyName.c_str());
        m["supportsFluid"] = p.supportsFluid;
        m["classicSteam"] = p.classicSteam;
        m["legacySteam"] = p.legacySteam;
        m["hasMox"] = p.hasMox;
        m["hasIridiumReflector"] = p.hasIridiumReflector;
        m["hasElectricVents"] = p.hasElectricVents;
        m["hasSteamVents"] = p.hasSteamVents;
        m["hasBalancers"] = p.hasBalancers;
        m["hasHeatingCell"] = p.hasHeatingCell;
        m["hasDepletedIsotope"] = p.hasDepletedIsotope;
        m["hasLithium"] = p.hasLithium;
        m["enrichedVersion"] = p.enrichedVersion;
        m["rodLife"] = p.rodLife;
        m["moxLife"] = p.moxLife;
        m["fluidModifier"] = p.fluidModifier;
        m["tier"] = p.tier;
        m["twoPass"] = p.twoPass;
        out.append(m);
    }
    return out;
}

QStringList ReactorBridge::versionNames() const
{
    QStringList out;
    const auto &vs = ic2::versions();
    for (size_t i = 0; i < vs.size(); ++i)
        out.append(QCoreApplication::translate("Versions", vs[i].name.c_str()));
    return out;
}

QString ReactorBridge::statsTextFor(const ComponentSpec &spec) const
{
    const VersionProfile *ver = currentVersion();
    switch (spec.cat) {
    case CompCategory::Fuel: {
        FuelStats fs = fuelStatsFor(spec, *ver);
        QString s = fs.rods == 1
                ? tr("%1 rod · durability %2s · %3 output/pulse · heat ×%4")
                      .arg(fs.rods)
                      .arg(fs.durability)
                      .arg(fmtDouble(fs.energyPerPulse * ver->euMultiplier, 2))
                      .arg(fmtDouble(fs.heatModifier, 2))
                : tr("%1 rods · durability %2s · %3 output/pulse · heat ×%4")
                      .arg(fs.rods)
                      .arg(fs.durability)
                      .arg(fmtDouble(fs.energyPerPulse * ver->euMultiplier, 2))
                      .arg(fmtDouble(fs.heatModifier, 2));
        if (fs.moxStyle) s += tr(" · MOX (scales with hull heat)");
        if (fs.rayPulse) s += tr(" · row/column ray pulse");
        else if (fs.pulseArea == 8) s += tr(" · 8-neighbour");
        if (fs.pulseRate > 1) s += tr(" · %1 pulses/tick").arg(fs.pulseRate);
        if (fs.connectionPulses > 1) s += tr(" · %1 heat pulses per connection").arg(fs.connectionPulses);
        return s;
    }
    case CompCategory::Reflector: {
        const bool bounce = ver->reflectorBounce;
        const QString mode = bounce ? tr("bounces source pulse") : tr("flat +1 output");
        if (spec.isIridium) {
            int life = effectiveReflectorLife(spec, *ver);
            if (life <= 0) return tr("Reflects pulses (%1) · infinite durability").arg(mode);
            return tr("Reflects pulses (%1) · durability %2 · stops when exhausted").arg(mode).arg(life);
        }
        return tr("Reflects pulses (%1) · durability %2").arg(mode).arg(effectiveReflectorLife(spec, *ver));
    }
    case CompCategory::Coolant:
        return tr("Stores %1 heat").arg(effectiveCapacity(spec, *ver));
    case CompCategory::Vent: {
        QString kind = spec.electricVent ? tr("Electric vent") : (spec.steamVent ? tr("Steam vent") : tr("Heat vent"));
        return tr("%1 · buffer %2 · self %3 · hull draw %4")
                .arg(kind).arg(effectiveCapacity(spec, *ver))
                .arg(effectiveSelfVent(spec, *ver)).arg(effectiveReactorVent(spec, *ver));
    }
    case CompCategory::ComponentVent:
        return tr("Cools all 4 neighbours by %1 heat/RT").arg(spec.sideVent);
    case CompCategory::HeatPump:
        return tr("Transfers up to 72 heat/RT per side (pull down/-x, push up/+x by default)");
    case CompCategory::Exchanger:
        return tr("Heat exchanger · buffer %1 · side %2 · hull %3")
                .arg(effectiveCapacity(spec, *ver)).arg(spec.switchSide).arg(spec.switchReactor);
    case CompCategory::Plating:
        return tr("+%1 max hull heat · HEM ×%2 · explosion ×%3")
                .arg(spec.maxHeatAdd).arg(fmtDouble(spec.hemMod, 2)).arg(fmtDouble(spec.explosionMod, 2));
    case CompCategory::Condensator:
        if (ver->family == Family::Experimental)
            return tr("Absorbs %1 heat (cannot give it back)").arg(effectiveCapacity(spec, *ver));
        return tr("Absorbs %1 heat and can release it again").arg(effectiveCapacity(spec, *ver));
    case CompCategory::DepletedIsotope: {
        int life = effectiveDepletedLife(spec, *ver);
        int mode = effectiveDepletedMode(spec, *ver);
        int denom = (mode == 3) ? 1000 : 3000;
        if (isEnrichedDepletedRod(spec)) {
            return tr("Breeds back to re-enriched rod while pulsed · durability %1 · 1 + hull/%2 per pulse")
                    .arg(life).arg(denom);
        }
        return tr("Breeds while pulsed · durability %1 · 1 + hull/%2 per pulse").arg(life).arg(denom);
    }
    case CompCategory::Lithium:
        return tr("Breeds Tritium while pulsed · durability 10000 · 1 + hull/3000 per pulse");
    case CompCategory::HeatingCell:
        if (ver->family == Family::Legacy || ver->family == Family::Experimental ||
            (ver->family == Family::Classic && ver->enrichedVersion < 2)) {
            return tr("Stackable up to 64 · heats adjacent storages while hull < 1000 × stack (use a heat exchanger to heat the hull)");
        }
        return tr("Stackable up to 64 · adds stackSize heat/RT to the hull while hull < 1000 × stack");
    default:
        return "";
    }
}

void ReactorBridge::rebuildComponents()
{
    m_components.clear();
    const VersionProfile *ver = currentVersion();
    const auto &comps = ic2::components();
    for (size_t i = 1; i < comps.size(); ++i) {
        const ComponentSpec &s = comps[i];
        if (!componentAvailable(s, *ver)) continue;
        QVariantMap m;
        m["id"] = s.id;
        m["key"] = QString::fromStdString(s.key);
        m["icon"] = QString::fromStdString(s.key);
        m["name"] = translateComponentName(s.name);
        m["shortName"] = QString::fromStdString(s.shortName);
        m["color"] = QString::fromStdString(s.color);
        m["category"] = QString::fromStdString(categoryName(s.cat));
        m["statsText"] = statsTextFor(s);
        m["rods"] = s.rods;
        m["capacity"] = effectiveCapacity(s, *ver);
        m["durability"] = effectiveDurability(s, *ver);
        m["selfVent"] = effectiveSelfVent(s, *ver);
        m["reactorVent"] = effectiveReactorVent(s, *ver);
        m["sideVent"] = s.sideVent;
        m["switchSide"] = s.switchSide;
        m["switchReactor"] = s.switchReactor;
        m["maxHeatAdd"] = s.maxHeatAdd;
        m_components.append(m);
    }
}

QString ReactorBridge::formatTicks(double ticks) const
{
    if (ticks < 0.0 || ticks > 1e16 || !std::isfinite(ticks)) return "∞";
    long long sec = (long long)std::floor(ticks + 0.5);
    if (sec <= 0) return tr("0s");
    long long d = sec / 86400; sec %= 86400;
    long long h = sec / 3600; sec %= 3600;
    long long m = sec / 60; sec %= 60;
    if (d > 0) return tr("%1d %2h %3m").arg(d).arg(h).arg(m);
    if (h > 0) return tr("%1h %2m %3s").arg(h).arg(m).arg(sec);
    if (m > 0) return tr("%1m %2s").arg(m).arg(sec);
    return tr("%1s").arg(sec);
}

void ReactorBridge::simulate()
{
    const VersionProfile *ver = currentVersion();
    m_layout.chambers = m_chambers;
    m_layout.fluidMode = m_fluidMode;

    ReactorSim sim(m_layout, *ver, m_fluidMode, true, -1, m_layout.recycleBreeding);
    m_sim = sim.run(3000, true, 100);
    rebuildGrid();
    rebuildDetailsAndStats();
    emit gridChanged();
    emit statsChanged();
}

void ReactorBridge::rebuildGrid()
{
    m_grid.clear();
    int width = 3 + m_chambers;
    int reportIndex[54];
    for (int i = 0; i < 54; ++i) reportIndex[i] = -1;
    for (size_t i = 0; i < m_sim.cells.size(); ++i) {
        const CellReport &r = m_sim.cells[i];
        int idx = r.y * 9 + r.x;
        if (idx >= 0 && idx < 54) reportIndex[idx] = (int)i;
    }

    for (int y = 0; y < 6; ++y) {
        for (int x = 0; x < width; ++x) {
            const LayoutCell &lc = m_layout.at(x, y);
            const ComponentSpec *spec = componentById(lc.compId);
            QVariantMap m;
            m["x"] = x;
            m["y"] = y;
            m["compId"] = lc.compId;
            m["broken"] = false;
            m["inactive"] = false;
            m["shortName"] = "";
            m["icon"] = "";
            m["name"] = "";
            m["color"] = "#2a2f36";
            m["category"] = "";
            m["stackSize"] = lc.stackSize > 0 ? lc.stackSize : 1;
            m["barFraction"] = 0.0;
            m["heat"] = 0;
            m["maxHeat"] = 0;
            m["damage"] = 0;
            m["maxDamage"] = 0;
            m["lifetimeTicks"] = -1.0;
            if (spec) {
                m["shortName"] = QString::fromStdString(spec->shortName);
                m["icon"] = QString::fromStdString(spec->key);
                m["name"] = translateComponentName(spec->name);
                m["color"] = QString::fromStdString(spec->color);
                m["category"] = QString::fromStdString(categoryName(spec->cat));
                if (!componentActive(*spec, *currentVersion(), m_fluidMode)) {
                    m["inactive"] = true;
                    m["barFraction"] = 0.0;
                    m_grid.append(m);
                    continue;
                }
                int ri = reportIndex[y * 9 + x];
                if (ri >= 0) {
                    const CellReport &r = m_sim.cells[ri];
                    m["heat"] = r.heat;
                    m["maxHeat"] = r.maxHeat;
                    m["damage"] = r.damage;
                    m["maxDamage"] = r.maxDamage;
                    m["heatRate"] = r.heatRate;
                    m["damageRate"] = r.damageRate;
                    m["lifetimeTicks"] = r.lifetimeTicks;
                    double frac = 0.0;
                    if (r.maxHeat > 0) frac = (double)r.heat / (double)r.maxHeat;
                    else if (r.maxDamage > 0) frac = (double)r.damage / (double)r.maxDamage;
                    if (frac < 0.0) frac = 0.0;
                    if (frac > 1.0) frac = 1.0;
                    m["barFraction"] = frac;
                } else {
                    m["broken"] = true;
                    m["barFraction"] = 1.0;
                }
            }
            m_grid.append(m);
        }
    }
}

void ReactorBridge::rebuildDetailsAndStats()
{
    m_details.clear();
    const VersionProfile *curVer = currentVersion();
    std::map<std::string, double> materialTotals;
    for (int y = 0; y < 6; ++y) {
        for (int x = 0; x < 3 + m_chambers; ++x) {
            const LayoutCell &lc = m_layout.at(x, y);
            const ComponentSpec *spec = componentById(lc.compId);
            if (!spec) continue;
            if (!componentActive(*spec, *curVer, m_fluidMode)) continue;
            std::map<std::string, double> r = componentMaterialRecipe(*spec, *curVer, lc.stackSize);
            for (std::map<std::string, double>::const_iterator it = r.begin(); it != r.end(); ++it)
                materialTotals[it->first] += it->second;
        }
    }
    for (size_t i = 0; i < m_sim.cells.size(); ++i) {
        const CellReport &r = m_sim.cells[i];
        QVariantMap m;
        m["x"] = r.x;
        m["y"] = r.y;
        m["name"] = translateComponentName(r.name);
        m["shortName"] = QString::fromStdString(r.shortName);
        m["icon"] = QString::fromStdString(r.key);
        m["color"] = QString::fromStdString(r.color);
        m["category"] = QString::fromStdString(r.category);
        m["heat"] = r.heat;
        m["maxHeat"] = r.maxHeat;
        m["damage"] = r.damage;
        m["maxDamage"] = r.maxDamage;
        m["stackSize"] = r.stackSize;
        m["heatText"] = r.maxHeat > 0 ? QString("%1 / %2").arg(r.heat).arg(r.maxHeat) : QString();
        m["damageText"] = r.maxDamage > 0 ? QString("%1 / %2").arg(r.damage).arg(r.maxDamage) : QString();
        m["heatRateText"] = r.maxHeat > 0 ? QString("%1 /RT").arg(fmtDouble(r.heatRate, 2)) : QString();
        m["damageRateText"] = r.maxDamage > 0 ? QString("%1 /RT").arg(fmtDouble(r.damageRate, 3)) : QString();
        m["lifetimeText"] = formatTicks(r.lifetimeTicks);
        const ComponentSpec *rspec = componentById(r.compId);
        if (rspec) {
            std::map<std::string, double> rr = componentMaterialRecipe(*rspec, *curVer, r.stackSize);
            m["materialsText"] = materialListText(rr);
        } else {
            m["materialsText"] = QString();
        }
        m_details.append(m);
    }

    m_materials.clear();
    {
        std::vector<std::pair<int, std::string> > keys;
        for (std::map<std::string, double>::const_iterator it = materialTotals.begin();
             it != materialTotals.end(); ++it)
            keys.push_back(std::make_pair(materialSortOrder(it->first), it->first));
        std::sort(keys.begin(), keys.end());
        for (size_t i = 0; i < keys.size(); ++i) {
            const std::string &k = keys[i].second;
            QVariantMap mm;
            mm["key"] = QString::fromStdString(k);
            mm["name"] = QString::fromStdString(materialDisplayName(k));
            mm["amount"] = materialTotals[k];
            mm["amountText"] = fmtMaterial(materialTotals[k]);
            m_materials.append(mm);
        }
    }

    QVariantMap s;
    s["euPerTick"] = m_sim.euPerTick;
    s["euPerTickText"] = fmtDouble(m_sim.euPerTick, 2);
    QString primaryText;
    QString primaryUnit;
    if (m_sim.euPerTick > 0.0001) {
        primaryText = fmtDouble(m_sim.euPerTick, 2) + " Eu/t";
        primaryUnit = "Eu/t";
    } else if (m_sim.hotCoolantPerTick > 0.0001) {
        primaryText = tr("%1 mB/t hot coolant").arg(fmtDouble(m_sim.hotCoolantPerTick, 1));
        primaryUnit = "mB/t";
    } else if (m_sim.steamPerTick > 0.0001) {
        primaryText = tr("%1 mB/t steam").arg(fmtDouble(m_sim.steamPerTick, 1));
        primaryUnit = "mB/t";
    } else {
        primaryText = fmtDouble(m_sim.euPerTick, 2) + " Eu/t";
        primaryUnit = "Eu/t";
    }
    s["primaryOutputText"] = primaryText;
    s["primaryOutputUnit"] = primaryUnit;
    s["outputUnitsPerTick"] = m_sim.outputUnitsPerTick;
    s["heatGeneratedPerTick"] = m_sim.heatGeneratedPerTick;
    s["heatGeneratedText"] = fmtDouble(m_sim.heatGeneratedPerTick, 1) + " /RT";
    s["hullHeatEnd"] = m_sim.hullHeatEnd;
    s["hullHeatMax"] = m_sim.hullHeatMax;
    s["hullHeatEndInt"] = (int)std::floor(m_sim.hullHeatEnd + 0.5);
    s["hullHeatMaxInt"] = (int)std::floor(m_sim.hullHeatMax + 0.5);
    s["hullCapacity"] = m_sim.hullCapacity;
    s["hullCapacityInt"] = (int)std::floor(m_sim.hullCapacity + 0.5);
    s["hullPct"] = m_sim.hullCapacity > 0 ? (m_sim.hullHeatEnd * 100.0 / m_sim.hullCapacity) : 0.0;
    s["maxHullPct"] = m_sim.maxHullPct;
    s["hullHeatText"] = QString("%1 / %2")
            .arg((int)std::floor(m_sim.hullHeatEnd + 0.5))
            .arg((int)std::floor(m_sim.hullCapacity + 0.5));
    s["hullHeatRate"] = m_sim.hullHeatRate;
    s["hullHeatRateText"] = fmtDouble(m_sim.hullHeatRate, 3) + " /RT";
    s["stable"] = m_sim.stable;
    s["stableHull"] = m_sim.stableHull;
    s["stableComponents"] = m_sim.stableComponents;
    s["meltdown"] = m_sim.meltdown;
    s["meltdownTick"] = m_sim.meltdownTick;
    s["componentBroken"] = m_sim.componentBroken;
    s["firstBreakName"] = translateComponentName(m_sim.firstBreakName);
    s["fuelItems"] = m_sim.fuelItems;
    s["fuelElements"] = m_sim.fuelElements;
    s["fuelLifeTicks"] = m_sim.fuelLifeTicks;
    s["fuelLifeText"] = formatTicks(m_sim.fuelLifeTicks);
    s["componentLifeTicks"] = m_sim.componentLifeTicks;
    s["componentLifeText"] = formatTicks(m_sim.componentLifeTicks);
    s["componentLifeName"] = translateComponentName(m_sim.componentLifeName);
    s["totalEuPerFuelCycle"] = m_sim.totalEuPerFuelCycle;
    s["totalEuText"] = fmtDouble(m_sim.totalEuPerFuelCycle, 0);
    QString totalUnit = primaryUnit;
    if (totalUnit == "Eu/t") totalUnit = "Eu";
    else if (totalUnit == "mB/t") totalUnit = "mB";
    s["totalOutputText"] = fmtDouble(m_sim.totalEuPerFuelCycle, 0) + " " + totalUnit;
    s["efficiency"] = m_sim.efficiency;
    s["efficiencyText"] = tr("%1 per rod").arg(fmtDouble(m_sim.efficiency, 2) + " " + primaryUnit);
    s["explosionPower"] = m_sim.explosionPower;
    s["explosionPowerText"] = fmtDouble(m_sim.explosionPower, 1);
    s["hotCoolantPerTick"] = m_sim.hotCoolantPerTick;
    s["hotCoolantText"] = fmtDouble(m_sim.hotCoolantPerTick, 1) + " mB/t";
    s["steamPerTick"] = m_sim.steamPerTick;
    s["steamText"] = fmtDouble(m_sim.steamPerTick, 1) + " mB/t";
    s["huPerTick"] = m_sim.huPerTick;
    s["ticksSimulated"] = m_sim.ticksSimulated;
    s["initialHullHeat"] = m_sim.initialHullHeat;
    s["fluidMode"] = m_sim.fluidMode;
    s["steamMode"] = m_sim.steamMode;
    s["componentCount"] = m_layout.componentCount();
    s["breedingCells"] = m_sim.breedingCells;
    s["breedingPulsesPerTick"] = m_sim.breedingPulsesPerTick;
    s["breedingProgressPerTick"] = m_sim.breedingProgressPerTick;
    s["breedingCyclesPerTick"] = m_sim.breedingCyclesPerTick;
    s["breedingProgressText"] = fmtDouble(m_sim.breedingProgressPerTick, 2) + " pts/RT";
    s["breedingPulsesText"] = fmtDouble(m_sim.breedingPulsesPerTick, 2) + " /RT";
    s["breedingCyclesText"] = fmtDouble(m_sim.breedingCyclesPerTick, 3) + " /RT";
    s["isBreeder"] = m_sim.breedingCells > 0;
    int heatingCells = 0;
    int heatingStackTotal = 0;
    int heatingStackMax = 0;
    int hullCap = 10000;
    for (int y = 0; y < 6; ++y) {
        for (int x = 0; x < 3 + m_chambers; ++x) {
            const LayoutCell &lc = m_layout.at(x, y);
            const ComponentSpec *sp = componentById(lc.compId);
            if (!sp) continue;
            if (sp->cat == CompCategory::HeatingCell) {
                if (!componentActive(*sp, *currentVersion(), m_fluidMode)) continue;
                ++heatingCells;
                int st = lc.stackSize > 0 ? lc.stackSize : 1;
                heatingStackTotal += st;
                if (st > heatingStackMax) heatingStackMax = st;
            } else if (sp->cat == CompCategory::Plating) {
                hullCap += sp->maxHeatAdd;
            }
        }
    }
    s["heatingCells"] = heatingCells;
    s["heatingStackTotal"] = heatingStackTotal;
    s["heatingStackMax"] = heatingStackMax;
    int heatTarget = 1000 * heatingStackMax;
    double heatTargetPct = hullCap > 0 ? heatTarget * 100.0 / hullCap : 0.0;
    const VersionProfile *hv = currentVersion();
    bool hullHeating = hv && (hv->family == Family::Classic1192 ||
                              (hv->family == Family::Classic && hv->enrichedVersion >= 2));
    bool indirectHeating = hv && hv->hasHeatingCell && !hullHeating;
    if (heatingCells <= 0) {
        s["heatingTargetText"] = QString();
    } else if (hullHeating) {
        s["heatingTargetText"] = tr("%1 hull heat (%2% of %3)")
                .arg(heatTarget).arg(fmtDouble(heatTargetPct, 1)).arg(hullCap);
    } else if (indirectHeating) {
        s["heatingTargetText"] = tr("%1 hull target via heat exchangers (%2% of %3)")
                .arg(heatTarget).arg(fmtDouble(heatTargetPct, 1)).arg(hullCap);
    } else {
        s["heatingTargetText"] = tr("%1 heat into adjacent storages").arg(heatTarget);
    }

    QString status;
    bool ok = true;
    if (m_sim.meltdown) {
        status = tr("MELTDOWN at tick %1").arg(m_sim.meltdownTick);
        ok = false;
    } else if (!m_sim.stableHull) {
        status = tr("Hull heating (%1 heat/RT)").arg(fmtDouble(m_sim.hullHeatRate, 3));
        ok = false;
    } else if (m_sim.componentBroken) {
        status = tr("Component destroyed: %1").arg(translateComponentName(m_sim.firstBreakName));
        ok = false;
    } else if (!m_sim.stableComponents) {
        status = tr("Component heat is still rising");
        ok = false;
    } else {
        status = tr("Stable equilibrium");
    }
    s["status"] = status;
    s["statusOk"] = ok;

    m_statsMap = s;
}

void ReactorBridge::resetSelectedBrushIfUnavailable()
{
    if (m_selectedComponentId == 0) return;
    const ComponentSpec *s = componentById(m_selectedComponentId);
    if (s && componentAvailable(*s, *currentVersion())) return;
    m_selectedComponentId = 0;
    m_selectedComponentName = tr("Eraser");
    emit selectedComponentChanged();
}

void ReactorBridge::setVersionIndex(int idx)
{
    const auto &vs = ic2::versions();
    if (idx < 0) idx = 0;
    if (idx >= (int)vs.size()) idx = (int)vs.size() - 1;
    if (idx == m_versionIndex) return;
    m_versionIndex = idx;
    emit versionIndexChanged();
    rebuildComponents();
    emit componentsChanged();
    resetSelectedBrushIfUnavailable();
    if (m_fluidMode && !currentVersion()->supportsFluid) {
        m_fluidMode = false;
        m_layout.fluidMode = false;
        emit fluidModeChanged();
    }
    simulate();
}

void ReactorBridge::setChambers(int c)
{
    if (c < 0) c = 0;
    if (c > 6) c = 6;
    if (c == m_chambers) return;
    m_chambers = c;
    int width = 3 + c;
    for (int y = 0; y < 6; ++y) {
        for (int x = width; x < 9; ++x) {
            m_layout.at(x, y) = LayoutCell();
        }
    }
    m_layout.chambers = c;
    emit chambersChanged();
    simulate();
}

void ReactorBridge::setFluidMode(bool b)
{
    if (b && !currentVersion()->supportsFluid) return;
    if (b == m_fluidMode) return;
    m_fluidMode = b;
    m_layout.fluidMode = b;
    emit fluidModeChanged();
    simulate();
}

bool ReactorBridge::selectedStackable() const
{
    const ComponentSpec *s = componentById(m_selectedComponentId);
    return s && s->cat == CompCategory::HeatingCell;
}

void ReactorBridge::setSelectedStackSize(int stack)
{
    if (stack < 1) stack = 1;
    if (stack > 64) stack = 64;
    if (stack == m_selectedStackSize) return;
    m_selectedStackSize = stack;
    emit selectedStackSizeChanged();
}

void ReactorBridge::setSelectedComponentId(int id)
{
    const ComponentSpec *cand = id != 0 ? componentById(id) : nullptr;
    if (id != 0 && (!cand || !componentAvailable(*cand, *currentVersion()))) id = 0;
    if (id == m_selectedComponentId) return;
    m_selectedComponentId = id;
    if (id == 0) m_selectedComponentName = tr("Eraser");
    else m_selectedComponentName = translateComponentName(componentById(id)->name);
    // Keep the chosen stack size when switching back to a heating cell; it is
    // ignored for non-stackable brushes.
    emit selectedComponentChanged();
}

void ReactorBridge::setLastMessage(const QString &msg)
{
    if (msg == m_lastMessage) return;
    m_lastMessage = msg;
    m_lastMessageIsDefault = false;
    emit lastMessageChanged();
}

void ReactorBridge::paintCell(int x, int y)
{
    if (x < 0 || x >= 3 + m_chambers || y < 0 || y >= 6) return;
    if (selectedStackable()) setCellStack(x, y, m_selectedComponentId, m_selectedStackSize);
    else setCell(x, y, m_selectedComponentId);
}

void ReactorBridge::setCell(int x, int y, int compId)
{
    setCellStack(x, y, compId, 1);
}

void ReactorBridge::setCellStack(int x, int y, int compId, int stackSize)
{
    if (x < 0 || x >= 3 + m_chambers || y < 0 || y >= 6) return;
    const ComponentSpec *spec = componentById(compId);
    if (compId != 0 && (!spec || !componentActive(*spec, *currentVersion(), m_fluidMode))) {
        compId = 0;
        spec = nullptr;
    }
    LayoutCell &lc = m_layout.at(x, y);
    lc = LayoutCell();
    lc.compId = compId;
    if (spec && spec->cat == CompCategory::HeatingCell) {
        if (stackSize < 1) stackSize = 1;
        if (stackSize > 64) stackSize = 64;
        lc.stackSize = stackSize;
    }
    simulate();
}

void ReactorBridge::clearCell(int x, int y)
{
    setCell(x, y, 0);
}

void ReactorBridge::clearGrid()
{
    m_layout = Layout();
    m_layout.chambers = m_chambers;
    m_layout.fluidMode = m_fluidMode;
    setLastMessage(tr("Grid cleared."));
    simulate();
}

QVariantMap ReactorBridge::importToken(const QString &token)
{
    QVariantMap res;
    const VersionProfile *ver = currentVersion();
    TokenParseResult p = parseToken(token.toStdString(), *ver);
    if (!p.ok) {
        res["ok"] = false;
        res["error"] = p.error.empty()
                ? tr("Invalid reactor code")
                : translateCoreMessage(QString::fromStdString(p.error));
        return res;
    }
    m_layout = p.layout;
    m_layout.chambers = qBound(0, m_layout.chambers, 6);
    m_chambers = m_layout.chambers;
    m_fluidMode = m_layout.fluidMode && ver->supportsFluid;
    m_layout.fluidMode = m_fluidMode;
    emit chambersChanged();
    emit fluidModeChanged();

    QStringList warns;
    for (size_t i = 0; i < p.warnings.size(); ++i)
        warns.append(translateCoreMessage(QString::fromStdString(p.warnings[i])));
    simulate();
    QString msg = tr("Loaded %1 token").arg(QString::fromStdString(p.format));
    if (!warns.isEmpty()) msg += tr(" (with warnings: %1)").arg(warns.join("; "));
    setLastMessage(msg);

    res["ok"] = true;
    res["format"] = QString::fromStdString(p.format);
    res["warnings"] = warns.join("; ");
    res["chambers"] = m_chambers;
    res["fluidMode"] = m_fluidMode;
    return res;
}

QVariantMap ReactorBridge::exportToken(const QString &format)
{
    QVariantMap res;
    const VersionProfile *ver = currentVersion();
    QString f = format.toLower();
    TokenExportResult r;
    if (f == "erp") r = exportErpCode(m_layout, *ver);
    else if (f == "old" || f == "hex") r = exportOldCode(m_layout, *ver);
    else if (f == "v3" || f == "talonius") r = exportV3Code(m_layout, *ver);
    else {
        res["ok"] = false;
        res["error"] = tr("Unknown token format");
        return res;
    }
    res["ok"] = r.ok;
    res["code"] = QString::fromStdString(r.code);
    res["error"] = r.error.empty() ? QString() : translateCoreMessage(QString::fromStdString(r.error));
    return res;
}

int ReactorBridge::attemptsForEffort(int effort) const
{
    return ic2::Generator::totalEvaluationsForEffort(effort);
}

int ReactorBridge::restartsForEffort(int effort) const
{
    return ic2::Generator::restartsForEffort(effort);
}

QStringList ReactorBridge::fuelModes(int versionIndex) const
{
    const VersionProfile *v = versionByIndex(versionIndex);
    if (!v) v = currentVersion();
    QStringList out;
    out << "uranium";
    if (v->hasMox) out << "mox";
    out << "any";
    if (v->enrichedVersion != 0) {
        out << "redstone" << "blaze" << "ender" << "netherstar" << "charcoal";
    }
    return out;
}

void ReactorBridge::generate(const QVariantMap &criteria)
{
    if (m_worker) {
        setLastMessage(tr("Generation is already running."));
        return;
    }
    GeneratorCriteria c;
    c.versionIndex = criteria.value("versionIndex", m_versionIndex).toInt();
    if (!versionByIndex(c.versionIndex)) c.versionIndex = m_versionIndex;
    c.chambers = criteria.value("chambers", m_chambers).toInt();
    if (c.chambers < 0) c.chambers = 0;
    if (c.chambers > 6) c.chambers = 6;
    c.objective = criteria.value("objective", "max_eu").toString().toStdString();
    c.targetEu = criteria.value("targetEu", 0.0).toDouble();
    c.minEu = criteria.value("minEu", 0.0).toDouble();
    c.maxHullPct = criteria.value("maxHullPct", 80.0).toDouble();
    c.requireStable = criteria.value("requireStable", true).toBool();
    c.requireNoBreak = criteria.value("requireNoBreak", false).toBool();
    c.maxFuelItems = criteria.value("maxFuelItems", 0).toInt();
    c.fuelMode = criteria.value("fuelMode", "uranium").toString().toStdString();
    c.allowReflectors = criteria.value("allowReflectors", false).toBool();
    c.allowCooling = criteria.value("allowCooling", true).toBool();
    c.allowElectricVents = criteria.value("allowElectricVents", true).toBool();
    c.allowHeatingCells = criteria.value("allowHeatingCells", false).toBool();
    c.allowBreedingCells = criteria.value("allowBreedingCells", false).toBool();
    c.allowCondensators = criteria.value("allowCondensators", true).toBool();
    c.allowPlatings = criteria.value("allowPlatings", false).toBool();
    c.fluidMode = criteria.value("fluidMode", false).toBool();
    c.effort = criteria.value("effort", 1).toInt();
    if (c.effort < 0) c.effort = 0;
    if (c.effort > 4) c.effort = 4;
    c.seed = (unsigned int)criteria.value("seed", 0).toUInt();

    m_pendingCriteria = c;
    m_progress = 0;
    m_generationAttempts = 0;
    m_generationTotalAttempts = ic2::Generator::totalEvaluationsForEffort(c.effort);
    m_generationStatus = tr("Generating...");
    emit generationProgressChanged();
    emit generationAttemptsChanged();
    emit generationTotalAttemptsChanged();
    emit generationStatusChanged();

    m_worker = new GeneratorWorker(this);
    m_worker->criteria = c;
    connect(m_worker, &GeneratorWorker::progress, this,
            [this](int percent, int evaluatedCount, int feasibleCount) {
                (void)feasibleCount;
                if (percent < 0) percent = 0;
                if (percent > 100) percent = 100;
                if (percent != m_progress) {
                    m_progress = percent;
                    emit generationProgressChanged();
                }
                if (evaluatedCount != m_generationAttempts) {
                    m_generationAttempts = evaluatedCount;
                    emit generationAttemptsChanged();
                }
            });
    connect(m_worker, &QThread::finished, this, &ReactorBridge::onWorkerFinished);
    emit generatingChanged();
    m_worker->start();
}

void ReactorBridge::cancelGeneration()
{
    if (!m_worker) return;
    m_worker->cancelFlag.store(true);
    m_generationStatus = tr("Cancelling...");
    emit generationStatusChanged();
}

void ReactorBridge::onWorkerFinished()
{
    if (!m_worker) return;
    m_worker->wait();
    GeneratorResult result = m_worker->result;
    GeneratorCriteria criteria = m_pendingCriteria;
    m_worker->deleteLater();
    m_worker = nullptr;
    emit generatingChanged();
    m_progress = 100;
    m_generationAttempts = result.evaluated;
    emit generationProgressChanged();
    emit generationAttemptsChanged();

    if (result.ok) {
        applyGeneratedResult(result, criteria);
        QString objLabel = QString::fromStdString(criteria.objective);
        if (criteria.objective == "max_eu") objLabel = tr("Max Eu/t");
        else if (criteria.objective == "efficiency") objLabel = tr("Efficiency");
        else if (criteria.objective == "target_eu") objLabel = tr("Target Eu/t");
        else if (criteria.objective == "min_fuel") objLabel = tr("Min fuel");
        else if (criteria.objective == "enrichment") objLabel = tr("Enrichment");
        QString title = tr("Generated · %1 · %2")
                .arg(objLabel, QString::fromStdString(currentVersion()->shortName));
        addSchemaEntry(result.layout, result.stats, *currentVersion(), "generated", title);
    }
    QString msg = translateCoreMessage(QString::fromStdString(result.message));
    if (result.evaluated > 0) {
        msg += tr(" (%1 attempts)").arg(result.evaluated);
    }
    m_generationStatus = msg;
    emit generationStatusChanged();
    setLastMessage(msg);
    emit generationFinished(result.ok && result.feasible, msg);
}

void ReactorBridge::applyGeneratedResult(const GeneratorResult &result,
                                         const GeneratorCriteria &criteria)
{
    const auto &vs = ic2::versions();
    int vi = criteria.versionIndex;
    if (vi < 0) vi = 0;
    if (vi >= (int)vs.size()) vi = (int)vs.size() - 1;
    bool verChanged = (vi != m_versionIndex);
    bool chChanged = (result.layout.chambers != m_chambers);
    bool flChanged = (criteria.fluidMode != m_fluidMode);

    m_versionIndex = vi;
    m_chambers = result.layout.chambers;
    if (m_chambers < 0) m_chambers = 0;
    if (m_chambers > 6) m_chambers = 6;
    m_fluidMode = criteria.fluidMode && currentVersion()->supportsFluid;
    m_layout = result.layout;
    m_layout.chambers = m_chambers;
    m_layout.fluidMode = m_fluidMode;
    m_layout.initialHullHeat = 0;
    m_sim = result.stats;

    if (verChanged) {
        rebuildComponents();
        emit versionIndexChanged();
        emit componentsChanged();
        resetSelectedBrushIfUnavailable();
    }
    if (chChanged) emit chambersChanged();
    if (flChanged) emit fluidModeChanged();
    rebuildGrid();
    rebuildDetailsAndStats();
    emit gridChanged();
    emit statsChanged();
}

void ReactorBridge::runSimulation()
{
    simulate();
}

void ReactorBridge::setGeneratorSettings(const QVariantMap &settings)
{
    if (settings == m_generatorSettings) return;
    m_generatorSettings = settings;
    emit generatorSettingsChanged();
}

QString ReactorBridge::schemaFilePath() const
{
    QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    if (dir.isEmpty()) dir = QDir::homePath() + "/.local/share/fi.ponipoika/harbour-ic2reactorplanner";
    QDir().mkpath(dir);
    return dir + "/schemas.json";
}

QString ReactorBridge::configFilePath() const
{
    QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    if (dir.isEmpty()) dir = QDir::homePath() + "/.local/share/fi.ponipoika/harbour-ic2reactorplanner";
    QDir().mkpath(dir);
    return dir + "/config.json";
}

void ReactorBridge::loadLanguagePreference()
{
    m_language.clear();
    QFile f(configFilePath());
    if (!f.open(QIODevice::ReadOnly)) return;
    const QByteArray data = f.readAll();
    f.close();
    const QJsonDocument doc = QJsonDocument::fromJson(data);
    if (!doc.isObject()) return;
    const QString stored = doc.object().value("language").toString();
    if (languageCodes().contains(stored)) m_language = stored;
}

bool ReactorBridge::saveLanguagePreference()
{
    const QString path = configFilePath();
    QJsonObject root;
    QFile in(path);
    if (in.open(QIODevice::ReadOnly)) {
        const QJsonDocument doc = QJsonDocument::fromJson(in.readAll());
        in.close();
        if (doc.isObject()) root = doc.object();
    }
    if (m_language.isEmpty()) {
        root.remove("language");
        if (root.isEmpty()) {
            if (QFile::exists(path)) QFile::remove(path);
            return true;
        }
    } else {
        root["language"] = m_language;
    }
    QSaveFile f(path);
    if (!f.open(QIODevice::WriteOnly)) return false;
    if (f.write(QJsonDocument(root).toJson(QJsonDocument::Compact)) < 0) {
        f.cancelWriting();
        return false;
    }
    return f.commit();
}

QString ReactorBridge::effectiveLanguage() const
{
    if (!m_language.isEmpty() && languageCodes().contains(m_language)) return m_language;
    QString localeName = QLocale().name();
    localeName.replace('-', '_');
    const QStringList codes = languageCodes();
    for (int i = 0; i < codes.size(); ++i) {
        if (codes.at(i).compare(localeName, Qt::CaseInsensitive) == 0) return codes.at(i);
    }
    const QString lang = localeName.section('_', 0, 0).toLower();
    if (lang == "en") return QStringLiteral("en_US");
    if (lang == "no" || lang == "nb") return QStringLiteral("nb_NO");
    for (int i = 0; i < codes.size(); ++i) {
        if (codes.at(i).section('_', 0, 0).toLower() == lang) return codes.at(i);
    }
    return QStringLiteral("en_US");
}

QVariantList ReactorBridge::languageOptions() const
{
    QVariantList out;
    QVariantMap systemOption;
    systemOption["code"] = QString();
    systemOption["name"] = tr("System default");
    out.append(systemOption);
    for (size_t i = 0; i < sizeof(kLanguageChoices) / sizeof(kLanguageChoices[0]); ++i) {
        QVariantMap option;
        option["code"] = QString::fromLatin1(kLanguageChoices[i].code);
        option["name"] = QString::fromUtf8(kLanguageChoices[i].name);
        out.append(option);
    }
    return out;
}

void ReactorBridge::setLanguage(const QString &code)
{
    QString normalized = code.trimmed();
    if (normalized == QStringLiteral("system")) normalized.clear();
    if (!normalized.isEmpty() && !languageCodes().contains(normalized)) return;
    if (normalized == m_language) return;
    m_language = normalized;
    saveLanguagePreference();
    emit languageChanged();
}

void ReactorBridge::retranslate()
{
    if (m_lastMessageIsDefault) {
        m_lastMessage = tr("Select a brush above the grid, or use the generator.");
        emit lastMessageChanged();
    }
    emit versionsChanged();
    rebuildComponents();
    emit componentsChanged();
    if (m_selectedComponentId == 0) {
        m_selectedComponentName = tr("Eraser");
    } else {
        const ComponentSpec *spec = componentById(m_selectedComponentId);
        m_selectedComponentName = spec ? translateComponentName(spec->name) : tr("Eraser");
    }
    emit selectedComponentChanged();
    rebuildGrid();
    rebuildDetailsAndStats();
    rebuildSchemasModel();
    emit gridChanged();
    emit statsChanged();
    emit schemasChanged();
}

void ReactorBridge::loadSchemas()
{
    m_recentRaw.clear();
    m_storedRaw.clear();
    QFile f(schemaFilePath());
    if (f.open(QIODevice::ReadOnly)) {
        QByteArray data = f.readAll();
        f.close();
        QJsonDocument doc = QJsonDocument::fromJson(data);
        if (doc.isObject()) {
            QJsonObject root = doc.object();
            QJsonArray recent = root.value("recent").toArray();
            QJsonArray stored = root.value("stored").toArray();
            for (int i = 0; i < recent.size(); ++i) {
                QVariantMap m = recent.at(i).toObject().toVariantMap();
                if (!m.isEmpty()) m_recentRaw.append(m);
            }
            for (int i = 0; i < stored.size(); ++i) {
                QVariantMap m = stored.at(i).toObject().toVariantMap();
                if (!m.isEmpty()) m_storedRaw.append(m);
            }
        }
    }
    while (m_recentRaw.size() > 100) m_recentRaw.removeLast();
    while (m_storedRaw.size() > 100) m_storedRaw.removeLast();
    rebuildSchemasModel();
}

bool ReactorBridge::saveSchemas()
{
    QJsonObject root;
    root["format"] = 2;
    root["recent"] = QJsonArray::fromVariantList(m_recentRaw);
    root["stored"] = QJsonArray::fromVariantList(m_storedRaw);
    QSaveFile f(schemaFilePath());
    if (!f.open(QIODevice::WriteOnly)) return false;
    if (f.write(QJsonDocument(root).toJson(QJsonDocument::Compact)) < 0) {
        f.cancelWriting();
        return false;
    }
    return f.commit();
}

void ReactorBridge::rebuildSchemasModel()
{
    m_schemas.clear();
    auto appendList = [&](const QVariantList &list, bool stored) {
        for (int i = 0; i < list.size(); ++i) {
            const QVariantMap &e = list.at(i).toMap();
            QVariantMap m;
            m["id"] = e.value("id");
            m["title"] = e.value("title");
            m["source"] = stored ? tr("Stored") : tr("Generated");
            m["stored"] = stored;
            m["timestamp"] = e.value("timestamp");
            m["versionName"] = QCoreApplication::translate("Versions",
                    e.value("versionName").toString().toUtf8().constData());
            m["chambers"] = e.value("chambers");
            m["euPerTick"] = e.value("euPerTick");
            m["maxHullPct"] = e.value("maxHullPct");
            m["breedingProgressPerTick"] = e.value("breedingProgressPerTick");
            m["breedingCells"] = e.value("breedingCells");
            m["productiveBreedingCells"] = e.value("productiveBreedingCells");
            m["fuelItems"] = e.value("fuelItems");
            m["stable"] = e.value("stable");
            QString summary = tr("%1 · hull %2% · %3 fuel rods")
                    .arg(e.value("outputText", fmtDouble(e.value("euPerTick").toDouble(), 1) + " Eu/t").toString())
                    .arg(fmtDouble(e.value("maxHullPct").toDouble(), 1))
                    .arg(e.value("fuelItems").toInt());
            if (e.value("breedingCells").toInt() > 0) {
                summary += tr(" · breeding %1 cells (%2/RT)")
                        .arg(e.value("productiveBreedingCells").toInt())
                        .arg(fmtDouble(e.value("breedingProgressPerTick").toDouble(), 1));
            }
            m["summary"] = summary;
            m_schemas.append(m);
        }
    };
    appendList(m_storedRaw, true);
    appendList(m_recentRaw, false);
}

QVariantMap ReactorBridge::schemaEntryFromLayout(const Layout &layout, const SimStats &stats,
                                                 const VersionProfile &ver, const QString &source,
                                                 const QString &title) const
{
    QVariantMap e;
    e["id"] = QString::number(QDateTime::currentMSecsSinceEpoch()) + "-" + QString::number(m_schemaSeq);
    e["timestamp"] = QDateTime::currentDateTime().toString(Qt::ISODate);
    e["source"] = source;
    e["title"] = title;
    e["versionKey"] = QString::fromStdString(ver.key);
    e["versionName"] = QString::fromStdString(ver.name);
    e["chambers"] = layout.chambers;
    e["fluidMode"] = layout.fluidMode;
    e["recycleBreeding"] = layout.recycleBreeding;
    e["initialHullHeat"] = layout.initialHullHeat;
    e["pulsed"] = layout.pulsed;
    e["automated"] = layout.automated;
    e["usingCoolantInjectors"] = layout.usingCoolantInjectors;
    e["onPulse"] = layout.onPulse;
    e["offPulse"] = layout.offPulse;
    e["suspendTemp"] = layout.suspendTemp;
    e["resumeTemp"] = layout.resumeTemp;
    e["maxSimulationTicks"] = layout.maxSimulationTicks;
    e["euPerTick"] = stats.euPerTick;
    e["outputText"] = stats.euPerTick > 0.0001 ? (fmtDouble(stats.euPerTick, 2) + " Eu/t")
            : (stats.hotCoolantPerTick > 0.0001 ? tr("%1 mB/t hot coolant").arg(fmtDouble(stats.hotCoolantPerTick, 1))
            : (stats.steamPerTick > 0.0001 ? tr("%1 mB/t steam").arg(fmtDouble(stats.steamPerTick, 1))
            : (fmtDouble(stats.euPerTick, 2) + " Eu/t")));
    e["maxHullPct"] = stats.maxHullPct;
    e["hullHeatEnd"] = stats.hullHeatEnd;
    e["breedingProgressPerTick"] = stats.breedingProgressPerTick;
    e["breedingCells"] = stats.breedingCells;
    e["productiveBreedingCells"] = stats.productiveBreedingCells;
    e["fuelItems"] = stats.fuelItems;
    e["stable"] = stats.stable;
    QVariantList cells;
    for (int i = 0; i < 54; ++i) {
        const LayoutCell &lc = layout.cells[i];
        const ComponentSpec *spec = componentById(lc.compId);
        QVariantMap c;
        c["key"] = spec ? QString::fromStdString(spec->key) : QString();
        c["stackSize"] = lc.stackSize;
        c["initialHeat"] = lc.initialHeat;
        c["pumpDirs"] = lc.pumpDirs;
        c["automationThreshold"] = lc.automationThreshold;
        c["hasAutomationThreshold"] = lc.hasAutomationThreshold;
        c["reactorPause"] = lc.reactorPause;
        c["hasReactorPause"] = lc.hasReactorPause;
        cells.append(c);
    }
    e["cells"] = cells;
    return e;
}

bool ReactorBridge::addSchemaEntry(const Layout &layout, const SimStats &stats,
                                   const VersionProfile &ver, const QString &source,
                                   const QString &title)
{
    if (layout.componentCount() == 0) return false;
    ++m_schemaSeq;
    QVariantMap entry = schemaEntryFromLayout(layout, stats, ver, source, title);
    if (source == QStringLiteral("stored")) {
        m_storedRaw.prepend(entry);
        while (m_storedRaw.size() > 100) m_storedRaw.removeLast();
    } else {
        m_recentRaw.prepend(entry);
        while (m_recentRaw.size() > 100) m_recentRaw.removeLast();
    }
    bool saved = saveSchemas();
    rebuildSchemasModel();
    emit schemasChanged();
    return saved;
}

void ReactorBridge::storeCurrentSchema()
{
    if (m_layout.componentCount() == 0) {
        setLastMessage(tr("Nothing to store: the reactor grid is empty."));
        return;
    }
    QString title = tr("Stored · %1").arg(QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm"));
    bool saved = addSchemaEntry(m_layout, m_sim, *currentVersion(), "stored", title);
    if (saved) setLastMessage(tr("Schema stored. Open Saved / recent schemas from the menu to load it."));
    else setLastMessage(tr("Could not save schema: check app storage access."));
}

void ReactorBridge::loadSchemaEntry(const QString &id)
{
    auto findEntry = [&](const QVariantList &list) -> QVariantMap {
        for (int i = 0; i < list.size(); ++i) {
            QVariantMap e = list.at(i).toMap();
            if (e.value("id").toString() == id) return e;
        }
        return QVariantMap();
    };
    QVariantMap e = findEntry(m_storedRaw);
    if (e.isEmpty()) e = findEntry(m_recentRaw);
    if (e.isEmpty()) {
        setLastMessage(tr("Schema not found."));
        return;
    }
    Layout layout;
    layout.chambers = qBound(0, e.value("chambers").toInt(), 6);
    layout.fluidMode = e.value("fluidMode").toBool();
    layout.recycleBreeding = e.value("recycleBreeding").toBool();
    layout.initialHullHeat = e.value("initialHullHeat").toInt();
    layout.pulsed = e.value("pulsed").toBool();
    layout.automated = e.value("automated").toBool();
    layout.usingCoolantInjectors = e.value("usingCoolantInjectors").toBool();
    layout.onPulse = e.value("onPulse", 5000000).toInt();
    layout.offPulse = e.value("offPulse", 0).toInt();
    layout.suspendTemp = e.value("suspendTemp", 120000).toInt();
    layout.resumeTemp = e.value("resumeTemp", 120000).toInt();
    layout.maxSimulationTicks = e.value("maxSimulationTicks", 5000000).toInt();
    QVariantList cells = e.value("cells").toList();
    for (int i = 0; i < cells.size() && i < 54; ++i) {
        QVariantMap cm = cells.at(i).toMap();
        QString key = cm.value("key").toString();
        int compId = key.isEmpty() ? 0 : componentIdByKey(key.toStdString());
        LayoutCell lc;
        lc.compId = compId;
        const ComponentSpec *cs = componentById(compId);
        int st = qMax(1, qMin(64, cm.value("stackSize", 1).toInt()));
        lc.stackSize = (cs && cs->cat == CompCategory::HeatingCell) ? st : 1;
        lc.initialHeat = cm.value("initialHeat", 0).toInt();
        lc.pumpDirs = cm.value("pumpDirs", 5).toInt();
        lc.automationThreshold = cm.value("automationThreshold", 9000).toInt();
        lc.hasAutomationThreshold = cm.value("hasAutomationThreshold", false).toBool();
        lc.reactorPause = cm.value("reactorPause", 0).toInt();
        lc.hasReactorPause = cm.value("hasReactorPause", false).toBool();
        layout.cells[i] = lc;
    }

    QString verKey = e.value("versionKey").toString();
    int newVersionIndex = m_versionIndex;
    int foundVer = versionIndexByKey(verKey.toStdString());
    if (foundVer >= 0) newVersionIndex = foundVer;
    const VersionProfile *newVer = versionByIndex(newVersionIndex);
    if (newVer && !newVer->supportsFluid) layout.fluidMode = false;
    bool verChanged = (newVersionIndex != m_versionIndex);
    bool chChanged = (layout.chambers != m_chambers);
    bool flChanged = (layout.fluidMode != m_fluidMode);
    m_versionIndex = newVersionIndex;
    m_layout = layout;
    m_chambers = m_layout.chambers;
    m_fluidMode = m_layout.fluidMode;
    if (verChanged) {
        rebuildComponents();
        emit versionIndexChanged();
        emit componentsChanged();
        resetSelectedBrushIfUnavailable();
    }
    if (chChanged) emit chambersChanged();
    if (flChanged) emit fluidModeChanged();
    simulate();
    setLastMessage(tr("Loaded schema: %1").arg(e.value("title").toString()));
}

void ReactorBridge::deleteSchemaEntry(const QString &id)
{
    auto removeFrom = [&](QVariantList &list) -> bool {
        for (int i = 0; i < list.size(); ++i) {
            if (list.at(i).toMap().value("id").toString() == id) {
                list.removeAt(i);
                return true;
            }
        }
        return false;
    };
    bool removed = removeFrom(m_storedRaw);
    if (!removed) removed = removeFrom(m_recentRaw);
    if (!removed) return;
    saveSchemas();
    rebuildSchemasModel();
    emit schemasChanged();
}
