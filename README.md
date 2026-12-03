# RISC-V HART INITIALIZATION FRAMEWORK

## OVERVIEW

This project is a lightweight, relocatable HART initialization framework for
Tenstorrent RISC-V platforms. It is designed to be relocatable, customizable,
and serves as a minimal foundation for initializing CPU cores before handing
off to platform-specific code (bootloaders, firmware, etc.).

The core principle is CPU initialization code in init/ folder that performs
initial hardware setup (with runtime CPU detection) before jumping to
platform-defined entry point.

## FEATURES

* Relocatable Code: Generated .bin file can be loaded and run from any memory
  address.
* Runtime CPU Detection: Single binary supports multiple CPU types via marchid
  CSR detection.
* GCC & Clang Support: Build with selected RISC-V toolchain.
* Default Safety Handler: Includes a default, overridable Non-Maskable Exception
  (NME) handler.

## BOOT FLOW

The boot process consists of CPU initialization followed by platform code:

**CPU Initialization (init/):**
The init folder contains hardware initialization code. At runtime, the
marchid CSR is read to detect the CPU type and dispatch to the appropriate
init routine. This code performs critical hardware pre-initialization (FPU,
vector unit, NME setup) and then jumps to the `platform_entry` symbol,
which must be defined by the platform code.

**Platform Code (handoff/, etc.):**
Platform-specific folders define the `platform_entry` symbol as their entry
point. The default `platform_entry` is a weak symbol that simply halts the
HART, so platform code will automatically override it. Platform code can
include its own linker script (.ld) for memory layout control and a
`platform.h` to override default configuration constants.

## PROJECT ORGANIZATION

**init/:**
Contains CPU initialization code with runtime detection. The init.S file
reads the marchid CSR to determine the CPU type and performs appropriate
CPU-specific initialization (FPU, vector unit, etc.). Also includes the
generic linker script (init.ld).

**include/:**
Shared headers available to all build targets.

**Root-level folders:**
Build targets (platforms, examples, tests).

**Root-level source files:**
Any .c or .S files in the root directory are compiled into the default
target: hart-init.elf and hart-init.bin.

## HOW TO BUILD

Prerequisites: A RISC-V toolchain (GCC or Clang).

You can configure the build using the `CROSS_COMPILE` and `COMPILER` make
variables.

- `CROSS_COMPILE`: The toolchain prefix (e.g., `riscv64-unknown-elf-`).
- `COMPILER`: The compiler to use (`gcc` or `clang`).

Build Commands:

- `make`: Compiles the root project.
  Output: `hart-init.elf` and `hart-init.bin`
- `make <PLATFORM>`: Compiles a specific platform.
  Example: `make handoff` produces `handoff/handoff.bin`
- `make clean`: Cleans the root project build artifacts.
- `make clean-<PLATFORM>`: Cleans a specific platform folder.
  Example: `make clean-handoff`.
- `make clean-all`: Cleans all build artifacts from all folders.

Binary naming convention: `<platform>.bin` (e.g., handoff.bin)

## CONFIGURATION AND CUSTOMIZATION

**Platform Constants:**
You can override default hardware constants by creating a `platform.h`
file inside your platform directory. The default values are in
`include/platform_defaults.h`:

```
#define SETUP_NMEVEC              1
    Setup early NME vector trap, 0 disables it, e.g.
    make EXTRA_CFLAGS="-DSETUP_NMEVEC=0" c2opensbi

#define INIT_BASE_ADDR            0x0
    Used to link the ELF file.
```

**Core MMR File Base:**
The early NME handler is installed through the core MMR file of each hart.
Its base address is calculated from mhartid:

```
mhartid: |      cluster_id      |      core_id      |
         | MHARTID_CLUSTER_BITS | MHARTID_CORE_BITS |

base = CORE_MMR_BASE_FORMULA(cluster_id, core_id)
```

The following can be redefined in `platform.h`, from the simplest change to
the most flexible one:

