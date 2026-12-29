/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * Force-included after include/linux/kconfig.h. Keep the
 * remaining E5BS stubs. The packed mem_buf_dev now supplies its real
 * dma-buf ownership and VM permissions APIs.
 */
#undef CONFIG_QCOM_LLCC
#undef CONFIG_QCOM_LLCC_MODULE
#undef CONFIG_MSM_PERFORMANCE
#undef CONFIG_MSM_PERFORMANCE_MODULE
#undef CONFIG_QCOM_DCVS
#undef CONFIG_QCOM_DCVS_MODULE
#undef CONFIG_QCOM_VA_MINIDUMP
#undef CONFIG_QCOM_VA_MINIDUMP_MODULE

/* 6.6 built-in provider configs (=y in 6.6/out/.config; MDT_LOADER guarded until enabled) */
#ifndef CONFIG_ARM_SMMU
#define CONFIG_ARM_SMMU 1
#endif
#ifndef CONFIG_QCOM_COMMAND_DB
#define CONFIG_QCOM_COMMAND_DB 1
#endif
#ifndef CONFIG_QCOM_SOCINFO
#define CONFIG_QCOM_SOCINFO 1
#endif
#ifndef CONFIG_QCOM_MDT_LOADER
#define CONFIG_QCOM_MDT_LOADER 1
#endif
#ifndef CONFIG_COMMON_CLK_QCOM
#define CONFIG_COMMON_CLK_QCOM 1
#endif

/* Out-of-tree / Stage-2 stubbed provider configs */
#ifndef CONFIG_QCOM_SECURE_BUFFER_MODULE
#define CONFIG_QCOM_SECURE_BUFFER_MODULE 1
#endif
#ifndef CONFIG_QCOM_MEM_BUF_MODULE
#define CONFIG_QCOM_MEM_BUF_MODULE 1
#endif
