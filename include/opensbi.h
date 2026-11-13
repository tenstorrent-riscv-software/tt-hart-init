/*
 * SPDX-License-Identifier: Apache-2.0
 * SPDX-FileCopyrightText:  2026 Tenstorrent USA, Inc.
 */

#ifndef OPENSBI_H
#define OPENSBI_H

// OpenSBI handoff for platforms that boot OpenSBI: hart ID in a0, DTB in a1,
// jump to OPENSBI. The platform defines OPENSBI, the OpenSBI start address,
// and DTB, the device tree address.

// Assembly version
#define OPENSBI_HANDOFF() \
    csrr a0, mhartid; \
    li   a1, DTB; \
    li   t0, OPENSBI; \
    jalr x0, t0, 0

// C version. OPENSBI and DTB are passed as operands, so they can have C
// suffixes such as LU.
#define C_OPENSBI_HANDOFF() asm volatile ( \
    "csrr a0, mhartid\n\t" \
    "li   a1, %0\n\t" \
    "li   t0, %1\n\t" \
    "jalr x0, t0, 0\n\t" \
    :: "i"(DTB), "i"(OPENSBI) \
    : "a0", "a1", "t0")

#endif /* OPENSBI_H */
