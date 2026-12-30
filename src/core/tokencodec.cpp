#include "tokencodec.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstring>
#include <sstream>

namespace ic2 {

// ---------------------------------------------------------------- BigUInt

bool BigUInt::isZero() const
{
    return limbs.empty();
}

void BigUInt::trim()
{
    while (!limbs.empty() && limbs.back() == 0) limbs.pop_back();
}

void BigUInt::mulAdd(uint32_t mul, uint32_t add)
{
    uint64_t carry = add;
    for (size_t i = 0; i < limbs.size(); ++i) {
        uint64_t cur = (uint64_t)limbs[i] * (uint64_t)mul + carry;
        limbs[i] = (uint32_t)(cur & 0xffffffffu);
        carry = cur >> 32;
    }
    while (carry) {
        limbs.push_back((uint32_t)(carry & 0xffffffffu));
        carry >>= 32;
    }
    trim();
}

uint32_t BigUInt::divMod(uint32_t div)
{
    if (div == 0) return 0;
    uint64_t rem = 0;
    std::vector<uint32_t> q(limbs.size(), 0);
    for (size_t i = limbs.size(); i > 0; --i) {
        uint64_t cur = (rem << 32) | limbs[i - 1];
        q[i - 1] = (uint32_t)(cur / div);
        rem = cur % div;
    }
    limbs.swap(q);
    trim();
    return (uint32_t)rem;
}

void BigUInt::shiftRightBits(int bits)
{
    if (bits <= 0 || limbs.empty()) return;
    int word = bits / 32;
    int bit = bits % 32;
    if (word >= (int)limbs.size()) {
        limbs.clear();
        return;
    }
    size_t newSize = limbs.size() - (size_t)word;
    std::vector<uint32_t> out(newSize, 0);
    for (size_t i = 0; i < newSize; ++i) {
        size_t src = i + (size_t)word;
        uint32_t v = limbs[src] >> bit;
        if (bit != 0 && src + 1 < limbs.size()) {
            v |= limbs[src + 1] << (32 - bit);
        }
        out[i] = v;
    }
    limbs.swap(out);
    trim();
}

void BigUInt::shiftLeftBits(int bits)
{
    if (bits <= 0) return;
    if (limbs.empty()) return;
    int word = bits / 32;
    int bit = bits % 32;
    std::vector<uint32_t> out(limbs.size() + (size_t)word + (bit ? 1 : 0), 0);
    for (size_t i = 0; i < limbs.size(); ++i) {
        uint64_t cur = (uint64_t)limbs[i] << bit;
        size_t pos = i + (size_t)word;
        out[pos] |= (uint32_t)(cur & 0xffffffffu);
        if (pos + 1 < out.size()) {
            out[pos + 1] |= (uint32_t)(cur >> 32);
        }
    }
    limbs.swap(out);
    trim();
}

uint32_t BigUInt::takeBits(int bits)
{
    if (bits <= 0) return 0;
    uint32_t mask = bits >= 32 ? 0xffffffffu : ((1u << bits) - 1u);
    uint32_t v = limbs.empty() ? 0u : (limbs[0] & mask);
    shiftRightBits(bits);
    return v;
}

std::vector<uint8_t> BigUInt::toBytesBE() const
{
    if (limbs.empty()) return std::vector<uint8_t>(1, 0);
    std::vector<uint8_t> bytes;
    for (size_t i = limbs.size(); i > 0; --i) {
        uint32_t v = limbs[i - 1];
        bytes.push_back((uint8_t)((v >> 24) & 0xff));
        bytes.push_back((uint8_t)((v >> 16) & 0xff));
        bytes.push_back((uint8_t)((v >> 8) & 0xff));
        bytes.push_back((uint8_t)(v & 0xff));
    }
    size_t first = 0;
    while (first + 1 < bytes.size() && bytes[first] == 0) ++first;
    bytes.erase(bytes.begin(), bytes.begin() + (std::ptrdiff_t)first);
    if (bytes.empty()) bytes.push_back(0);
    if (bytes[0] & 0x80) bytes.insert(bytes.begin(), 0);
    return bytes;
}

BigUInt BigUInt::fromBytesBE(const std::vector<uint8_t>& bytes)
{
    BigUInt v;
    size_t start = 0;
    while (start < bytes.size() && bytes[start] == 0) ++start;
    for (size_t i = start; i < bytes.size(); ++i) {
        v.mulAdd(256, bytes[i]);
    }
    return v;
}

BigUInt BigUInt::fromBase36(const std::string& s)
{
    BigUInt v;
    for (size_t i = 0; i < s.size(); ++i) {
        char ch = s[i];
        int d;
        if (ch >= '0' && ch <= '9') d = ch - '0';
        else if (ch >= 'a' && ch <= 'z') d = ch - 'a' + 10;
        else if (ch >= 'A' && ch <= 'Z') d = ch - 'A' + 10;
        else continue;
        v.mulAdd(36, (uint32_t)d);
    }
    return v;
}

std::string BigUInt::toBase36() const
{
    if (isZero()) return "0";
    static const char *digits = "0123456789abcdefghijklmnopqrstuvwxyz";
    BigUInt tmp = *this;
    std::string out;
    while (!tmp.isZero()) {
        uint32_t r = tmp.divMod(36);
        out.push_back(digits[r % 36]);
    }
    std::reverse(out.begin(), out.end());
    return out;
}

bool BigUInt::base64Decode(const std::string& s, std::vector<uint8_t>& out)
{
    out.clear();
    uint32_t val = 0;
    int valb = -8;
    int pad = 0;
    for (size_t i = 0; i < s.size(); ++i) {
        unsigned char c = (unsigned char)s[i];
        if (std::isspace(c)) continue;
        if (c == '=') { ++pad; continue; }
        int d;
        if (c >= 'A' && c <= 'Z') d = c - 'A';
        else if (c >= 'a' && c <= 'z') d = c - 'a' + 26;
        else if (c >= '0' && c <= '9') d = c - '0' + 52;
        else if (c == '+') d = 62;
        else if (c == '/') d = 63;
        else return false;
        val = ((val << 6) + (uint32_t)d) & 0xffffffu;
        valb += 6;
        if (valb >= 0) {
            out.push_back((uint8_t)((val >> valb) & 0xff));
            valb -= 8;
        }
    }
    return true;
}

std::string BigUInt::base64Encode(const std::vector<uint8_t>& in)
{
    static const char *tbl = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    std::string out;
    size_t i = 0;
    while (i + 2 < in.size()) {
        uint32_t n = ((uint32_t)in[i] << 16) | ((uint32_t)in[i + 1] << 8) | in[i + 2];
        out.push_back(tbl[(n >> 18) & 63]);
        out.push_back(tbl[(n >> 12) & 63]);
        out.push_back(tbl[(n >> 6) & 63]);
        out.push_back(tbl[n & 63]);
        i += 3;
    }
    if (i < in.size()) {
        uint32_t n = (uint32_t)in[i] << 16;
        bool two = (i + 1 < in.size());
        if (two) n |= (uint32_t)in[i + 1] << 8;
        out.push_back(tbl[(n >> 18) & 63]);
        out.push_back(tbl[(n >> 12) & 63]);
        out.push_back(two ? tbl[(n >> 6) & 63] : '=');
        out.push_back('=');
    }
    return out;
}

BigUInt BigUInt::fromBase64(const std::string& s, bool *ok)
{
    std::vector<uint8_t> bytes;
    bool good = base64Decode(s, bytes);
    if (ok) *ok = good && !bytes.empty();
    if (!good) return BigUInt();
    return fromBytesBE(bytes);
}

std::string BigUInt::toBase64() const
{
    return base64Encode(toBytesBE());
}

// ---------------------------------------------------------------- helpers

static std::string trimStr(const std::string& s)
{
    size_t a = 0, b = s.size();
    while (a < b && std::isspace((unsigned char)s[a])) ++a;
    while (b > a && std::isspace((unsigned char)s[b - 1])) --b;
    return s.substr(a, b - a);
}

static bool isLowerBase36(const std::string& s)
{
    if (s.empty()) return false;
    for (size_t i = 0; i < s.size(); ++i) {
        char c = s[i];
        if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'z'))) return false;
    }
    return true;
}

