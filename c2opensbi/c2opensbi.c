/*
 * SPDX-License-Identifier: Apache-2.0
 * SPDX-FileCopyrightText:  2025-2026 Tenstorrent USA, Inc.
 *
 * c2opensbi.c
 *
 * Platform code for jumping to OpenSBI bootloader.
 *
 */

#include <stdint.h>
#include <stddef.h>

#include "helpers.h"
#include "helpers-c.h"
#include "platform.h"
#include "opensbi.h"


// In CLANG 'naked' functions can't use any non-ASM statement, so in order to
// jump to normal 'main' we have to call setup_stack() first. As this is a
// minimalist example, skip 'main'.
__attribute__((naked, noreturn)) void platform_entry(void) {
    asm volatile("jal pma_init");

    C_OPENSBI_HANDOFF();

    C_IDLE();
}
