/* 
 * SPDX-License-Identifier: Apache-2.0
 * SPDX-FileCopyrightText:  2025-2026 Tenstorrent USA, Inc.
 */

#ifndef PLATFORM_DEFAULTS_H
#define PLATFORM_DEFAULTS_H

// CPU architecture IDs
// Bit [63]: 1 = commercial core
// Bits [62:56]: IP family (0=Ascalon, 1=Babylon)
#define MARCHID_MASK                0xFF00000000000000
#define MARCHID_ASCALON             0x8000000000000000
#define MARCHID_BABYLON             0x8100000000000000

// Internal CSRs
#define C_FECFG2                    0xBC2
#define C_FECFG2_DIS_CSR_VXRM_OPT   (1 << 24)
#define C_LSCFG2                    0xBD2
#define C_LSCFG10                   0xBDA
#define C_LSCFG11                   0xBDB

// menvcfg fields
#define MENVCFG_FIOM                (1 << 0)

// Setup early NME vector trap, 1 by default, 0 disables it
#ifndef SETUP_NMEVEC
#define SETUP_NMEVEC                1
#endif

// -------- CSR settings --------
//
// CPU-specific CSR settings applied by cpu_init. Each constant is 1 by
// default, 0 disables its setting. A platform can redefine them according
// to its chosen configuration.

#ifndef ASCALON_VXRM_OFF
#define ASCALON_VXRM_OFF            1
#endif

#ifndef ASCALON_LSCFG2_8_9
#define ASCALON_LSCFG2_8_9          1
#endif

#ifndef ASCALON_LSCFG10_35
#define ASCALON_LSCFG10_35          1
#endif

#ifndef ASCALON_LSCFG11_16
#define ASCALON_LSCFG11_16          1
#endif

#ifndef ASCALON_MENVCFG_FIOM
#define ASCALON_MENVCFG_FIOM        1
#endif

// -------- Core MMR file base --------
//
// mhartid: |      cluster_id      |      core_id      |
//          | MHARTID_CLUSTER_BITS | MHARTID_CORE_BITS |
//
// The core MMR file base of the current hart is calculated from cluster_id
// and core_id with CORE_MMR_BASE_FORMULA. A platform can redefine the field
// widths, the constants used by the default formula, or the formula itself.

// Custom mhartid layout representation: number of cluster_id bits (1 byte),
// number of core_id bits (1 byte)
#define MHARTID_LAYOUT_BITS(cluster_bits, core_bits) \
                                    (((cluster_bits) << 8) | (core_bits))

// mhartid layout representation, 4 cluster_id and 3 core_id bits by default
#ifndef MHARTID_LAYOUT
#define MHARTID_LAYOUT              MHARTID_LAYOUT_BITS(4, 3)
#endif

// Number of core_id bits in mhartid
#ifndef MHARTID_CORE_BITS
#define MHARTID_CORE_BITS           ((MHARTID_LAYOUT) & 0xff)
#endif

// Number of cluster_id bits in mhartid
#ifndef MHARTID_CLUSTER_BITS
#define MHARTID_CLUSTER_BITS        (((MHARTID_LAYOUT) >> 8) & 0xff)
#endif

// Base address of MMR region
#ifndef MMR_BASE
#define MMR_BASE                    0x40000000
#endif

// Offset of M-mode MMRs in MMR region
#ifndef MMR_M_OFFSET
#define MMR_M_OFFSET                (1 << 25)
#endif

// Cluster ID and core ID positions in MMR address
#ifndef MMR_CLUSTER_SHIFT
#define MMR_CLUSTER_SHIFT           21
#endif
#ifndef MMR_CORE_SHIFT
#define MMR_CORE_SHIFT              16
#endif

// Core MMR file base formula: base = f(cluster, core)
// base may be the same register as cluster. cluster, core and tmp may be
// clobbered.
// Default: MMR_BASE + MMR_M_OFFSET + (cluster << MMR_CLUSTER_SHIFT) +
//          (core << MMR_CORE_SHIFT)
#ifndef CORE_MMR_BASE_FORMULA
#define CORE_MMR_BASE_FORMULA(base, cluster, core, tmp) \
    slli    base, cluster, MMR_CLUSTER_SHIFT; \
    slli    tmp, core, MMR_CORE_SHIFT; \
    add     base, base, tmp; \
    li      tmp, MMR_BASE + MMR_M_OFFSET; \
    add     base, base, tmp
#endif

// Offset of NMEVEC MMR in core MMR file
#define NMEVEC_MMR_OFFSET           0x28

// Used to link ELF
#define INIT_BASE_ADDR              0x0

// Stack location and size per each core
#ifndef STACK_TOP
#define STACK_TOP                   0x10000000LU
#endif
#ifndef STACK_SIZE
#define STACK_SIZE                  0x1000LU
#endif

#endif /* PLATFORM_DEFAULTS_H */
