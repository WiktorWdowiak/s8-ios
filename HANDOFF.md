# S8-iOS (`dreamlte` / SM-G950F) Session Handoff

**Date:** 2026-12-08
**Device:** Samsung Galaxy S8 (`SM-G950F`, `dreamlte`, Exynos 8895, Mali-G71 MP20)
**Tracker:** https://hackios.appaiproxy.com/device/s8 (`WiktorWdowiak/s8-ios`, `main`)

---

## 1. What Works (proven by photos/logs)

1. **Boot shim & XNU entry (`hakios-kernel`, `xnu-8796.121.2`):** `shim/dreamlte` brings up DECON, UFS, S2MPS17 PMIC/RTC and jumps into XNU; `1440x2960` framebuffer active.
2. **8-core SMP:** `< 4 GB` PSCI trampoline (`0x81000000`, `osfmk/arm64/psci_smp.c`). `hw.ncpu 8, hw.activecpu 8`.
3. **iOS 16.5 (`20F66`) reaches the SpringBoard Home Screen (CPU rendering).** Settings -> General -> About, Spotlight and the on-screen keyboard work (~15-20 min boot on CPU rendering).
   - `dreamlte-2g.adt` uses `0x80000000` (2 GiB, high bank `0x880000000`), giving `/private/var` (`ramfs`) 512 MiB.
