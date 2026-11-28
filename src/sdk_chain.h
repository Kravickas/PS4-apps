// The process SDK versions DmemTest runs at, in order: SDK 1.00 (eboot.bin, create-fself's default)
// and every released version at which a rule changes on FW 12.02 (1.70, 2.00, 2.50, 3.00, 3.50, 5.00),
// and every released version from 5.00 to 5.50 (fpPS4 kern: from 5.50 merging no longer compares the
// caller, not measured yet; DmemTest FW7-FW9),
// found by running every released version from 1.00 to 9.50 (analysis/VERIFY.md). The others are
// built as sdk/eboot_<version>.bin; the Makefile reads this list. SDK 10.00 and above are a package
// of their own (sdk_chain10.h, make SDK10=1).
#pragma once
#include <stdint.h>
static const uint32_t g_chain_sdks[] = {
    0x01000051,
    0x01708001,
    0x02008001,
    0x02508001,
    0x03008001,
    0x03508001,
    0x05008001,
    0x05018001,
    0x05038001,
    0x05058001,
    0x05508001,
    // round 135: the versions between 5.50 and 10.00. The rename walk of SetVirtualRangeName (FR15,
    // FR16, FR21, FR24, FR28, FR32, FR34, FR35) is one way up to 5.50 and the other at 10.00 and
    // 12.00 (measured); these runs say where it changes.
    0x06008001,
    0x06508001,
    0x07008001,
    0x07508001,
    0x08008001,
    0x08508001,
    0x09008001,
    0x09508001,
};
static const int g_chain_n = (int)(sizeof(g_chain_sdks) / sizeof(g_chain_sdks[0]));