```
#define MHARTID_LAYOUT            MHARTID_LAYOUT_BITS(4, 3)
    mhartid layout representation: number of cluster_id bits (1 byte),
    number of core_id bits (1 byte). Built with
    MHARTID_LAYOUT_BITS(cluster_bits, core_bits). A platform sets it to
    the mhartid layout of its SoC.

#define MHARTID_CORE_BITS         3
#define MHARTID_CLUSTER_BITS      4
    Number of core_id and cluster_id bits in mhartid, taken from
    MHARTID_LAYOUT.

#define MMR_BASE                  0x40000000
    Base address of MMR region.

#define MMR_M_OFFSET              (1 << 25)
#define MMR_CLUSTER_SHIFT         21
#define MMR_CORE_SHIFT            16
    Constants of the default formula:
    MMR_BASE + MMR_M_OFFSET + (cluster_id << MMR_CLUSTER_SHIFT) +
    (core_id << MMR_CORE_SHIFT)

#define CORE_MMR_BASE_FORMULA(base, cluster, core, tmp)
    Assembly macro calculating the core MMR file base into the base register
    from the cluster and core registers. base may be the same register as
    cluster; cluster, core and tmp may be clobbered.
```

These constants are already defined when `platform.h` is included, so
redefine them with `#undef` and `#define`. A redefinition inside `#ifndef`
has no effect. A constant the platform doesn't redefine can also be set at
build time with `-D`. Quote a value with parentheses or spaces for the shell:

```
make EXTRA_CFLAGS="-DMHARTID_LAYOUT='MHARTID_LAYOUT_BITS(5, 1)'" c2opensbi
```

A platform with a different MMR region base:

```
#undef  MMR_BASE
#define MMR_BASE                  0x80000000
```

The same at build time: `make EXTRA_CFLAGS="-DMMR_BASE=0x80000000" handoff`.

A platform with 32 clusters. In the default layout, the M-mode bit of the MMR
address is right above the cluster_id field, so it moves too:

```
#undef  MHARTID_CLUSTER_BITS
#define MHARTID_CLUSTER_BITS      5

#undef  MMR_M_OFFSET
#define MMR_M_OFFSET              (1 << 26)
```

A platform with its own formula, with a fixed per-cluster stride:

```
#undef  MMR_BASE
#define MMR_BASE                  0x80000000

#undef  MHARTID_CLUSTER_BITS
#define MHARTID_CLUSTER_BITS      2

#undef  CORE_MMR_BASE_FORMULA
#define CORE_MMR_BASE_FORMULA(base, cluster, core, tmp) \
    li      tmp, 0x1000000;  /* cluster stride */ \
    mul     base, cluster, tmp; \
    slli    tmp, core, 18;   /* core stride */ \
    add     base, base, tmp; \
    li      tmp, MMR_BASE; \
    add     base, base, tmp
```

If a formula cannot be expressed with a macro, a platform can provide its own
`core_mmr_base` function. See `init/init.S` for the calling convention.

**PMA:**
The generic `pma_init` in `init/init.S` sets up a default PMA map. A platform
with a different memory map provides its own `pma_init`. `include/pma.h` has
macros to build and write pmacfg values, for example:

```
PMACFG(11, PMA_REGION(0x80000000, 31) | PMA_IO_CHANNEL1 | PMA_RWX)
```

**CPU Detection:**
By default, the code will hang if the CPU marchid is not recognized. This
ensures that the code only runs on validated hardware. For testing on
incomplete simulators or development platforms, you can relax the marchid
check (this will skip CPU-specific initialization):

```
make EXTRA_CFLAGS="-DRELAXED_MARCHID" handoff
```

Note: Generic initialization (GPR, NME vector setup) always runs regardless
of this flag. CPU-specific initialization (FPU, vector unit) is skipped
when the marchid doesn't match a known CPU and RELAXED_MARCHID is set. This
allows testing platform code on platforms that don't implement correct
marchid values.

**CSR Settings:**
`cpu_init` applies the CPU-specific CSR settings in the "CSR settings" section
of `include/platform_defaults.h`. Each constant there is 1 by default, 0
disables its setting. A platform can redefine them according to its chosen
configuration.

