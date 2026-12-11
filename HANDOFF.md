# S8-iOS (`dreamlte` / SM-G950F) Session Handoff

**Date:** 2026-12-08
**Device:** Samsung Galaxy S8 (`SM-G950F`, `dreamlte`, Exynos 8895, Mali-G71 MP20)
**Tracker:** https://hackios.appaiproxy.com/device/s8 (`WiktorWdowiak/s8-ios`, `main`)

---

## 1. What Works (proven by photos/logs)

1. **Boot shim & XNU entry (`hakios-kernel`, `xnu-8796.121.2`):** `shim/dreamlte` brings up DECON, UFS, S2MPS17 PMIC/RTC and jumps into XNU; `1440x2960` framebuffer active.
2. **8-core SMP:** `< 4 GB` PSCI trampoline (`0x81000000`, `osfmk/arm64/psci_smp.c`). `hw.ncpu 8, hw.activecpu 8`.
3. **Boots to SpringBoard Home Screen with GPU & Persistent `/private/var`:**
   - Reaches Lock/Home Screen with `mali=9 gpu=1`, passcode support, and persistent HFS+ `/private/var` (`var_hfs=ufs_USERDATA_data`, `system_apfs=ufs_SYSTEM`).
   - `dreamlte-2g.adt` uses `0x80000000` (2 GiB, high bank `0x880000000`) and now includes all 63 `D22AP` `/product` properties plus `/product/audio` and `/product/haptics` (merged from `DeviceTree.d22ap.im4p`).
4. **Display (`exynos_dpu` + `s6e3ha8`) & `fb_flip=1`:** `MiniIOMobileFramebuffer` 3-buffer page flip (`fb_flip=1 fb_rt=1 fb_filter=0 ca_vbl=1 fb_ca_hz=120 panel=1`).
5. **GPU (`Mali-G71 MP20` + Mesa `25.0.7` Panfrost):**
   - `mali=9` powers all 20 shader cores (`0x17771777`), `pll_mhz()` returns `546` when `cmu_g3d == 0`, and `userland/src/eagl.c` + Mesa `panfrost-constbuf-clamp.patch` handle Panfrost surface packing, formats, constbuf clamping, and shader extensions.
6. **Input:** `s6sy761` touch (`hsi2c_23` / `USI09`) and `exynos_keys` (power, volume up/down, Bixby).
7. **Power / Battery / Thermal:** `max77705` fuel gauge & charger (`max77705=1`), `exynos_acpm`, `exynos_cpufreq`, `exynos_tmu`, and `exynos_poweroff` adapted for Exynos 8895 DT detection.
8. **Speaker & 3.5mm Headphone Playback (`ABOX` + `MAX98506` + `CS47L93`):**
   - Speaker audio (`ABOX` + `MAX98506`, `abox=8 max98506=3`) works.
   - `CS47L93` (`cs47l93=6 cs47l93_hp=1 cs47l93_hp_vol=0x80`) boots cleanly after fixing `hakios.exynos_spi.c` to select 26 MHz OSCCLK (`mux &= ~(1 << 4)`) and adding a `SOFTWARE_RESET` (`0x0000`) fallback in `hakios.cs47l93.c`.
   - 3.5mm jack detection (`IRQ1_RAW_STATUS_7`) mutes speakers and routes `UAIF0` after fixing the 5-bit `DIV_CLK_ABOX_UAIF0` (`0x1f` / `31`), `route_uaif_shift` (`16`), `UAIF4` `SPK_ENABLE` mute, and `UAIF_BCLK_POLARITY` in `hakios.exynos_abox.c`; media playback is loud and clear.

## 2. Partially Working / Open Issues

- **3.5mm Headphone UI/Transition Crackling:**
  - Media playback is clear, but UI key presses (keyboard/passcode), end-of-playback, and simultaneous recording produce crackling/"farting" on headphones (even after guarding `uaif0_prepare()` and fixing `was_ring_quiet` in `hakios.exynos_abox.c`).
- **Microphone (`ABOX` `WDMA1` / `CS47L93`):**
  - Merging `D22AP` `/product` (`builtin-mics = 4`) made Voice Memos open `/dev/hakios-mic` (`abox: mic: iOS listens`), and `WDMA1` `RDMA_STATUS` offset was fixed to `rdma_status_off` (`0x20` on 8895), but both internal and headset mics currently record static only.
- **Haptics (`MAX77865` + `PWM1`):**
  - Hardware works physically (a temporary 250 ms boot pulse in `hakios.max77705.c` vibrated), `/dev/hakios-haptic` is created, `userland/src/init.c` clears `MobileGestalt` cache when `max77705_haptic=1`, and `backboardd` logs `ButtonHaptics ready`, yet `Actuator` never receives `WriteMix` calls from iOS.