static bool isBase64Chars(const std::string& s)
{
    if (s.empty()) return false;
    for (size_t i = 0; i < s.size(); ++i) {
        char c = s[i];
        if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') ||
              (c >= 'A' && c <= 'Z') || c == '+' || c == '/' || c == '='))
            return false;
    }
    return true;
}

static bool isOldFormatChars(const std::string& s)
{
    for (size_t i = 0; i < s.size(); ++i) {
        char c = s[i];
        if (!((c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
              c == '(' || c == ')' || c == ',' || c == '|'))
            return false;
    }
    return true;
}

static int hexVal(char c)
{
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

static bool parseBase36UInt(const std::string& s, int &out)
{
    if (s.empty()) return false;
    uint64_t v = 0;
    for (size_t i = 0; i < s.size(); ++i) {
        char c = s[i];
        int d;
        if (c >= '0' && c <= '9') d = c - '0';
        else if (c >= 'a' && c <= 'z') d = c - 'a' + 10;
        else if (c >= 'A' && c <= 'Z') d = c - 'A' + 10;
        else return false;
        v = v * 36 + (uint64_t)d;
        if (v > 0x7fffffffULL) v = 0x7fffffffULL;
    }
    out = (int)v;
    return true;
}

static std::string toBase36Str(int v)
{
    if (v == 0) return "0";
    if (v < 0) v = 0;
    static const char *digits = "0123456789abcdefghijklmnopqrstuvwxyz";
    std::string out;
    while (v > 0) {
        out.push_back(digits[v % 36]);
        v /= 36;
    }
    std::reverse(out.begin(), out.end());
    return out;
}

static const ComponentSpec* componentByExpId(int id)
{
    if (id <= 0) return nullptr;
    const auto &c = components();
    for (size_t i = 1; i < c.size(); ++i) {
        if (c[i].expId == id) return &c[i];
    }
    return nullptr;
}

static std::string v3KeyForId(int id)
{
    switch (id) {
    case 1: return "uranium_single";
    case 2: return "uranium_dual";
    case 3: return "uranium_quad";
    case 4: return "depleted_isotope_cell";
    case 5: return "neutron_reflector";
    case 6: return "thick_neutron_reflector";
    case 7: return "heat_vent";
    case 8: return "reactor_heat_vent";
    case 9: return "overclocked_heat_vent";
    case 10: return "advanced_heat_vent";
    case 11: return "component_heat_vent";
    case 12: return "rsh_condensator";
    case 13: return "lzh_condensator";
    case 14: return "heat_exchanger";
    case 15: return "reactor_heat_exchanger";
    case 16: return "component_heat_exchanger";
    case 17: return "advanced_heat_exchanger";
    case 18: return "reactor_plating";
    case 19: return "heat_capacity_plating";
    case 20: return "containment_plating";
    case 21: return "coolant_10k";
    case 22: return "coolant_30k";
    case 23: return "coolant_60k";
    case 24: return "heating_cell";
    case 32: return "thorium_single";
    case 33: return "thorium_dual";
    case 34: return "thorium_quad";
    case 35: return "plutonium_single";
    case 36: return "plutonium_dual";
    case 37: return "plutonium_quad";
    case 38: return "iridium_reflector";
    case 39: return "helium60k";
    case 40: return "helium180k";
    case 41: return "helium360k";
    case 42: return "nak60k";
    case 43: return "nak180k";
    case 44: return "nak360k";
    default: return std::string();
    }
}

static int v3IdForKey(const std::string& key)
{
    for (int id = 1; id <= 44; ++id) {
        if (v3KeyForId(id) == key) return id;
    }
    return 0;
}

static int defaultAutomationThreshold(const ComponentSpec& spec, const VersionProfile& ver)
{
    int cap = effectiveCapacity(spec, ver);
    if (cap > 1) return (int)(cap * 0.9);
    int dur = 0;
    if (spec.cat == CompCategory::Reflector) {
        dur = spec.isIridium ? 0 : effectiveReflectorLife(spec, ver);
    } else if (spec.cat == CompCategory::DepletedIsotope) {
        dur = ver.depletedIsotopeLife > 0 ? ver.depletedIsotopeLife : 10000;
    } else {
        dur = effectiveDurability(spec, ver);
    }
    if (dur > 1) return (int)(dur * 1.1);
    return 9000;
}

static bool acceptsInitialHeat(const ComponentSpec *spec, const VersionProfile& ver)
{
    if (!spec) return false;
    return effectiveCapacity(*spec, ver) > 1;
}

static std::string prepareInput(const std::string& raw)
{
    std::string s = trimStr(raw);
    // Strip surrounding quotes if present.
    if (s.size() >= 2 && ((s.front() == '"' && s.back() == '"') ||
                          (s.front() == '\'' && s.back() == '\''))) {
        s = s.substr(1, s.size() - 2);
    }
    // Full reactor planner URLs: keep the query string.
    size_t q = s.find('?');
    if (q != std::string::npos) {
        s = s.substr(q + 1);
    }
    size_t erpPos = s.find("erp=");
    if (erpPos != std::string::npos && erpPos > 0) {
        s = s.substr(erpPos);
    }
    // Decode percent-escapes commonly introduced by copying URLs.
    std::string out;
    for (size_t i = 0; i < s.size(); ++i) {
        if (s[i] == '%' && i + 2 < s.size()) {
            int h1 = hexVal(s[i + 1]);
            int h2 = hexVal(s[i + 2]);
            if (h1 >= 0 && h2 >= 0) {
                out.push_back((char)((h1 << 4) | h2));
                i += 2;
                continue;
            }
        }
        out.push_back(s[i]);
    }
    // Planner paste removes everything outside its allowed alphabet; be a bit
    // more careful here so base64 padding survives.
    return trimStr(out);
}

static void inferChambers(Layout &layout)
{
    layout.chambers = layout.usedChambers();
}

static TokenParseResult parseOld(const std::string& s)
{
    TokenParseResult r;
    r.format = "old-hex";
    if (s.size() < 108 || !isOldFormatChars(s)) {
        r.error = "Not an old-style reactor code";
        return r;
    }

    std::vector<std::string> parts;
    {
        size_t start = 0;
        while (true) {
            size_t p = s.find('|', start);
            if (p == std::string::npos) {
                parts.push_back(s.substr(start));
                break;
            }
            parts.push_back(s.substr(start, p - start));
            start = p + 1;
        }
    }

    const std::string &grid = parts[0];
    size_t pos = 0;
    Layout layout;
    layout.chambers = 6;

    for (int y = 0; y < 6; ++y) {
        for (int x = 0; x < 9; ++x) {
            if (pos + 2 > grid.size()) { r.error = "Reactor code is truncated"; return r; }
            int hi = hexVal(grid[pos]);
            int lo = hexVal(grid[pos + 1]);
            if (hi < 0 || lo < 0) { r.error = "Invalid component id in reactor code"; return r; }
            int id = (hi << 4) | lo;
            pos += 2;
            LayoutCell lc;
            lc.compId = 0;
            int initialHeat = 0;
            int threshold = 0;
            int pause = 0;
            bool gotH = false, gotA = false, gotP = false;
            if (pos < grid.size() && grid[pos] == '(') {
                ++pos;
                while (pos < grid.size() && grid[pos] != ')') {
                    char code = grid[pos++];
                    size_t st = pos;
                    while (pos < grid.size() && grid[pos] != ',' && grid[pos] != ')') ++pos;
                    std::string val = grid.substr(st, pos - st);
                    int iv = 0;
                    if (!parseBase36UInt(val, iv)) { r.error = "Invalid number in reactor code"; return r; }
                    if (code == 'h') { initialHeat = iv; gotH = true; }
                    else if (code == 'a') { threshold = iv; gotA = true; }
                    else if (code == 'p') { pause = iv; gotP = true; }
                    if (pos < grid.size() && grid[pos] == ',') ++pos;
                }
                if (pos >= grid.size() || grid[pos] != ')') { r.error = "Unclosed parameter list"; return r; }
                ++pos;
            }
            if (id != 0) {
                const ComponentSpec *spec = componentByExpId(id);
                if (!spec) {
                    std::ostringstream os;
                    os << "Unknown component id " << id << " at (" << x << "," << y << ")";
                    r.warnings.push_back(os.str());
                } else {
                    lc.compId = spec->id;
                    lc.initialHeat = (gotH && acceptsInitialHeat(spec, *versionByIndex(0))) ? initialHeat : 0;
                    if (gotA) { lc.automationThreshold = threshold; lc.hasAutomationThreshold = true; }
                    if (gotP) { lc.reactorPause = pause; lc.hasReactorPause = true; }
                }
            }
            layout.at(x, y) = lc;
        }
    }

    if (pos != grid.size()) {
        // Tolerate no trailing data; anything else is malformed.
        for (size_t i = pos; i < grid.size(); ++i) {
            if (!std::isspace((unsigned char)grid[i])) {
                r.error = "Unexpected trailing data in reactor code";
                return r;
            }
        }
    }

    if (parts.size() > 1 && !parts[1].empty()) {
        const std::string &opt = parts[1];
        if (opt.size() >= 1) layout.fluidMode = (opt[0] == 'f');
        if (opt.size() >= 2) {
            if (opt[1] == 's') { layout.pulsed = false; layout.automated = false; }
            else if (opt[1] == 'p') { layout.pulsed = true; layout.automated = false; }
            else if (opt[1] == 'a') { layout.pulsed = true; layout.automated = true; }
        }
        if (opt.size() >= 3) layout.usingCoolantInjectors = (opt[2] == 'i');
        if (opt.size() > 3) {
            int v = 0;
            if (parseBase36UInt(opt.substr(3), v)) layout.initialHullHeat = v;
        }
    }
    for (size_t i = 2; i < parts.size(); ++i) {
        if (parts[i].empty()) continue;
        char code = parts[i][0];
        int v = 0;
        if (!parseBase36UInt(parts[i].substr(1), v)) continue;
        if (code == 's') layout.suspendTemp = v;
        else if (code == 'r') layout.resumeTemp = v;
        else if (code == 'n') layout.onPulse = v;
        else if (code == 'f') layout.offPulse = v;
    }

    inferChambers(layout);
    r.ok = true;
    r.layout = layout;
    return r;
}

static TokenParseResult parseV3(const std::string& s)
{
    TokenParseResult r;
    r.format = "talonius-v3";
    if (!isLowerBase36(s)) {
        r.error = "Invalid Talonius planner code";
        return r;
    }
    BigUInt data = BigUInt::fromBase36(s);
    Layout layout;
    int heatSlider = (int)data.takeBits(10);
    layout.initialHullHeat = heatSlider * 100;

    for (int x = 8; x >= 0; --x) {
        for (int y = 5; y >= 0; --y) {
            int id = (int)data.takeBits(7);
            int stack = 1;
            if (id > 64) {
                stack = id - 64 + 1;
                stack = std::max(1, std::min(64, stack));
                id = (int)data.takeBits(7);
            }
            LayoutCell lc;
            if (id != 0) {
                std::string key = v3KeyForId(id);
                const ComponentSpec *spec = key.empty() ? nullptr : componentByKey(key);
                if (!spec) {
                    std::ostringstream os;
                    os << "Unknown V3 component id " << id << " at (" << x << "," << y << ")";
                    r.warnings.push_back(os.str());
                } else {
                    lc.compId = spec->id;
                    lc.stackSize = stack > 0 ? stack : 1;
                }
            }
            layout.at(x, y) = lc;
        }
    }
    int chambers = (int)data.takeBits(3);
    if (chambers < 0) chambers = 0;
    if (chambers > 6) chambers = 6;
    layout.chambers = chambers;
    int timing = (int)data.takeBits(16);
    if (timing > 0) layout.maxSimulationTicks = timing;

    // V3 clamps an excessive starting temperature to 84% of the hull capacity.
    int maxHull = 10000;
    for (int y = 0; y < 6; ++y) {
        for (int x = 0; x < 9; ++x) {
            const ComponentSpec *spec = componentById(layout.at(x, y).compId);
            if (!spec) continue;
            if (spec->cat == CompCategory::Plating) maxHull += spec->maxHeatAdd;
        }
    }
    if ((double)layout.initialHullHeat > 0.85 * (double)maxHull) {
        int snapped = (int)std::floor((double)maxHull * 0.0085) * 100 - 100;
        if (snapped < 0) snapped = 0;
        layout.initialHullHeat = snapped;
    }
    if (layout.chambers < layout.usedChambers()) {
        layout.chambers = layout.usedChambers();
    }
    r.ok = true;
    r.layout = layout;
    return r;
}

static TokenParseResult parseErp(const std::string& b64)
{
    TokenParseResult r;
    r.format = "erp";
    bool ok = false;
    BigUInt a = BigUInt::fromBase64(b64, &ok);
    if (!ok) { r.error = "Invalid base64 in reactor code"; return r; }

    int rev = (int)a.divMod(256);
    if (rev > 3) {
        r.error = "Unsupported exp planner code revision";
        return r;
    }
    int maxBase = (rev != 3) ? 360000 : 1080000;
    Layout layout;
    layout.chambers = 6;

    bool pulsed = false, automated = false;
    if (rev >= 1) {
        pulsed = a.divMod(2) > 0;
        automated = a.divMod(2) > 0;
    }
    layout.pulsed = pulsed;
    layout.automated = automated;

    int idRadix = (rev > 1) ? (rev != 2 ? 58 : 44) : 38;
    for (int y = 0; y < 6; ++y) {
        for (int x = 0; x < 9; ++x) {
            int id = (int)a.divMod((uint32_t)idRadix + 1);
            LayoutCell lc;
            if (id == 0) {
                layout.at(x, y) = lc;
                continue;
            }
            int flag = (int)a.divMod(2);
            int initialHeat = 0, threshold = 0, pause = 0;
            bool gotA = false, gotP = false;
            if (flag > 0) {
                initialHeat = (int)a.divMod((uint32_t)maxBase + 1);
                if (rev >= 1 && automated) {
                    threshold = (int)a.divMod((uint32_t)maxBase + 1);
                    pause = (int)a.divMod(10001);
                    gotA = true;
                    gotP = true;
                }
            }
            const ComponentSpec *spec = componentByExpId(id);
            if (!spec) {
                std::ostringstream os;
                os << "Unknown exp planner component id " << id << " at (" << x << "," << y << ")";
                r.warnings.push_back(os.str());
            } else {
                lc.compId = spec->id;
                lc.initialHeat = acceptsInitialHeat(spec, *versionByIndex(0)) ? initialHeat : 0;
                if (gotA) { lc.automationThreshold = threshold; lc.hasAutomationThreshold = true; }
                if (gotP) { lc.reactorPause = pause; lc.hasReactorPause = true; }
            }
            layout.at(x, y) = lc;
        }
    }

    layout.initialHullHeat = (int)a.divMod(120001);
    if (rev == 0 || pulsed) {
        layout.onPulse = (int)a.divMod(5000001);
        layout.offPulse = (int)a.divMod(5000001);
        layout.suspendTemp = (int)a.divMod(120001);
        layout.resumeTemp = (int)a.divMod(120001);
    }
    layout.fluidMode = a.divMod(2) > 0;
    layout.usingCoolantInjectors = a.divMod(2) > 0;
    if (rev == 0) {
        layout.pulsed = a.divMod(2) > 0;
        layout.automated = a.divMod(2) > 0;
    }
    int maxTicks = (int)a.divMod(5000001);
    layout.maxSimulationTicks = std::max(0, std::min(5000000, maxTicks));

    inferChambers(layout);
    r.ok = true;
    r.layout = layout;
    return r;
}

TokenParseResult parseToken(const std::string& input, const VersionProfile& version)
{
    (void)version;
    TokenParseResult r;
    std::string s = prepareInput(input);
    if (s.empty()) { r.error = "Empty reactor code"; return r; }

    if (s.compare(0, 4, "erp=") == 0) {
        TokenParseResult p = parseErp(s.substr(4));
        return p;
    }

    // The exp planner treats strings >=108 chars made from its old-code
    // alphabet as old-style hex codes first.
    if (s.size() >= 108 && isOldFormatChars(s)) {
        TokenParseResult p = parseOld(s);
        if (p.ok) return p;
        // Fall through to try the other encodings.
    }

    if (isLowerBase36(s)) {
        return parseV3(s);
    }
    if (isBase64Chars(s)) {
        return parseErp(s);
    }

    r.error = "Unrecognised reactor code format";
    return r;
}

TokenExportResult exportErpCode(const Layout& layout, const VersionProfile& version)
{
    TokenExportResult res;
    BigUInt a;
    int w = std::min(9, std::max(3, 3 + layout.chambers));

    // Gather unsupported first.
    for (int y = 0; y < 6; ++y) {
        for (int x = 0; x < 9; ++x) {
            const ComponentSpec *spec = componentById(layout.at(x, y).compId);
            if (spec && spec->expId == 0) {
                res.error = "erp format cannot represent: " + spec->name;
                return res;
            }
        }
    }

    int maxTicks = std::max(0, std::min(5000000, layout.maxSimulationTicks));
    a.mulAdd(5000001, (uint32_t)maxTicks);
    a.mulAdd(2, layout.usingCoolantInjectors ? 1u : 0u);
    a.mulAdd(2, layout.fluidMode ? 1u : 0u);
    if (layout.pulsed) {
        a.mulAdd(120001, (uint32_t)std::max(0, std::min(120000, layout.resumeTemp)));
        a.mulAdd(120001, (uint32_t)std::max(0, std::min(120000, layout.suspendTemp)));
        a.mulAdd(5000001, (uint32_t)std::max(0, std::min(5000000, layout.offPulse)));
        a.mulAdd(5000001, (uint32_t)std::max(0, std::min(5000000, layout.onPulse)));
    }
    a.mulAdd(120001, (uint32_t)std::max(0, std::min(120000, layout.initialHullHeat)));

    for (int y = 5; y >= 0; --y) {
        for (int x = 8; x >= 0; --x) {
            (void)w;
            const LayoutCell &lc = layout.at(x, y);
            const ComponentSpec *spec = componentById(lc.compId);
            if (!spec) {
                a.mulAdd(59, 0);
                continue;
            }
            int id = spec->expId;
            int defA = defaultAutomationThreshold(*spec, version);
            int effHeat = acceptsInitialHeat(spec, version) ? lc.initialHeat : 0;
            int effThresh = lc.hasAutomationThreshold ? lc.automationThreshold : defA;
            int effPause = lc.hasReactorPause ? lc.reactorPause : 0;
            bool autoDiff = layout.automated &&
                    (effThresh != defA || effPause != 0);
            bool needMeta = effHeat > 0 || autoDiff;
            if (needMeta) {
                if (layout.automated) {
                    a.mulAdd(10001, (uint32_t)std::max(0, std::min(10000, effPause)));
                    a.mulAdd(1080001, (uint32_t)std::max(0, std::min(1080000, effThresh)));
                }
                a.mulAdd(1080001, (uint32_t)std::max(0, std::min(1080000, effHeat)));
                a.mulAdd(2, 1);
            } else {
                a.mulAdd(2, 0);
            }
            a.mulAdd(59, (uint32_t)std::max(0, std::min(58, id)));
        }
    }
    a.mulAdd(2, layout.automated ? 1u : 0u);
    a.mulAdd(2, layout.pulsed ? 1u : 0u);
    a.mulAdd(256, 3);
    res.ok = true;
    res.code = "erp=" + a.toBase64();
    return res;
}

TokenExportResult exportOldCode(const Layout& layout, const VersionProfile& version)
{
    TokenExportResult res;
    for (int y = 0; y < 6; ++y) {
        for (int x = 0; x < 9; ++x) {
            const ComponentSpec *spec = componentById(layout.at(x, y).compId);
            if (spec && spec->expId == 0) {
                res.error = "Old hex format cannot represent: " + spec->name;
                return res;
            }
        }
    }
    std::string out;
    char buf[8];
    for (int y = 0; y < 6; ++y) {
        for (int x = 0; x < 9; ++x) {
            const LayoutCell &lc = layout.at(x, y);
            const ComponentSpec *spec = componentById(lc.compId);
            int id = spec ? spec->expId : 0;
            std::snprintf(buf, sizeof(buf), "%02X", id);
            out += buf;
            if (spec) {
                int defA = defaultAutomationThreshold(*spec, version);
                int effHeat = acceptsInitialHeat(spec, version) ? lc.initialHeat : 0;
                bool h = effHeat > 0;
                bool a = layout.automated && lc.hasAutomationThreshold && lc.automationThreshold != defA;
                bool p = layout.automated && lc.hasReactorPause && lc.reactorPause != 0;
                if (h || a || p) {
                    out += "(";
                    bool first = true;
                    if (h) {
                        out += "h" + toBase36Str(effHeat);
                        first = false;
                    }
                    if (a) {
                        if (!first) out += ",";
                        out += "a" + toBase36Str(lc.automationThreshold);
                        first = false;
                    }
                    if (p) {
                        if (!first) out += ",";
                        out += "p" + toBase36Str(lc.reactorPause);
                    }
                    out += ")";
                }
            }
        }
    }
    out += "|";
    out += layout.fluidMode ? "f" : "e";
    if (layout.automated) out += "a";
    else if (layout.pulsed) out += "p";
    else out += "s";
    out += layout.usingCoolantInjectors ? "i" : "n";
    if (layout.initialHullHeat > 0) out += toBase36Str(layout.initialHullHeat);
    if (layout.pulsed && layout.onPulse != 5000000) out += "|n" + toBase36Str(layout.onPulse);
    if (layout.pulsed && layout.offPulse != 0) out += "|f" + toBase36Str(layout.offPulse);
    if (layout.pulsed && layout.suspendTemp != 120000) out += "|s" + toBase36Str(layout.suspendTemp);
    if (layout.pulsed && layout.resumeTemp != 120000) out += "|r" + toBase36Str(layout.resumeTemp);
    res.ok = true;
    res.code = out;
    return res;
}

TokenExportResult exportV3Code(const Layout& layout, const VersionProfile& version)
{
    (void)version;
    TokenExportResult res;
    for (int y = 0; y < 6; ++y) {
        for (int x = 0; x < 9; ++x) {
            const ComponentSpec *spec = componentById(layout.at(x, y).compId);
            if (spec && v3IdForKey(spec->key) == 0) {
                res.error = "V3 planner code cannot represent: " + spec->name;
                return res;
            }
        }
    }
    BigUInt a;
    auto writeBits = [&](uint32_t val, int bits) {
        a.shiftLeftBits(bits);
        a.mulAdd(1, val & ((1u << bits) - 1u));
    };
    int timing = layout.maxSimulationTicks == 5000000 ? 0
            : std::max(0, std::min(65535, layout.maxSimulationTicks));
    writeBits((uint32_t)timing, 16);
    writeBits((uint32_t)std::max(0, std::min(6, layout.chambers)), 3);
    for (int x = 0; x < 9; ++x) {
        for (int y = 0; y < 6; ++y) {
            const LayoutCell &lc = layout.at(x, y);
            const ComponentSpec *spec = componentById(lc.compId);
            int id = spec ? v3IdForKey(spec->key) : 0;
            writeBits((uint32_t)id, 7);
            int stack = lc.stackSize > 1 ? lc.stackSize : 1;
            stack = std::max(1, std::min(64, stack));
            if (stack > 1) {
                int code = 64 + (stack - 1);
                writeBits((uint32_t)code, 7);
            }
        }
    }
    int heatUnits = layout.initialHullHeat / 100; // V3 writes the truncated slider value
    if (heatUnits < 0) heatUnits = 0;
    if (heatUnits > 1023) heatUnits = 1023;
    writeBits((uint32_t)heatUnits, 10);
    res.ok = true;
    res.code = a.toBase36();
    return res;
}

} // namespace ic2
