// SPDX-License-Identifier: GPL-2.0-only
/*
 * Minimal non-secure bring-up stubs for Stage-2 Display + Wave-1 modules
 * on Realme GT Neo 3T (spartan, SM8250) Linux 6.6.
 */

#include <linux/device.h>
#include <linux/dma-buf.h>
#include <linux/firmware.h>
#include <linux/iommu.h>
#include <linux/ioport.h>
#include <linux/module.h>
#include <linux/types.h>

struct manufacture_info;
struct fp_underscreen_info;

/* Match enum sid_switch_direction in include_qcom/linux/qcom-iommu-util.h */
enum sid_switch_direction {
	SID_ACQUIRE,
	SID_RELEASE,
};

int register_device_proc(char *name, char *version, char *vendor)
{
	return 0;
}
EXPORT_SYMBOL(register_device_proc);

int register_devinfo(char *name, struct manufacture_info *info)
{
	return 0;
}
EXPORT_SYMBOL(register_devinfo);

/* Matches bool msm_gpio_get_pin_address(unsigned int gpio, struct resource *res) */
bool msm_gpio_get_pin_address(unsigned int gpio, struct resource *res)
{
	return false;
}
EXPORT_SYMBOL(msm_gpio_get_pin_address);

int qcom_scm_mem_protect_sd_ctrl(u32 devid, phys_addr_t mem_addr,
				 u64 mem_size, u32 vmid)
{
	return 0;
}
EXPORT_SYMBOL(qcom_scm_mem_protect_sd_ctrl);

int qcom_iommu_sid_switch(struct device *dev, enum sid_switch_direction dir)
{
	return 0;
}
EXPORT_SYMBOL(qcom_iommu_sid_switch);

int qcom_iommu_enable_s1_translation(struct iommu_domain *domain)
{
	return 0;
}
EXPORT_SYMBOL(qcom_iommu_enable_s1_translation);

int mem_buf_dma_buf_copy_vmperm(struct dma_buf *dmabuf, int **vmids,
				int **perms, int *nelems)
{
	if (nelems)
		*nelems = 0;
	return 0;
}
EXPORT_SYMBOL(mem_buf_dma_buf_copy_vmperm);

bool mem_buf_dma_buf_exclusive_owner(struct dma_buf *dmabuf)
{
	return true;
}
EXPORT_SYMBOL(mem_buf_dma_buf_exclusive_owner);

unsigned int get_project(void)
{
	return 21732;
}
EXPORT_SYMBOL(get_project);

char verified_bootstate[32] = "orange";
EXPORT_SYMBOL(verified_bootstate);

int opticalfp_irq_handler(struct fp_underscreen_info *tp_info)
{
	return 0;
}
EXPORT_SYMBOL(opticalfp_irq_handler);

int request_firmware_select(const struct firmware **fw, const char *name,
			    struct device *dev)
{
	return request_firmware(fw, name, dev);
}
EXPORT_SYMBOL(request_firmware_select);

int rpmh_mode_solver_set(const struct device *dev, bool enable)
{
	return 0;
}
EXPORT_SYMBOL(rpmh_mode_solver_set);

int rpmh_write_sleep_and_wake(const struct device *dev)
{
	return 0;
}
EXPORT_SYMBOL(rpmh_write_sleep_and_wake);

int spmi_pmic_arb_map_address(const struct device *dev, u32 spmi_address,
			      struct resource *res)
{
	return -ENODEV;
}
EXPORT_SYMBOL(spmi_pmic_arb_map_address);

MODULE_DESCRIPTION("SM8250 spartan Stage-2 non-secure bring-up stubs");
MODULE_LICENSE("GPL v2");
