/*
 * The Samsung Exynos 8895 (S5E8895): its blocks, each number with the source named in soc.conf. Compile-tested at most; never booted.
 * Only numbers the sources give; a driver whose numbers are not all here is not built for this SoC (tools/soc-check.py).
 *
 * L  linux@05441d697f7f arch/arm64/boot/dts/exynos/exynos8895.dtsi
 * B  acroreiser/android_kernel_samsung_universal8895@0288020e9751 arch/arm64/boot/dts/exynos/exynos8895.dtsi
 * D  same tree, drivers/video/fbdev/exynos/dpu/regs-decon.h
 */
#ifndef _SYS_HAKIOS_EXYNOS8895_SOC_H_
#define _SYS_HAKIOS_EXYNOS8895_SOC_H_

/* The SoC */
#define EXYNOS_SOC_BASE_PA                    0x10000000UL   /* L */
#define EXYNOS_CHIPID_PA                      0x10000000UL   /* L */
#define EXYNOS_PRODUCT_ID                     0xE8895000u    /* L: exynos-chipid.c */
#define EXYNOS_PMU_PA                         0x16480000UL   /* L */

/* Interrupts, timer, watchdog */
#define EXYNOS_GIC_DIST_PA                    0x10201000UL   /* L: GIC-400 */
#define EXYNOS_GIC_CPU_PA                     0x10202000UL   /* L */
#define EXYNOS_MCT_PA                         0x10040000UL   /* L */
#define EXYNOS_WDT_CL0_PA                     0x10060000UL   /* B */

/* Thermal */
#define EXYNOS_TMU_8895_PA                    0x10080000UL   /* B / Note8: 6-sensor TMU */

/* The power processor */
#define EXYNOS_APM_MBOX_PA                    0x16440000UL   /* B */
#define EXYNOS_APM_SRAM_PA                    0x16500000UL   /* B */
#define EXYNOS_ACPM_SRAM_SIZE                 0xB400         /* B */
#define EXYNOS_ACPM_SRAM_FIRST                0              /* guess: nothing known to fault */
#define EXYNOS_ACPM_INITDATA                  0x2850         /* B */
#define EXYNOS_ACPM_FVMAP_OFFSET              0              /* B: no fvmap_offset in DT */
#define EXYNOS_ACPM_NO_BUILD_INFO             1              /* B: no build_info at +0x6C in 8895 framework.h */
#define EXYNOS_DVFS_CPUCL0_IS_BIG             1              /* B: cpucl0=M2 (2), cpucl1=A53 (3) */

/* UFS */
#define EXYNOS_UFS_HCI_PA                     0x11120000UL   /* B */
#define EXYNOS_UFS_VS_PA                      0x11121100UL   /* B */
#define EXYNOS_UFS_UNIPRO_PA                  0x11110000UL   /* B */
#define EXYNOS_UFS_PMA_PA                     0x11124000UL   /* B */
#define EXYNOS_UFS_PMU_PHY_PA                 0x16480724UL   /* B */
#define EXYNOS_UFS_SYSREG_COH_PA              0x11020700UL   /* B */
#define EXYNOS_UFS_EXY_SYSREG_COH_BITS        0x300u         /* B */

/* USB */
#define EXYNOS_USB_DWC3_PA                    0x10C00000UL   /* B */

/* Display */
#define EXYNOS_DECON_PA                       0x12860000UL   /* B */
#define EXYNOS_DPP_PA                         0x128B0000UL   /* B */
#define EXYNOS_DPU_DMA_PA                     0x12850000UL   /* B */
#define EXYNOS_DSIM0_PA                       0x12870000UL   /* B */

/* GPU */
#define EXYNOS_MALI_PA                        0x13900000UL   /* B */
#define EXYNOS_CMU_G3D_PA                     0x14AA0000UL   /* Note8: CMU_G3D */
#define EXYNOS_MALI_DTZPC_G3D                 0u             /* Note8: no DTZPC SMC */
#define EXYNOS_PMU_G3D_CONF                   0x40E0         /* B / Note8: pd-g3d@164840e0 */
#define EXYNOS_PMU_G3D_STAT                   0x40E4         /* B / Note8: pd-g3d status */
#define EXYNOS_MALI_G71                       0x60A0u        /* Note8: Mali-G71 MP20 (0x60a00001) */

/* Video */
#define EXYNOS_MFC_PA                         0x13CE0000UL   /* B */

/* ALIVE GPIO (pinctrl_alive) and keys */
#define EXYNOS_GPIO_ALIVE_PA                  0x164B0000UL   /* B */
#define EXYNOS_KEYS_BANK_GPA0                 0x020          /* B */
#define EXYNOS_KEYS_BANK_GPA2                 0x060          /* B */

/* Touch: S6SY761 on hsi2c_23 (USI09, already ungated & muxed by shim/dreamlte) */
#define EXYNOS_TOUCH_HSI2C_PA                 0x108E0000UL   /* B */

#endif /* _SYS_HAKIOS_EXYNOS8895_SOC_H_ */
