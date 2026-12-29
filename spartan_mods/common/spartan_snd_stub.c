// SPDX-License-Identifier: GPL-2.0-only
/*
 * Temporary Stage-2 ALSA sound card stub for Realme GT Neo 3T (spartan, SM8250)
 * on Linux 6.6.
 *
 * On stock ColorOS 17 without techpack/audio yet, android.hardware.audio.service
 * fails audio_extn_utils_open_snd_mixer() and leaves soundtrigger@2.3 returning
 * -ENODEV (-19). SoundTriggerModule then spins forever on system_server's main
 * thread inside startOtherServices(), triggering Watchdog kills before
 * sys.boot_completed=1.
 *
 * Registering a minimal card named "kona-mtp-snd-card" lets mixer_open(0),
 * hw_info_init(), and platform_stdev_init() complete until real ADSP/audio
 * bring-up replaces this stub.
 */

#include <linux/fs.h>
#include <linux/miscdevice.h>
#include <linux/module.h>
#include <linux/platform_device.h>
#include <sound/control.h>
#include <sound/core.h>

static struct platform_device *stub_pdev;
static struct snd_card *stub_card;
static int stub_val;
static int instance_id_val;
static int gapless_val = 1;
static bool cal_registered;

static long spartan_cal_ioctl(struct file *file, unsigned int cmd,
			      unsigned long arg)
{
	return 0;
}

static ssize_t spartan_cal_read(struct file *file, char __user *buf,
				size_t count, loff_t *ppos)
{
	return 0;
}

static ssize_t spartan_cal_write(struct file *file, const char __user *buf,
				 size_t count, loff_t *ppos)
{
	return count;
}

static const struct file_operations spartan_cal_fops = {
	.owner = THIS_MODULE,
	.read = spartan_cal_read,
	.write = spartan_cal_write,
	.unlocked_ioctl = spartan_cal_ioctl,
	.compat_ioctl = spartan_cal_ioctl,
	.llseek = noop_llseek,
};

static struct miscdevice spartan_cal_misc = {
	.minor = MISC_DYNAMIC_MINOR,
	.name = "msm_audio_cal",
	.fops = &spartan_cal_fops,
	.mode = 0666,
};

static int spartan_stub_info(struct snd_kcontrol *kcontrol,
			     struct snd_ctl_elem_info *uinfo)
{
	uinfo->type = SNDRV_CTL_ELEM_TYPE_BOOLEAN;
	uinfo->count = 1;
	uinfo->value.integer.min = 0;
	uinfo->value.integer.max = 1;
	return 0;
}

static int spartan_stub_get(struct snd_kcontrol *kcontrol,
			    struct snd_ctl_elem_value *ucontrol)
{
	ucontrol->value.integer.value[0] = stub_val;
	return 0;
}

static int spartan_stub_put(struct snd_kcontrol *kcontrol,
			    struct snd_ctl_elem_value *ucontrol)
{
	int val = !!ucontrol->value.integer.value[0];

	if (val == stub_val)
		return 0;
	stub_val = val;
	return 1;
}

static const struct snd_kcontrol_new spartan_stub_ctl = {
	.iface = SNDRV_CTL_ELEM_IFACE_MIXER,
	.name = "Spartan Stub Switch",
	.info = spartan_stub_info,
	.get = spartan_stub_get,
	.put = spartan_stub_put,
};

static int spartan_cvd_info(struct snd_kcontrol *kcontrol,
			    struct snd_ctl_elem_info *uinfo)
{
	uinfo->type = SNDRV_CTL_ELEM_TYPE_BYTES;
	uinfo->count = 31;
	return 0;
}

static int spartan_cvd_get(struct snd_kcontrol *kcontrol,
			   struct snd_ctl_elem_value *ucontrol)
{
	/* Match stock 4.19 tinymix: "2.4\0..." (32 2e 34 00 ...) */
	memset(ucontrol->value.bytes.data, 0, 31);
	ucontrol->value.bytes.data[0] = '2';
	ucontrol->value.bytes.data[1] = '.';
	ucontrol->value.bytes.data[2] = '4';
	return 0;
}

static int spartan_bool_get(struct snd_kcontrol *kcontrol,
			    struct snd_ctl_elem_value *ucontrol)
{
	int *val = (int *)kcontrol->private_value;

	ucontrol->value.integer.value[0] = *val;
	return 0;
}

static int spartan_bool_put(struct snd_kcontrol *kcontrol,
			    struct snd_ctl_elem_value *ucontrol)
{
	int *val = (int *)kcontrol->private_value;
	int n = !!ucontrol->value.integer.value[0];

