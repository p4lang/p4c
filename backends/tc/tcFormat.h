/*
 * SPDX-FileCopyrightText: 2026 Mojatatu Networks
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef BACKENDS_TC_TCFORMAT_H_
#define BACKENDS_TC_TCFORMAT_H_

#include "absl/strings/str_cat.h"
#include "lib/big_int.h"
#include "lib/cstring.h"
#include "lib/stringify.h"

namespace P4::TC {

// iproute2 splices a value wider than 64 bits out of the text: the first
// sixteen digits are the high half and the rest the low half, and a shorter
// string is shifted left instead of being right-aligned. A value with leading
// zero nibbles therefore has to be written at its full width, or the runtime
// reads a different number than the program declared.
inline cstring formatWideHex(const big_int &value, unsigned width) {
    std::string text = Util::toString(value, 0, false, 16).c_str();
    size_t digits = text.size() - 2;  // the count after the "0x" prefix
    size_t wanted = (width + 3) / 4;
    if (digits < wanted) text.insert(2, wanted - digits, '0');
    return cstring(text);
}

// iproute2 reads a value in the lexical form its declared tc type asks for:
// an address for the address types, and hexadecimal for an integer too wide
// for its 64-bit parsers. Everything narrower takes decimal or hexadecimal;
// keys keep hexadecimal so that a value and the mask after it read as a pair.
inline cstring formatTcValue(cstring tcType, unsigned width, bool isSigned, const big_int &value,
                             bool narrowHex) {
    if (tcType == "ipv4") {
        auto byte = [&](int shift) { return static_cast<unsigned>((value >> shift) & 0xff); };
        return cstring(absl::StrCat(byte(24), ".", byte(16), ".", byte(8), ".", byte(0)));
    }
    if (tcType == "ipv6") {
        std::string address;
        for (int shift = 112; shift >= 0; shift -= 16) {
            absl::StrAppend(&address, shift == 112 ? "" : ":",
                            absl::Hex(static_cast<unsigned>((value >> shift) & 0xffff)));
        }
        return cstring(address);
    }
    if (tcType == "macaddr") {
        std::string address;
        for (int shift = static_cast<int>(width) - 8; shift >= 0; shift -= 8) {
            absl::StrAppend(&address, address.empty() ? "" : ":",
                            absl::Hex(static_cast<unsigned>((value >> shift) & 0xff)));
        }
        return cstring(address);
    }
    if (width > 64) return formatWideHex(value, width);
    if (narrowHex) return Util::toString(value, 0, false, 16);
    return Util::toString(value, 0, isSigned, 10);
}

// iproute2 reads an ipv6 mask as exactly sixteen hex bytes.
inline cstring formatConstMask(cstring tcType, const big_int &mask) {
    if (tcType != "ipv6") return Util::toString(mask, 0, false, 16);
    std::string digits;
    for (int shift = 120; shift >= 0; shift -= 8) {
        absl::StrAppend(&digits,
                        absl::Hex(static_cast<unsigned>((mask >> shift) & 0xff), absl::kZeroPad2));
    }
    return cstring("0x" + digits);
}

}  // namespace P4::TC

#endif  // BACKENDS_TC_TCFORMAT_H_
