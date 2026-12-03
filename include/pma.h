/*
 * SPDX-License-Identifier: Apache-2.0
 * SPDX-FileCopyrightText:  2026 Tenstorrent USA, Inc.
 */

#ifndef PMA_H
#define PMA_H

#include "helpers.h"

// PMA configuration CSRs pmacfg0 - pmacfg15. When several entries match an
// address, the one with the lowest index wins.
//
// pmacfg: size<<58 | addr<<12 | coh<<8 | cache<<7 | amo<<5 | type<<3 | perm<<0

// CSR number of pmacfg0
#ifndef PMACFG_BASE
#define PMACFG_BASE                 0x7E0
#endif

// CSR number of pmacfg<idx>
#define PMACFG_CSR(idx)             (PMACFG_BASE + (idx))

// Region of 2^size bytes at addr, aligned to its size
#define PMA_REGION(addr, size)      (((size) << 58) | (addr))

// Permissions
#define PMA_R                       (1 << 0)
#define PMA_W                       (1 << 1)
#define PMA_X                       (1 << 2)
#define PMA_RWX                     (PMA_R | PMA_W | PMA_X)

// Memory types
#define PMA_MEMORY                  (0 << 3)
#define PMA_IO_RELAXED              (1 << 3)    // Relaxed ordering
#define PMA_IO_CHANNEL0             (2 << 3)    // Ordered, channel 0
#define PMA_IO_CHANNEL1             (3 << 3)    // Ordered, channel 1

// Atomics, required for cacheable memory
#define PMA_AMO                     (3 << 5)

// Cacheable, for main memory
#define PMA_CACHEABLE               (1 << 7)

// Coherency
#define PMA_COHERENT                (1 << 8)

// Write settings to pmacfg<idx>. Clobbers t0.
#define PMACFG(idx, settings) \
    li   t0, settings; \
    csrw PMACFG_CSR(idx), t0

// C version
#define C_PMACFG(idx, settings) \
    asm volatile (STRINGIFY(PMACFG(idx, settings)) ::: "t0")

#endif /* PMA_H */