- **Wi-Fi & Bluetooth (`BCM4361` — ported, awaiting on-device test):**
  - Ported Exynos 8895 support into `drivers/wifi/brcmfmac/hakios.exynos_pcie.c`, `drivers/wifi/brcmfmac/hakios.brcmfmac.c` (`intx_spi = 345`), and `drivers/bluetooth/bcm4361/hakios.bcm4361_bt.c` (`bcm4361B0` patch lookup), and enabled `CONFIG_HAKIOS_EXYNOS_PCIE=y`, `CONFIG_HAKIOS_BRCMFMAC=y`, `CONFIG_HAKIOS_BCM4361_BT=y` in `.config`.
  - Extracted S8 firmware from `F:/S8/LineageOS 17.1` into `/home/wiktorw/s8-ext4/fw-wifi` (`brcmfmac4361b0/b2-pcie.bin`, `.clm_blob`, `.txt`, `nvram.txt*`) and `/home/wiktorw/s8-ext4/fw-bt` (`bcm4361B0_murata.hcd`, `bcm4361B0_semco.hcd`) and packed them into `root.apfs`.
  - Rebuilt `root.apfs` with `ALONE=1 RC=rc.launchd REST=1` (resolving an earlier `/sbin/launchd` `errno 5` boot hang caused by `FLASHBOOT=1`) and flashed `xnu-dreamlte-floppi.img` with `wifi=1 wifi_pcie=1 bt=7` to `BOOT`. Not yet tested in iOS.
- **Note:** `watch-companion = 1` from `D22AP` `/product` caused the Watch app to appear on the Home Screen.

## 3. Repo State

- `HEAD` is `a39a4da2` (`feat(dreamlte): port Exynos 8895 audio (ABOX/MAX98506/CS47L93) and fix max77705 DT match`).
- `xnu-src/xnu-8796.121.2` is clean.
- **Uncommitted in main repo (`7` modified source files + docs):**
  - `drivers/audio/abox/hakios.exynos_abox.c` (5-bit `UAIF0` divider, `route_uaif_shift`, `rdma_status_off`, `UAIF4` mute on headphones, `UAIF_BCLK_POLARITY`, `uaif0_prepare()` guard, `was_ring_quiet` fix)
  - `drivers/audio/codec/hakios.cs47l93.c` (`SOFTWARE_RESET` fallback, `IRQ1_RAW_STATUS_7` change log)
  - `drivers/soc/exynos/hakios.exynos_spi.c` (26 MHz OSCCLK mux bit 4 clear)
  - `userland/src/init.c` (`max77705_haptic=1` `MobileGestalt` cache invalidation `.hakios-d22-mg`)
  - `drivers/wifi/brcmfmac/hakios.exynos_pcie.c`, `drivers/wifi/brcmfmac/hakios.brcmfmac.c`, `drivers/bluetooth/bcm4361/hakios.bcm4361_bt.c` (Exynos 8895 PCIe, `intx_spi = 345`, `bcm4361B0` BT patch lookup)
- **Last flashed `BOOT` (`/dev/block/platform/11120000.ufs/by-name/BOOT`):**
  - `xnu-dreamlte-floppi.img` (`21262352` bytes) with `wifi=1 wifi_pcie=1 bt=7` and `root.apfs` (`ALONE=1 RC=rc.launchd REST=1`, containing `fw-wifi/` and `fw-bt/`).
- **Tracker (`s8`):** `boot`, `touch`, `keyboard`, `gpu`, `gles`, `audio`, `battery`, `passcode` updated; `haptics` / `wifi` / `bluetooth` pending. Ask before uploading any media.

## 4. Next Steps

1. **Verify Bluetooth & PCIe (`wifi_pcie=1 bt=7`):**
   - Test **Settings -> Bluetooth** on the just-flashed image, then quick-reset to TWRP (release **Vol Down + Power** as soon as the screen goes black, then hold **Vol Up + Bixby + Power**) and pull `/proc/last_kmsg` for `exynos_pcie: 1:` and `bt:` logs.
2. **Bring up full Wi-Fi (`wifi_pcie=6 brcmfmac=8`):**
   - Update `CMDLINE` in `pack_boot.sh` to `wifi=1 wifi_pcie=6 brcmfmac=8 bt=7`, repack/flash `BOOT`, and verify `BCM4361` firmware load, `en0` bring-up, and Wi-Fi scanning/joining.
3. **Revisit Audio/Mic/Haptics (after Wi-Fi/BT):**
   - Debug why `WDMA1` captures static (check `CS47L93` `IN3L`/`AIF1TX` routing & `WDMA1` format), eliminate `UAIF0` UI-sound crackling, and trace why `Actuator` receives no `WriteMix` calls despite `ButtonHaptics ready`.
4. **Clean up & commit:**
   - Remove temporary debug logs (`IRQ1_RAW_STATUS_7` log in `hakios.cs47l93.c`, `kept_brcm` in `hakios.brcmfmac.c`) and commit the driver/userland changes cleanly.
