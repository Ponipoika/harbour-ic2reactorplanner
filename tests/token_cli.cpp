#include "tokencodec.h"
#include "simulator.h"
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>
using namespace ic2;

static int defaultThresh(const ComponentSpec &s, const VersionProfile &v) {
    int cap = effectiveCapacity(s, v);
    if (cap > 1) return (int)(cap * 0.9);
    int dur = 0;
    if (s.cat == CompCategory::Reflector) dur = s.isIridium ? 0 : effectiveReflectorLife(s, v);
    else if (s.cat == CompCategory::DepletedIsotope) dur = v.depletedIsotopeLife > 0 ? v.depletedIsotopeLife : 10000;
    else dur = effectiveDurability(s, v);
    if (dur > 1) return (int)(dur * 1.1);
    return 9000;
}

int main(int argc, char **argv) {
    if (argc < 2) return 2;
    const VersionProfile *ver = versionByKey("exp_1_12_2");
    std::string mode = argv[1];
    if (mode == "decode") {
        if (argc < 3) return 2;
        TokenParseResult r = parseToken(argv[2], *ver);
        if (!r.ok) { printf("ERR %s\n", r.error.c_str()); return 1; }
        const Layout &l = r.layout;
        printf("format=%s fluid=%d pulsed=%d automated=%d injectors=%d heat=%d on=%d off=%d suspend=%d resume=%d maxTicks=%d\n",
               r.format.c_str(), l.fluidMode?1:0, l.pulsed?1:0, l.automated?1:0, l.usingCoolantInjectors?1:0,
               l.initialHullHeat, l.onPulse, l.offPulse, l.suspendTemp, l.resumeTemp, l.maxSimulationTicks);
        for (int y = 0; y < 6; ++y)
            for (int x = 0; x < 9; ++x) {
                const LayoutCell &lc = l.at(x, y);
                if (!lc.compId) continue;
                const ComponentSpec *s = componentById(lc.compId);
                int id = s ? s->expId : 0;
                int th = lc.hasAutomationThreshold ? lc.automationThreshold : (s ? defaultThresh(*s, *ver) : 9000);
                int p = lc.hasReactorPause ? lc.reactorPause : 0;
                printf("%d,%d:%d:h=%d:a=%d:p=%d;", x, y, id, lc.initialHeat, th, p);
            }
        printf("\n");
        return 0;
    } else if (mode == "encode") {
        if (argc < 3) return 2;
        // encode cells fluid heat pulsed auto injectors on off suspend resume maxTicks
        Layout l; l.chambers = 6;
        std::string cells = argv[2];
        size_t start = 0;
        if (!cells.empty()) {
            while (start < cells.size()) {
                size_t end = cells.find(';', start);
                if (end == std::string::npos) end = cells.size();
                std::string c = cells.substr(start, end - start);
                start = end + 1;
                if (c.empty()) continue;
                std::vector<std::string> p;
                size_t cs = 0;
                while (cs <= c.size()) {
                    size_t ce = c.find(',', cs);
                    if (ce == std::string::npos) { p.push_back(c.substr(cs)); break; }
                    p.push_back(c.substr(cs, ce - cs));
                    cs = ce + 1;
                }
                if (p.size() < 3) continue;
                int x = atoi(p[0].c_str()), y = atoi(p[1].c_str()), id = atoi(p[2].c_str());
                const ComponentSpec *s = nullptr;
                for (size_t i = 1; i < components().size(); ++i) if (components()[i].expId == id) { s = &components()[i]; break; }
                if (!s) continue;
                LayoutCell lc; lc.compId = s->id;
                if (p.size() > 3 && effectiveCapacity(*s, *ver) > 1) lc.initialHeat = atoi(p[3].c_str());
                if (p.size() > 4 && atoi(p[4].c_str()) != 0) { lc.automationThreshold = atoi(p[4].c_str()); lc.hasAutomationThreshold = true; }
                if (p.size() > 5 && atoi(p[5].c_str()) != 0) { lc.reactorPause = atoi(p[5].c_str()); lc.hasReactorPause = true; }
                l.at(x, y) = lc;
            }
        }
        l.initialHullHeat = atoi(argv[3]);
        l.fluidMode = atoi(argv[4]) != 0;
        l.pulsed = atoi(argv[5]) != 0;
        l.automated = atoi(argv[6]) != 0;
        l.usingCoolantInjectors = atoi(argv[7]) != 0;
        if (l.pulsed) {
            l.onPulse = atoi(argv[8]); l.offPulse = atoi(argv[9]); l.suspendTemp = atoi(argv[10]); l.resumeTemp = atoi(argv[11]);
        }
        if (argc > 12) l.maxSimulationTicks = atoi(argv[12]);
        l.chambers = l.usedChambers();
        TokenExportResult e = exportErpCode(l, *ver);
        TokenExportResult o = exportOldCode(l, *ver);
        TokenExportResult v = exportV3Code(l, *ver);
        if (!e.ok) { printf("ERR %s\n", e.error.c_str()); return 1; }
        printf("%s\n%s\n%s\n", e.code.c_str(), o.ok ? o.code.c_str() : "OLDERR", v.ok ? v.code.c_str() : "V3ERR");
        return 0;
    }
    return 2;
}
