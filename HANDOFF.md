# S8-iOS (`dreamlte` / SM-G950F) Session Handoff

**Date:** 2026-12-06
**Device:** Samsung Galaxy S8 (`SM-G950F`, `dreamlte`, Exynos 8895, Mali-G71 MP20)
**Tracker:** https://hackios.appaiproxy.com/device/s8 (`WiktorWdowiak/s8-ios`, `main`)

---

## 1. What Works & Verified Milestones

1. **Boot Shim & XNU Entry (`hakios-kernel`, `xnu-8796.121.2`):**
   - `shim/dreamlte` zeroes the `0x880000000` (512 MiB) high RAM bank, unmasks DECON, wakes UFS, initializes S2MPS17 PMIC/RTC, and jumps into `hakios-kernel`.
   - MMU enabled and `sweetfb_native=1` (`1440x2960`) framebuffer active.
2. **8-Core SMP (`hw.ncpu 8, hw.activecpu 8`):**
   - Fixed secondary core bring-up with a `< 4 GB` (`0x81000000`) PSCI trampoline in `osfmk/arm64/psci_smp.c` (Exynos 8895 EL3 PSCI truncates entry addresses above 4 GB), `m3_diag=1`, and removing the `0xFDA10000` write in `osfmk/arm64/hakios_start_ids.h`.
   - `cpu_test` confirmed all 8 cores (4x Cortex-A53 + 4x Mongoose M2) running in parallel (`619 ms` single-thread vs `622 ms` for 8 threads).
3. **iOS Userland (`iOS 16.5` / `20F66`):**
   - `launchd`, `backboardd[16]`, `lsd[39]`, and `SpringBoard[156]` start.
   - `SpringBoard[156]` reaches `hakios: SpringBoard: home screen: insets now top 65.0 bottom 191.0` and `backboardd[16]` connects to `com.apple.springboard`.

---

## 2. Current Blocker

- **Lock/Home Screen not visibly displayed yet:**
  - Right after `backboardd[16]` connects to `com.apple.springboard`, `SpringBoard` transitions to `displayState: off` (`reason: SB + boot` -> `SB + backlight-off`).
  - `arm_init.c` re-enabled `early_fb_active = 1` after `arm_vm_init()`, so `fb_early_putc()` kept writing `/dev/console` logs (`wifid`, etc.) directly over the `0xCC000000` framebuffer even without `early_log=1` or `-v`.
  - **Fix built and flashed (testing):** cleared `early_fb_active = 0` in `osfmk/console/video_console.c` when `MiniIOMobileFramebuffer` calls `PE_initialize_console(NULL, kPEGraphicsMode)` on the first rendered frame.

---

## 3. Next Steps

1. Confirm Lock/Home Screen visibility without `fb_early_putc()` overwriting the framebuffer (and investigate keeping `displayState` awake past `SB + boot` if needed).
2. Enable and verify `S6SY761` touch + buttons, native UFS, and Mali-G71 (`CONFIG_HAKIOS_MALI` / Panfrost).
