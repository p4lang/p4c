/*
 * SPDX-FileCopyrightText: 2026 Mojatatu Networks
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <gtest/gtest.h>

#include "backends/tc/tcFormat.h"
#include "lib/big_int.h"

namespace P4::TC {

namespace {

struct TcValueCase {
    const char *tcType;
    unsigned width;
    bool isSigned;
    const char *value;
    bool narrowHex;
    const char *expected;
};

void PrintTo(const TcValueCase &c, std::ostream *os) {
    *os << c.tcType << '/' << c.width << " value " << c.value << " expected " << c.expected;
}

class TcValue : public ::testing::TestWithParam<TcValueCase> {};

TEST_P(TcValue, FormatsLikeIproute2) {
    const auto &c = GetParam();
    EXPECT_EQ(formatTcValue(cstring(c.tcType), c.width, c.isSigned, big_int(std::string(c.value)),
                            c.narrowHex),
              c.expected);
}

INSTANTIATE_TEST_SUITE_P(TcFormatter, TcValue,
                         ::testing::Values(
                             // An address type is written in address syntax.
                             TcValueCase{"ipv4", 32, false, "0x0a000001", true, "10.0.0.1"},
                             TcValueCase{"ipv6", 128, false, "0x20010db8000000000000000000000001",
                                         true, "2001:db8:0:0:0:0:0:1"},
                             TcValueCase{"ipv6", 128, false, "0x00010db8000000000000000000000000",
                                         true, "1:db8:0:0:0:0:0:0"},
                             // A key keeps hexadecimal; a value takes decimal unless the key asks
                             // for hexadecimal.
                             TcValueCase{"", 32, false, "13", true, "0xd"},
                             TcValueCase{"", 32, false, "13", false, "13"},
                             TcValueCase{"", 32, true, "-13", false, "-13"},
                             // A value wider than 64 bits is written at its full width, zeros
                             // included, because iproute2 shifts a short string instead of
                             // right-aligning it.
                             TcValueCase{"", 128, false, "0x0123456789abcdef0123456789abcdef", true,
                                         "0x0123456789abcdef0123456789abcdef"},
                             TcValueCase{"", 128, false, "0xfedcba98765432100123456789abcdef", true,
                                         "0xfedcba98765432100123456789abcdef"},
                             TcValueCase{"", 128, false, "1", true,
                                         "0x00000000000000000000000000000001"}));

struct TcMaskCase {
    const char *tcType;
    const char *mask;
    const char *expected;
};

void PrintTo(const TcMaskCase &c, std::ostream *os) {
    *os << c.tcType << " mask " << c.mask << " expected " << c.expected;
}

class TcMask : public ::testing::TestWithParam<TcMaskCase> {};

TEST_P(TcMask, FormatsLikeIproute2) {
    const auto &c = GetParam();
    EXPECT_EQ(formatConstMask(cstring(c.tcType), big_int(std::string(c.mask))), c.expected);
}

INSTANTIATE_TEST_SUITE_P(TcFormatter, TcMask,
                         ::testing::Values(
                             // iproute2 reads an ipv6 mask as exactly sixteen hex bytes.
                             TcMaskCase{"ipv6", "0x00ffffff000000000000000000000000",
                                        "0x00ffffff000000000000000000000000"},
                             TcMaskCase{"ipv6", "0xffffffffffffffffffffffffffffffff",
                                        "0xffffffffffffffffffffffffffffffff"},
                             // Every other type keeps the short hexadecimal form.
                             TcMaskCase{"ipv4", "0xff000000", "0xff000000"},
                             TcMaskCase{"", "0xd", "0xd"}));

}  // namespace

}  // namespace P4::TC
