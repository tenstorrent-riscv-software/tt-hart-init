/*
 * SPDX-License-Identifier: Apache-2.0
 * SPDX-FileCopyrightText:  2026 Tenstorrent USA, Inc.
 */

#ifndef OPENSBI_H
#define OPENSBI_H

#include "helpers.h"

#ifdef HAVE_PLATFORM_H
#include "platform.h"
#endif

// OpenSBI handoff for platforms that boot OpenSBI: hart ID in a0, DTB in a1,
// jump to OPENSBI. The platform defines OPENSBI, the OpenSBI start address,
// and DTB, the device tree address.
//
// A platform that boots OpenSBI fw_dynamic must define FW_DYNAMIC_NEXT_ADDR,
// the address of the stage after OpenSBI. a2 then gets the address of struct
// fw_dynamic_info from init/fw_dynamic.c, otherwise 0.
#ifdef FW_DYNAMIC_NEXT_ADDR
#define FW_DYNAMIC_INFO_ADDR    fw_dynamic_info
#else
#define FW_DYNAMIC_INFO_ADDR    0
#endif

// Assembly version
#define OPENSBI_HANDOFF() \
    lla  a2, FW_DYNAMIC_INFO_ADDR; \
    csrr a0, mhartid; \
    li   a1, DTB; \
    li   t0, OPENSBI; \
    jalr x0, t0, 0

// C version. OPENSBI and DTB are passed as operands, so they can have C
// suffixes such as LU.
#define C_OPENSBI_HANDOFF() asm volatile ( \
    "lla  a2, " STRINGIFY(FW_DYNAMIC_INFO_ADDR) "\n\t" \
    "csrr a0, mhartid\n\t" \
    "li   a1, %0\n\t" \
    "li   t0, %1\n\t" \
    "jalr x0, t0, 0\n\t" \
    :: "i"(DTB), "i"(OPENSBI) \
    : "a0", "a1", "a2", "t0")

#endif /* OPENSBI_H */