**Linker and Relocatability:**
The code is designed to be fully relocatable. The `INIT_BASE` variable in
the linker script (`init/init.ld`) is set to `0x0` by default. While the code
itself is position-independent, this variable allows a next-stage linker to
offset sections relative to the start of the init code if needed.

## WRITING RELOCATABLE CODE

To ensure your C code remains position-independent and works correctly in a
relocatable bootloader, you should never access global variables or string
literals directly.

Instead, use the helper macros provided in include/helpers-c.h:

`ACCESS_GLOBAL_VAR_PROLOGUE()` – Stores the relocation delta in a local variable.
Must be called once at the beginning of a function if you want to access globals
via `GET_PTR()`.

`GET_PTR(symbol)` – Returns a runtime pointer to the specified global variable or
literal, accounting for relocation. Use this instead of directly referencing the
symbol.

## EXCEPTION HANDLING

A default Non-Maskable Exception (NME) vector (`nmevec`) is provided as a weak
symbol. By default, it halts the HART that triggered the exception. You can
provide your own implementation of `nmevec` in your platform code to define
custom behavior.

## EXAMPLES

**c-runtime:**
The `c-runtime` directory provides an example demonstrating how to:
1. Set up a basic C environment (e.g., stack pointer).
2. Implement `platform_entry` using C-style functions.
3. Access global variables and string literals in relocatable code.
4. Use normal C functions (like an embedded `memcpy`).
5. Alternatively, override constants dynamically at build time using
   `EXTRA_CFLAGS`, e.g., `make EXTRA_CFLAGS="-DSTACK_TOP=0x70001000LU \
    -DSTACK_SIZE=0x2000LU" \ c-runtime`.
The compiled output will halt the HART after running the demonstration code.

**c2opensbi:**
The `c2opensbi` directory provides an example demonstrating how to:
1. Implement `platform_entry` using C-style functions.
2. Jump to OpenSBI with `C_OPENSBI_HANDOFF()` from `include/opensbi.h`.
   Other platforms that boot OpenSBI can use it too, or `OPENSBI_HANDOFF()`
   from assembly.
3. Control memory locations and sizes (OpenSBI, DTB, etc.) by defining
   constants in `platform.h`.
4. Alternatively, override these constants dynamically at build time using
   `EXTRA_CFLAGS`, e.g., `make EXTRA_CFLAGS="-DOPENSBI=0x80010000LU \
    -DDTB=0x83205000LU" c2opensbi`.
5. Boot OpenSBI fw_dynamic by defining `FW_DYNAMIC_NEXT_ADDR`, the address of
   the stage after OpenSBI, in `platform.h`, e.g.,
   `#define FW_DYNAMIC_NEXT_ADDR 0x80200000LU`, or at build time, e.g.,
   `make EXTRA_CFLAGS="-DFW_DYNAMIC_NEXT_ADDR=0x80200000LU" c2opensbi`. The
   handoff then passes `struct fw_dynamic_info` in a2.

**handoff:**
The `handoff` directory provides a minimalist, assembly-only platform
implementation. Its purpose is to immediately hand off control to another
payload.
It demonstrates how to:
1. Perform basic platform initialization.
2. Clean the general-purpose registers (not required but mimics fresh HW state).
3. Jump to a generic payload address.
4. Define the `PAYLOAD` address in `platform.h`, which can also be
   overridden at build time, e.g., `make EXTRA_CFLAGS="-DPAYLOAD=0x90000000" \
   handoff`.

## CONTRIBUTING

See [CONTRIBUTING.md](CONTRIBUTING.md) for how to report issues and submit
changes.

## LICENSE

This project is licensed under the Apache License, Version 2.0.

* [LICENSE](LICENSE) - the Apache 2.0 license text.
* [LICENSE_understanding.txt](LICENSE_understanding.txt) - clarification of how
  the license applies.

Copyright 2025-2026 Tenstorrent USA, Inc.
