// SPDX-License-Identifier: GPL-2.0-only
/*
 * Stage-2 bringup compatibility stubs/wrappers for msm_kgsl on Linux 6.6
 * (SM8250-AC / Adreno 650).
 *
 * Covers vendor symbols referenced by msm_kgsl that are NOT exported in
 * 6.6/out/vmlinux.symvers.
 *
 * Intentionally NOT defined here:
 *  - mem_buf_dma_buf_* : stubbed in spartan_mods/common/spartan_stage2_stubs.c
 *  - qcom_iommu_*      : require real arm-smmu-qcom hooks (do not blind-stub)
 *  - hyp_assign_table  : requires secure_buffer / qcom_scm_assign_mem glue
 *  - qcom_alloc/free_io_pgtable_ops : require qcom io-pgtable hooks
 *  - qcom_mdt_get_size / qcom_mdt_load : require CONFIG_QCOM_MDT_LOADER=y
 */

#include <linux/errno.h>
#include <linux/clk/qcom.h>
#include <linux/io-pgtable.h>
#include <linux/qcom-io-pgtable.h>
#include <linux/qcom_scm.h>
#include <linux/scatterlist.h>
#include <soc/qcom/socinfo.h>

/*
 * SM8250-AC / Adreno 650v2 defaults (core=6, major=5, minor=0, patch=1).
 * adreno.c checks devicetree properties first and only falls back here.
 */
#define SPARTAN_ADRENO650_CHIPID	0x06050001U

int socinfo_get_feature_code(void)
{
	return SOCINFO_FC_AC;
}

int socinfo_get_pcode(void)
{
	return SOCINFO_PCODE_UNKNOWN;
}

uint32_t socinfo_get_partinfo_chip_id(unsigned int part_id)
{
	return (part_id == SOCINFO_PART_GPU) ? SPARTAN_ADRENO650_CHIPID : 0;
}

char *socinfo_get_partinfo_part_name(unsigned int part_id)
{
	/* Let adreno_get_gpu_model() derive "Adreno650v<patch+1>" from live chipid. */
	return NULL;
}

uint32_t socinfo_get_partinfo_vulkan_id(unsigned int part_id)
{
	/*
	 * Returning 0 causes adreno_get_vk_device_id() to fall back to
	 * adreno_dev->chipid (from DT qcom,chipid or chip_id above).
	 */
	return 0;
}

/*
 * QCOM clock debug/flag helpers absent from 6.6 vmlinux.symvers.
 */
void qcom_clk_dump(struct clk *clk, struct regulator *regulator,
		   bool calltrace)
{
}

int qcom_clk_set_flags(struct clk *clk, unsigned long flags)
{
	return 0;
}

/*
 * TZ DCVS SCM helpers (governor_msm_adreno_tz.c).
 * Reporting core/ca unavailable keeps tz_init() on the safe failure path
 * without issuing unsupported SMC calls.
 */
bool qcom_scm_dcvs_core_available(void)
{
	return false;
}

bool qcom_scm_dcvs_ca_available(void)
{
	return false;
}

int qcom_scm_dcvs_reset(void)
{
	return -EOPNOTSUPP;
}

int qcom_scm_dcvs_init_v2(phys_addr_t addr, size_t size, int *version)
{
	return -EOPNOTSUPP;
}

int qcom_scm_dcvs_init_ca_v2(phys_addr_t addr, size_t size)
{
	return -EOPNOTSUPP;
}

int qcom_scm_dcvs_update(int level, s64 total_time, s64 busy_time)
{
	return -EOPNOTSUPP;
}

int qcom_scm_dcvs_update_v2(int level, s64 total_time, s64 busy_time)
{
	return -EOPNOTSUPP;
}

int qcom_scm_dcvs_update_ca_v2(int level, s64 total_time, s64 busy_time,
			       int context_count)
{
	return -EOPNOTSUPP;
}

int qcom_scm_io_reset(void)
{
	return -EOPNOTSUPP;
}

/*
 * KGSL SMMU aperture SCM calls (kgsl_iommu.c).
 * Callers in iommu_probe_user_context() ignore the return value; returning
 * -EOPNOTSUPP logs clearly without claiming TZ aperture setup succeeded.
 */
int qcom_scm_kgsl_set_smmu_aperture(unsigned int num_context_bank)
{
	return -EOPNOTSUPP;
}

int qcom_scm_kgsl_set_smmu_lpac_aperture(unsigned int num_context_bank)
{
	return -EOPNOTSUPP;
}

/*
 * PAS shutdown retry wrapper (kgsl_util.c).
 * Delegates to qcom_scm_pas_shutdown(), which IS exported in 6.6 vmlinux.
 */
int qcom_scm_pas_shutdown_retry(u32 peripheral)
{
	return qcom_scm_pas_shutdown(peripheral);
}

/*
 * Stage-2 io-pgtable wrappers delegating directly to Linux 6.6's built-in
 * ARM_64_LPAE_S1 io-pgtable implementation.
 */
struct io_pgtable_ops *qcom_alloc_io_pgtable_ops(enum io_pgtable_fmt fmt,
						 struct qcom_io_pgtable_info *pgtbl_info,
						 void *cookie)
{
	enum io_pgtable_fmt real_fmt = fmt;

	if (!pgtbl_info)
		return NULL;
	if ((unsigned int)fmt == QCOM_ARM_64_LPAE_S1)
		real_fmt = ARM_64_LPAE_S1;
	return alloc_io_pgtable_ops(real_fmt, &pgtbl_info->cfg, cookie);
}

void qcom_free_io_pgtable_ops(struct io_pgtable_ops *ops)
{
	if (ops)
		free_io_pgtable_ops(ops);
}

/*
 * Secure-buffer VM assignment is deferred during non-secure GPU bringup.
 */
int hyp_assign_table(struct sg_table *table,
		     u32 *source_vm_list, int source_nelems,
		     int *dest_vmids, int *dest_perms,
		     int dest_nelems)
{
	return -EOPNOTSUPP;
}
