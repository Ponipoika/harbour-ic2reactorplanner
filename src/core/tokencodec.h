#ifndef IC2_TOKENCODEC_H
#define IC2_TOKENCODEC_H

#include "types.h"

#include <string>
#include <vector>

namespace ic2 {

struct TokenParseResult {
    bool ok = false;
    std::string error;
    std::string format;
    Layout layout;
    std::vector<std::string> warnings;
};

TokenParseResult parseToken(const std::string& input, const VersionProfile& version);

struct TokenExportResult {
    bool ok = false;
    std::string code;
    std::string error;
};

TokenExportResult exportErpCode(const Layout& layout, const VersionProfile& version);
TokenExportResult exportOldCode(const Layout& layout, const VersionProfile& version);
TokenExportResult exportV3Code(const Layout& layout, const VersionProfile& version);

// Exposed for the test harness.
class BigUInt {
public:
    std::vector<uint32_t> limbs; // little-endian base 2^32, empty means zero

    BigUInt() {}
    bool isZero() const;
    void trim();
    void mulAdd(uint32_t mul, uint32_t add);
    uint32_t divMod(uint32_t div);
    uint32_t takeBits(int bits);
    void shiftRightBits(int bits);
    void shiftLeftBits(int bits);

    std::vector<uint8_t> toBytesBE() const;
    static BigUInt fromBytesBE(const std::vector<uint8_t>& bytes);
    static BigUInt fromBase36(const std::string& s);
    std::string toBase36() const;

    static bool base64Decode(const std::string& s, std::vector<uint8_t>& out);
    static std::string base64Encode(const std::vector<uint8_t>& in);
    static BigUInt fromBase64(const std::string& s, bool *ok);
    std::string toBase64() const;
};

} // namespace ic2

#endif
