# S8-iOS (`dreamlte` / SM-G950F) Session Handoff

**Date:** 2026-12-05
**Device:** Samsung Galaxy S8 (`SM-G950F`, `dreamlte`, Exynos 8895, Mali-G71 MP20)
**ADB Serial (TWRP):** `ce01182192eadb2005`
**Tracker:** https://hackios.appaiproxy.com/device/s8 (`WiktorWdowiak/s8-ios`, `main`)

---

## 1. What Works & Verified Milestones

1. **Stage-0 Probe (`probe.Image`, `DECON_F = 0x12860000`):**
   - Verified on hardware (`EL=1`, `SCTLR=0x30C5183E`, `FDT=0x8A000000`, `IMAGE=0x80090000`, `MIDR=0x410FD034` Cortex-A53, `MPIDR=0x80000100`, `MMFR0=0x1122`, `16K PAGES: NO`, `CNTFRQ=0`, `TRIG=0x1291`).
2. **TWRP Environment & Backups:**
   - Original `BOOT` (`/dev/block/sda7`, `41,943,040` bytes) backed up to scratch `boot-backup.img`.
   - `SYSTEM` (`/dev/block/sda17`) flashed with `userland/system.apfs` (`2,638,880,768` bytes, iOS 16.5 `20F66`).
   - TWRP `ramoops` in this recovery image is `0x8000@0x92000000` (32 KiB `log_pstore`, smaller than `Floppikrob/ios-galaxy-s8`'s 2 MiB `0x92080000`/`0x92180000` zones).
3. **Reference Research (`Floppikrob/ios-galaxy-s8`):**
   - Cloned to `/tmp/ios-galaxy-s8` in WSL (`README.md`, `DREAMLTE_PROGRESS.md`, `shim/dreamlte/`, `tools/mkadt_dreamlte.py`, `xnu/patches/0124-dreamlte-s8.patch`).
   - Confirmed `shim/dreamlte` boots on our S8, zeroes the `0x880000000` (512 MiB) high RAM bank, unmasks DECON, wakes UFS, initializes S2MPS17 PMIC/RTC, prints `JUMP TO XNU`, and jumps cleanly into `hakios-kernel`.
4. **`dreamlte` ADT & XNU Entry:**
   - Created `~/s8-ios/tools/ios27/mkadt_dreamlte.py` (`samsung,dreamlte` / `samsung,exynos8895`, `cpu0..3` at `0x100..0x103`, GIC-400 at `0x10201000`/`0x10202000`, UFS at `0x11120000`).
   - Confirmed `hakios-kernel` (`xnu-8796.121.2`, `BCM2837` 4K config, 0 LSE instructions) enters `_start_first_cpu` (**RED** bar), builds `_bootstrap_pagetables` (**YELLOW** bar), and reaches `common_start` right before `MSR_SCTLR_EL1_X0` (**BLUE** bar).

---

## 2. Current Blocker

- **`MSR_SCTLR_EL1_X0` (`M=1` MMU enable) in `osfmk/arm64/start.s`:**
  - Execution consistently stops at **BLUE** (immediately before `MSR_SCTLR_EL1_X0`).
  - Tested and ruled out:
    - `C=1` / `I=1` cacheability alone (`SCTLR_EL1_DEFAULT & ~0x1004` still failed before `GREEN`/`PINK`).
    - `0xcc000000` post-MMU visibility (even a temporary MMU-off toggle right after `MSR_SCTLR_EL1_X0; isb sy` never drew `GREEN`).
    - `create_bootstrap_mapping` L2 table walk (even direct 1 GiB L1 blocks `L1[34]=0x880000601` and `L1[3]=0xc0000601` with PA `VBAR_EL1` failed before `GREEN`/`PINK`).
  - **Next immediate test:** `task-1106` built a test with non-cacheable table walk `TCR_EL1 = 0x00000002801a251a` (`IRGN0=0, ORGN0=0, SH0=0`) and `SCTLR_EL1 = 0x30c5083b` (S-Boot bits + `M=1`), not yet flashed.

---

## 3. Workspace Notes & Cleanup Needed Before Commit

- **Two workspaces:**
  - Git repo: `C:\Users\wiktorw\.t3\projects\s8-ios` (contains `xnu-src/xnu-8796.121.2` with temporary debug color-bar edits in `osfmk/arm64/start.s` and `osfmk/arm/arm_init.c`).
  - WSL fast ext4 workspace: `~/s8-ios/` (contains `tools/ios27/mkadt_dreamlte.py` and Exynos 8895 `xnuloader/sboot/` edits).
- **Leftover UI strings in `xnuloader/sboot/`:** Starbite UI files (`recovery.c`, `em.c`, `intro7.c`, `menu7.c`, `usb_desc.c`) still display `"Galaxy S9"` / `starlte` strings from `Scion-Project/scion-starlte` and need updating when syncing `sboot/` back to git.
- **Scratch artifacts:** `xnu-dreamlte-floppi.img`, `boot-backup.img`, `dreamlte-fdt.dts`, `make_dreamlte_adt.py` are in the conversation scratch directory.

---

## 4. Next Steps

1. Flash and test the `TCR_EL1 = 0x00000002801a251a` + `SCTLR_EL1 = 0x30c5083b` build (or compare `start.s` / `proc_reg.h` against `Floppikrob/ios-galaxy-s8`'s `A5XELTE` config) to get past `MSR_SCTLR_EL1_X0` into `arm_init()`.
2. Port `0124-dreamlte-s8.patch` early-boot fixes (`arm_vm_init` L3 budget + slide=0, `DECON_F` `0x12860070` trigger, `sweet_early` console) into `s8-ios` (`Scion-Project/scion-kernel`) so `vc_initialize()` renders `-v` boot text.
3. Clean up temporary debug bars in `start.s`/`arm_init.c`, sync `mkadt_dreamlte.py` + `sboot/` (`dreamlte` strings & registers) to `C:\Users\wiktorw\.t3\projects\s8-ios`, and commit/push.
4. Once `hakios-kernel` reaches `launchd`, enable `exynos_dpu`, `s6sy761`, `ufs`, and `mali` (Panfrost GLES) in `dreamlte.config`.
