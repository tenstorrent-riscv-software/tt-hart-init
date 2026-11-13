/*
 * SPDX-License-Identifier: Apache-2.0
 * SPDX-FileCopyrightText:  2026 Tenstorrent USA, Inc.
 */

#include "platform_defaults.h"

#ifdef HAVE_PLATFORM_H
#include "platform.h"
#endif

#ifdef FW_DYNAMIC_NEXT_ADDR

// OpenSBI's fw_dynamic_info structure. Built into the platform's image when
// FW_DYNAMIC_NEXT_ADDR is defined. The image must reside in readable memory
// to let OpenSBI read this structure after the handoff.
struct fw_dynamic_info {
    unsigned long magic;
    unsigned long version;
    unsigned long next_addr;
    unsigned long next_mode;
    unsigned long options;
    unsigned long boot_hart;
};

const struct fw_dynamic_info fw_dynamic_info = {
    .magic      = 0x4942534f,       // "OSBI"
    .version    = 2,
    .next_addr  = FW_DYNAMIC_NEXT_ADDR,
    .next_mode  = 1,                // S-mode
    .options    = 0,
    .boot_hart  = -1UL,             // any hart
};

#endif