	if (n == *val)
		return 0;
	*val = n;
	return 1;
}

static const struct snd_kcontrol_new spartan_inst_id_ctl = {
	.iface = SNDRV_CTL_ELEM_IFACE_MIXER,
	.name = "Instance ID Support",
	.info = spartan_stub_info,
	.get = spartan_bool_get,
	.put = spartan_bool_put,
	.private_value = (unsigned long)&instance_id_val,
};

static const struct snd_kcontrol_new spartan_gapless_ctl = {
	.iface = SNDRV_CTL_ELEM_IFACE_MIXER,
	.name = "Compress Gapless Playback",
	.info = spartan_stub_info,
	.get = spartan_bool_get,
	.put = spartan_bool_put,
	.private_value = (unsigned long)&gapless_val,
};

static const struct snd_kcontrol_new spartan_cvd_ctl = {
	.iface = SNDRV_CTL_ELEM_IFACE_MIXER,
	.name = "CVD Version",
	.access = SNDRV_CTL_ELEM_ACCESS_READ,
	.info = spartan_cvd_info,
	.get = spartan_cvd_get,
};

static int __init spartan_snd_stub_init(void)
{
	struct snd_card *card;
	int ret;

	ret = misc_register(&spartan_cal_misc);
	if (ret)
		pr_warn("spartan_snd_stub: misc_register msm_audio_cal failed: %d\n",
			ret);
	else
		cal_registered = true;

	stub_pdev = platform_device_register_simple("spartan-snd-stub", -1,
						    NULL, 0);
	if (IS_ERR(stub_pdev)) {
		ret = PTR_ERR(stub_pdev);
		goto err_cal;
	}

	ret = snd_card_new(&stub_pdev->dev, 0, "konamtpsndcard",
			   THIS_MODULE, 0, &card);
	if (ret) {
		pr_err("spartan_snd_stub: snd_card_new failed: %d\n", ret);
		goto err_pdev;
	}

	strscpy(card->driver, "kona-mtp-snd-ca", sizeof(card->driver));
	strscpy(card->shortname, "kona-mtp-snd-card", sizeof(card->shortname));
	strscpy(card->longname, "kona-mtp-snd-card", sizeof(card->longname));
	strscpy(card->mixername, "kona-mtp-snd-card", sizeof(card->mixername));

	ret = snd_ctl_add(card, snd_ctl_new1(&spartan_stub_ctl, NULL));
	if (ret) {
		pr_err("spartan_snd_stub: snd_ctl_add failed: %d\n", ret);
		goto err_card;
	}

	ret = snd_ctl_add(card, snd_ctl_new1(&spartan_cvd_ctl, NULL));
	if (ret) {
		pr_err("spartan_snd_stub: snd_ctl_add CVD Version failed: %d\n",
		       ret);
		goto err_card;
	}

	ret = snd_ctl_add(card, snd_ctl_new1(&spartan_inst_id_ctl, NULL));
	if (ret) {
		pr_err("spartan_snd_stub: snd_ctl_add Instance ID failed: %d\n",
		       ret);
		goto err_card;
	}

	ret = snd_ctl_add(card, snd_ctl_new1(&spartan_gapless_ctl, NULL));
	if (ret) {
		pr_err("spartan_snd_stub: snd_ctl_add Gapless failed: %d\n",
		       ret);
		goto err_card;
	}

	ret = snd_card_register(card);
	if (ret) {
		pr_err("spartan_snd_stub: snd_card_register failed: %d\n", ret);
		goto err_card;
	}

	stub_card = card;
	pr_info("spartan_snd_stub: registered %s (%s) + /dev/msm_audio_cal\n",
		card->shortname, card->id);
	return 0;

err_card:
	snd_card_free(card);
err_pdev:
	platform_device_unregister(stub_pdev);
	stub_pdev = NULL;
err_cal:
	if (cal_registered) {
		misc_deregister(&spartan_cal_misc);
		cal_registered = false;
	}
	return ret;
}

static void __exit spartan_snd_stub_exit(void)
{
	if (stub_card)
		snd_card_free(stub_card);
	if (stub_pdev)
		platform_device_unregister(stub_pdev);
	if (cal_registered)
		misc_deregister(&spartan_cal_misc);
}

module_init(spartan_snd_stub_init);
module_exit(spartan_snd_stub_exit);

MODULE_DESCRIPTION("SM8250 spartan Stage-2 kona-mtp-snd-card ALSA stub");
MODULE_LICENSE("GPL v2");