4. **Display (`exynos_dpu` + `s6e3ha8`) & `fb_flip=1`:** Adapted from `olivia-hye/scion-greatlte`. `MiniIOMobileFramebuffer` 3-buffer page flip (`fb_flip=1 fb_rt=1 fb_filter=0 ca_vbl=1 fb_ca_hz=120 panel=1`) works and reaches the Apple logo. (`fb_dpp=1 fb_zc=1` / `VGF0` froze scan-out after `vfs_switch_root` on Exynos 8895 and was removed.)
5. **GPU (`Mali-G71 MP20` + Mesa `25.0.7` Panfrost):**
   - `mali=9` (`drivers/gpu/mali/hakios.mali.c`, `0x60A0` reported as `0x6000` for Panfrost, `EXYNOS_MALI_PA 0x13900000`, `EXYNOS_PMU_G3D_CONF 0x40E0` / `STAT 0x40E4`, `EXYNOS_MALI_DTZPC_G3D 0`) powers all 20 shader cores (`0x17771777`), passes both GPU test jobs (`0xc0ffee01`), and `backboardd` initializes `hakios-gl` (`Mali-G71 (Panfrost)`, `1125 x 2313`) and submits `kPanfrostSubmit` (`0x40`) / BO requests (`0x42`-`0x45`, `0x7d`, `0x7e`) returning `0`.
   - Fixed `pll_mhz()` in `drivers/gpu/mali/hakios.mali.c` to return `546` when `cmu_g3d == 0` (previously dereferenced `0x140`, causing `ESR_EL1 0x96000010` on `cpu 2` after `backboardd`'s first GPU job).
6. **Input:** `s6sy761` touch (`hsi2c_23` with USI_V1 repeated START in `hakios.exynos_hsi2c.c`) and `exynos_keys` (power, volume up/down, Bixby) reach `backboardd`.
7. **Exynos 8895 ACPM/DVFS & Power/Thermal drivers:**
   - `exynos_acpm` (`hakios.exynos_acpm.c`) updated to still run 8895 `MIF`/`INT`/`G3D` (`0x0B040004`, `546 MHz`) ACPM DVFS calls when `cpufreq_gov=1` is active.
   - `exynos_tmu`, `exynos_cpufreq`, `exynos_poweroff`, and `max77705` updated to detect `/arm-io` `compatible == "samsung,exynos8895-io"` / `"dreamlte"` (fixing an earlier `0x10` abort from Exynos 9810 `CMU_PERIS` fallback).

## 2. Observations / Open Issues

- **iOS `20H392` (`16.7.16`) with `mali=9 gpu=1` stalls/loops before Home Screen:**
  - `sysimage/unpack.sh` and `userland/build.sh` were updated to support `20H392` (`16.7.16`, with `com.apple.sleepd` added to `DARWIN_JOBS` and `GL=1 NO_AIR=1` packaging Mesa Panfrost `libOSMesa.8.dylib`).
  - With `mali=9 gpu=1` + the `pll_mhz()` fix, the phone boots cleanly to the Apple logo (no `0x10` abort). After ~18 minutes, service logs appear (e.g. `findmy`, `SpringBoard`), then it returns to the Apple logo and prints further logs a couple minutes later without reaching the Home Screen.
  - Needs investigation: capture/pull `/var/log` or `last_kmsg` / `os_log` to see whether `20H392` userland/dyld/services or `libhakios.gl.dylib` / `HakiosMali` / `SpringBoard` hooks are incompatible with `16.7.16` (vs `16.5` `20F66`, which previously reached the Home Screen on CPU rendering).
- **Boot-args temporarily omitted during isolation:** `cpufreq_gov=1`, `tmu=3`, and `max77705=1 max77705_chg=1` were dropped from `repack_system.py` while isolating `MPIDR 0x2` / `mali` aborts and have not yet been re-enabled alongside the `pll_mhz()` fix.
- **RAM:** only the 2 GiB high bank (`0x880000000-0x8ffffffff`) is given to XNU (`dreamlte-2g.adt`).

## 3. Repo State

- `HEAD` is `0b07a044` (`docs(dreamlte): add Galaxy S8 port overview and status to README`).
- **Uncommitted in main repo (`19` modified, `2` untracked):** `drivers/gpu/mali/hakios.mali.{c,cpp}`, `drivers/display/dpu/hakios.exynos_dpu.c`, `drivers/display/panel/hakios.s6e3ha8{,_gamma.h}`, `drivers/power/exynos/hakios.exynos_{cpufreq,poweroff,tmu}.{c,h}`, `drivers/power/max77705/hakios.max77705.c`, `drivers/soc/exynos/hakios.exynos_{acpm,hsi2c}.{c,h}`, `drivers/core/hakios.stubs.c`, `socs/exynos8895/include/hakios.exynos8895_soc.h`, `sysimage/unpack.sh`, `userland/build.sh`, `userland/var/mobile/Library/Preferences/com.apple.{migration,Accessibility}.plist`, `.gitignore`, `HANDOFF.md`, `README.md`.
- **Uncommitted in `xnu-src/xnu-8796.121.2`:** `20` modified files + `2` untracked headers (`iokit/Kernel/arm/hakios.sweetfb_{frameinfo,present}.h`).
- **Last flashed images:**
  - `SYSTEM` (`/dev/block/platform/11120000.ufs/by-name/SYSTEM`): `system.apfs` (`2648506368` bytes, iOS `20H392` with `GL=1 NO_AIR=1`, `libOSMesa.8.dylib` `14.8 MB` at `/usr/local/redwood/lib/libOSMesa.8.dylib`).
  - `BOOT` (`/dev/block/sda7`): `xnu-dreamlte-floppi.img` (`23992336` bytes, `mali=9 gpu=1 fb_flip=1 fb_rt=1 fb_filter=0 ca_vbl=1 fb_ca_hz=120 panel=1` + `pll_mhz()` fix, `-v` removed).
- **Tracker:** `boot`, `touch`, `keyboard` are `works`; `stability` is `in-progress`. Ask before uploading any media.

## 4. Next Steps

1. **Diagnose the `20H392` + `mali=9` post-Apple-logo stall/respring:**
   - Capture `last_kmsg` / pstore in TWRP and/or add `var_hfs` / USB log capture for `backboardd` and `SpringBoard` (`os_log` / crash logs).
   - Check `20H392` (`16.7.16`) compatibility vs `20F66` (`16.5`) in `userland/` hooks (`libhakios.sb.dylib`, `libhakios.gl.dylib`, `rc.jobs`, `com.apple.sleepd`) and test `20F66` with `mali=9 gpu=1` to separate `16.7.16` userland changes from `Mali` GPU issues.
2. **Re-enable and verify power/thermal drivers:** Add `cpufreq_gov=1 tmu=3 max77705=1 max77705_chg=1` back to `repack_system.py` now that the 8895 DT detection and `ACPM` `MIF`/`INT`/`G3D` fixes are in.
3. **Commit & push:** Clean up debug logging (e.g. `HakiosMali` first-32-requests `IOLog`), commit main repo and `xnu-src/xnu-8796.121.2` changes separately, and update the tracker (`gpu`, `display`, `stability`) with the commit/log links.
4. **Next hardware bring-up (from `scion-greatlte`):** `BCM4361` Wi-Fi/BT, `ABOX` + `MAX98506` + `CS47L93` audio, `MFC v11`, and `S2MPB02` torch.
