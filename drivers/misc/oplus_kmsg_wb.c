// SPDX-License-Identifier: GPL-2.0-only
/*
 * Minimal Linux 6.6 early framebuffer console (cont_splash_region @ 0x9c000000)
 * + continuous kmsg writeback to oplusreserve5 (PHOENIX2.0 ring buffer).
 */

#include <linux/blkdev.h>
#include <linux/console.h>
#include <linux/delay.h>
#include <linux/device.h>
#include <linux/device/class.h>
#include <linux/fs.h>
#include <linux/init.h>
#include <linux/io.h>
#include <linux/kernel.h>
#include <linux/kmsg_dump.h>
#include <linux/kthread.h>
#include <linux/panic_notifier.h>
#include <linux/proc_fs.h>
#include <linux/reboot.h>
#include <linux/slab.h>
#include <linux/spinlock.h>
#include <linux/string.h>
#include <linux/uio.h>

#define RAMOOPS_PHYS		0xb0000000ULL
#define RAMOOPS_ZONE_SZ		0x40000U
#define RAMOOPS_DATA_CAP	(RAMOOPS_ZONE_SZ - 12U)
#define RAMOOPS_SIG_DBGC	0x43474244U
#define RAMOOPS_OFF_DMESG0	0x000000ULL
#define RAMOOPS_OFF_CONS_ALT	0x140000ULL
#define RAMOOPS_OFF_CONS_STD	0x180000ULL

struct spartan_prz_hdr {
	u32 sig;
	u32 start;
	u32 size;
	u8 data[];
};

#define FB_PHYS			0x9c000000ULL
#define FB_W			1080
#define FB_H			2400
#define FB_SIZE			(FB_W * FB_H * 4)
#define FONT_W			6
#define FONT_H			8
#define SCALE			2
#define CHAR_W			(FONT_W * SCALE)
#define CHAR_H			(FONT_H * SCALE)
#define MAX_COLS		(FB_W / CHAR_W)
#define MAX_ROWS		(FB_H / CHAR_H)

/* Minimal 5x7 uppercase/lowercase-folded font packed 5 bytes per char (32..95). */
static const u8 font5x7[64][5] = {
	{0x00,0x00,0x00,0x00,0x00}, /*   */
	{0x00,0x00,0x5f,0x00,0x00}, /* ! */
	{0x00,0x07,0x00,0x07,0x00}, /* " */
	{0x14,0x7f,0x14,0x7f,0x14}, /* # */
	{0x24,0x2a,0x7f,0x2a,0x12}, /* $ */
	{0x23,0x13,0x08,0x64,0x62}, /* % */
	{0x36,0x49,0x55,0x22,0x50}, /* & */
	{0x00,0x05,0x03,0x00,0x00}, /* ' */
	{0x00,0x1c,0x22,0x41,0x00}, /* ( */
	{0x00,0x41,0x22,0x1c,0x00}, /* ) */
	{0x14,0x08,0x3e,0x08,0x14}, /* * */
	{0x08,0x08,0x3e,0x08,0x08}, /* + */
	{0x00,0x50,0x30,0x00,0x00}, /* , */
	{0x08,0x08,0x08,0x08,0x08}, /* - */
	{0x00,0x60,0x60,0x00,0x00}, /* . */
	{0x20,0x10,0x08,0x04,0x02}, /* / */
	{0x3e,0x51,0x49,0x45,0x3e}, /* 0 */
	{0x00,0x42,0x7f,0x40,0x00}, /* 1 */
	{0x42,0x61,0x51,0x49,0x46}, /* 2 */
	{0x21,0x41,0x45,0x4b,0x31}, /* 3 */
	{0x18,0x14,0x12,0x7f,0x10}, /* 4 */
	{0x27,0x45,0x45,0x45,0x39}, /* 5 */
	{0x3c,0x4a,0x49,0x49,0x30}, /* 6 */
	{0x01,0x71,0x09,0x05,0x03}, /* 7 */
	{0x36,0x49,0x49,0x49,0x36}, /* 8 */
	{0x06,0x49,0x49,0x29,0x1e}, /* 9 */
	{0x00,0x36,0x36,0x00,0x00}, /* : */
	{0x00,0x56,0x36,0x00,0x00}, /* ; */
	{0x08,0x14,0x22,0x41,0x00}, /* < */
	{0x14,0x14,0x14,0x14,0x14}, /* = */
	{0x00,0x41,0x22,0x14,0x08}, /* > */
	{0x02,0x01,0x51,0x09,0x06}, /* ? */
	{0x32,0x49,0x79,0x41,0x3e}, /* @ */
	{0x7e,0x11,0x11,0x11,0x7e}, /* A */
	{0x7f,0x49,0x49,0x49,0x36}, /* B */
	{0x3e,0x41,0x41,0x41,0x22}, /* C */
	{0x7f,0x41,0x41,0x22,0x1c}, /* D */
	{0x7f,0x49,0x49,0x49,0x41}, /* E */
	{0x7f,0x09,0x09,0x09,0x01}, /* F */
	{0x3e,0x41,0x49,0x49,0x7a}, /* G */
	{0x7f,0x08,0x08,0x08,0x7f}, /* H */
	{0x00,0x41,0x7f,0x41,0x00}, /* I */
	{0x20,0x40,0x41,0x3f,0x01}, /* J */
	{0x7f,0x08,0x14,0x22,0x41}, /* K */
	{0x7f,0x40,0x40,0x40,0x40}, /* L */
	{0x7f,0x02,0x0c,0x02,0x7f}, /* M */
	{0x7f,0x04,0x08,0x10,0x7f}, /* N */
	{0x3e,0x41,0x41,0x41,0x3e}, /* O */
	{0x7f,0x09,0x09,0x09,0x06}, /* P */
	{0x3e,0x41,0x51,0x21,0x5e}, /* Q */
	{0x7f,0x09,0x19,0x29,0x46}, /* R */
	{0x46,0x49,0x49,0x49,0x31}, /* S */
	{0x01,0x01,0x7f,0x01,0x01}, /* T */
	{0x3f,0x40,0x40,0x40,0x3f}, /* U */
	{0x1f,0x20,0x40,0x20,0x1f}, /* V */
	{0x3f,0x40,0x38,0x40,0x3f}, /* W */
	{0x63,0x14,0x08,0x14,0x63}, /* X */
	{0x07,0x08,0x70,0x08,0x07}, /* Y */
	{0x61,0x51,0x49,0x45,0x43}, /* Z */
	{0x00,0x7f,0x41,0x41,0x00}, /* [ */
	{0x02,0x04,0x08,0x10,0x20}, /* \ */
	{0x00,0x41,0x41,0x7f,0x00}, /* ] */
	{0x04,0x02,0x01,0x02,0x04}, /* ^ */
	{0x40,0x40,0x40,0x40,0x40}, /* _ */
};

static u32 *fb_base;
static int fb_col, fb_row;
static bool fb_frozen;
static DEFINE_RAW_SPINLOCK(fb_lock);
static struct spartan_prz_hdr *rm_dmesg0, *rm_cons_alt, *rm_cons_std;
static u32 rm_pos;
static bool rm_wrapped;

static inline void fb_flush_range(const void *addr, size_t len)
{
	unsigned long p = (unsigned long)addr & ~63UL;
	unsigned long end = (unsigned long)addr + len;

	while (p < end) {
		asm volatile("dc civac, %0" :: "r"(p) : "memory");
		p += 64;
	}
	asm volatile("dsb sy" ::: "memory");
}

static void fb_putc_raw(char c, u32 fg, u32 bg)
{
	const u8 *glyph;
	int col, row, sx, sy;
	u8 uc = (u8)c;

	if (!fb_base)
		return;
	if (c == '\r') {
		fb_col = 0;
		return;
	}
	if (c == '\n') {
		fb_col = 0;
		fb_row++;
		if (fb_row >= 110)
			fb_row = 0;
		return;
	}
	if (uc >= 'a' && uc <= 'z')
		uc -= 32;
	if (uc < 32 || uc > 95)
		uc = '?';
	glyph = font5x7[uc - 32];

	for (row = 0; row < 7; row++) {
		int py = fb_row * CHAR_H + row * SCALE;
		for (col = 0; col < 5; col++) {
			u32 px = (glyph[col] & (1 << row)) ? fg : bg;
			int px0 = fb_col * CHAR_W + col * SCALE;
			for (sy = 0; sy < SCALE; sy++)
				for (sx = 0; sx < SCALE; sx++)
					fb_base[(py + sy) * FB_W + (px0 + sx)] = px;
		}
	}
	for (sy = 0; sy < 7 * SCALE; sy++)
		fb_flush_range(&fb_base[(fb_row * CHAR_H + sy) * FB_W + fb_col * CHAR_W],
			       5 * SCALE * 4);
	fb_col++;
	if (fb_col >= MAX_COLS)
		fb_putc_raw('\n', fg, bg);
}

static inline void rm_write_byte_zone(struct spartan_prz_hdr *z, u32 pos, u8 b)
{
	z->data[pos] = b;
}

static void rm_append(const char *s, unsigned int n)
{
	unsigned int i;
	u32 start_pos, new_size;

	if (!rm_cons_std)
		return;
	start_pos = rm_pos;
	for (i = 0; i < n; i++) {
		rm_write_byte_zone(rm_cons_std, rm_pos, (u8)s[i]);
		rm_write_byte_zone(rm_cons_alt, rm_pos, (u8)s[i]);
		rm_write_byte_zone(rm_dmesg0, rm_pos, (u8)s[i]);
		rm_pos++;
		if (rm_pos >= RAMOOPS_DATA_CAP) {
			rm_pos = 0;
			rm_wrapped = true;
		}
	}
	new_size = rm_wrapped ? RAMOOPS_DATA_CAP : rm_pos;
	rm_cons_std->sig = RAMOOPS_SIG_DBGC;
	rm_cons_std->start = rm_wrapped ? rm_pos : 0;
	rm_cons_std->size = new_size;
	rm_cons_alt->sig = RAMOOPS_SIG_DBGC;
	rm_cons_alt->start = rm_wrapped ? rm_pos : 0;
	rm_cons_alt->size = new_size;
	rm_dmesg0->sig = RAMOOPS_SIG_DBGC;
	rm_dmesg0->start = rm_wrapped ? rm_pos : 0;
	rm_dmesg0->size = new_size;

	/* Flush headers + written slice to DRAM so warm reboot preserves them. */
	fb_flush_range(rm_cons_std, 64);
	fb_flush_range(rm_cons_alt, 64);
	fb_flush_range(rm_dmesg0, 64);
	if (start_pos + n <= RAMOOPS_DATA_CAP) {
		fb_flush_range(&rm_cons_std->data[start_pos], n);
		fb_flush_range(&rm_cons_alt->data[start_pos], n);
		fb_flush_range(&rm_dmesg0->data[start_pos], n);
	} else {
		fb_flush_range(rm_cons_std->data, RAMOOPS_DATA_CAP);
		fb_flush_range(rm_cons_alt->data, RAMOOPS_DATA_CAP);
		fb_flush_range(rm_dmesg0->data, RAMOOPS_DATA_CAP);
	}
}

static void rm_init(void)
{
	const char hdr[] = "====6.6.165-spartan-gki\n";

	if (rm_cons_std)
		return;
	if (!pfn_valid(__phys_to_pfn(RAMOOPS_PHYS)))
		return;
	rm_dmesg0 = phys_to_virt(RAMOOPS_PHYS + RAMOOPS_OFF_DMESG0);
	rm_cons_alt = phys_to_virt(RAMOOPS_PHYS + RAMOOPS_OFF_CONS_ALT);
	rm_cons_std = phys_to_virt(RAMOOPS_PHYS + RAMOOPS_OFF_CONS_STD);
	memset(rm_dmesg0, 0, RAMOOPS_ZONE_SZ);
	memset(rm_cons_alt, 0, RAMOOPS_ZONE_SZ);
	memset(rm_cons_std, 0, RAMOOPS_ZONE_SZ);
	rm_pos = 0;
	rm_wrapped = false;
	rm_append(hdr, sizeof(hdr) - 1);
}

static void spartan_fbcon_write(struct console *con, const char *s, unsigned int n)
{
	unsigned long flags;
	unsigned int i;

	if (!fb_base || fb_frozen)
		return;
	if (!raw_spin_trylock_irqsave(&fb_lock, flags))
		return;
	rm_append(s, n);
	for (i = 0; i < n; i++)
		fb_putc_raw(s[i], 0xffd0ffd0, 0xff000000);
	raw_spin_unlock_irqrestore(&fb_lock, flags);
}

static struct console spartan_fbcon = {
	.name = "spfb",
	.write = spartan_fbcon_write,
	.flags = CON_PRINTBUFFER | CON_ENABLED | CON_ANYTIME,
	.index = -1,
};

static void fb_dump_last_kmsg(const char *hdr, u32 fg)
{
	struct kmsg_dump_iter iter;
	static char line[256];
	static char tail[75][120];
	size_t len = 0;
	int i, head = 0, total = 0, n, start;

	if (!fb_base)
		return;
	fb_frozen = true;
	memset(fb_base, 0, FB_SIZE);
	fb_flush_range(fb_base, FB_SIZE);
	fb_col = 0;
	fb_row = 2;

	for (i = 0; hdr[i]; i++)
		fb_putc_raw(hdr[i], 0xffffff00, 0xffaa0000);
	fb_putc_raw('\n', 0xffffff00, 0xffaa0000);
	fb_putc_raw('\n', 0xffffff00, 0xff000000);

	memset(&iter, 0, sizeof(iter));
	kmsg_dump_rewind(&iter);
	while (kmsg_dump_get_line(&iter, true, line, sizeof(line) - 1, &len)) {
		if (!len)
			continue;
		line[min_t(size_t, len, 119)] = '\0';
		strscpy(tail[head], line, 120);
		head = (head + 1) % 75;
		total++;
	}
	n = min(total, 75);
	start = (total >= 75) ? head : 0;
	for (i = 0; i < n; i++) {
		const char *s = tail[(start + i) % 75];
		while (*s)
			fb_putc_raw(*s++, fg, 0xff000000);
		if (s > tail[(start + i) % 75] && s[-1] != '\n')
			fb_putc_raw('\n', fg, 0xff000000);
	}
}

static int spartan_panic_hold(struct notifier_block *nb, unsigned long act, void *data)
{
	const char tag[] = "\n*** SPARTAN 6.6 PANIC ***\n";

	rm_append(tag, sizeof(tag) - 1);
	fb_dump_last_kmsg("=== 6.6.165 PANIC TAIL (HOLD 25S) ===", 0xff00ff00);
	mdelay(25000);
	return NOTIFY_DONE;
}

static int spartan_reboot_hold(struct notifier_block *nb, unsigned long act, void *data)
{
	const char tag[] = "\n*** SPARTAN 6.6 REBOOT ***\n";

	rm_append(tag, sizeof(tag) - 1);
	fb_dump_last_kmsg("=== 6.6.165 REBOOT TAIL (HOLD 20S) ===", 0xff00ffff);
	mdelay(20000);
	return NOTIFY_DONE;
}

static struct notifier_block spartan_panic_nb = {
	.notifier_call = spartan_panic_hold,
	.priority = INT_MIN,
};

static struct notifier_block spartan_reboot_nb = {
	.notifier_call = spartan_reboot_hold,
	.priority = INT_MIN,
};

static void spartan_fbcon_setup(void)
{
	if (fb_base)
		return;
	/* Map cont_splash_region as normal cached RAM + explicit dc civac flush. */
	fb_base = phys_to_virt(FB_PHYS);
	memset(fb_base, 0, FB_SIZE);
	fb_flush_range(fb_base, FB_SIZE);
	fb_col = 0;
	fb_row = 0;
	rm_init();
	register_console(&spartan_fbcon);
	atomic_notifier_chain_register(&panic_notifier_list, &spartan_panic_nb);
	register_reboot_notifier(&spartan_reboot_nb);
	pr_info("spartan_fbcon: active at %pa (%dx%d) ramoops=%s\n",
		&(phys_addr_t){FB_PHYS}, FB_W, FB_H,
		rm_cons_std ? "on" : "skip");
}

static int cp_row = 114;

void spartan_cp(const char *msg)
{
	int saved_row, saved_col;
	const char *p = msg;

	if (!fb_base)
		return;
	if (cp_row >= MAX_ROWS - 1)
		cp_row = 114;
	saved_row = fb_row;
	saved_col = fb_col;
	fb_row = cp_row++;
	fb_col = 0;
	while (*p && fb_col < MAX_COLS - 1)
		fb_putc_raw(*p++, 0xffffff00, 0xff0000aa);
	while (fb_col < MAX_COLS - 1)
		fb_putc_raw(' ', 0xffffff00, 0xff0000aa);
	fb_row = saved_row;
	fb_col = saved_col;
}

void spartan_fb_bar(int band, u32 argb)
{
	spartan_fbcon_setup();
}

static int spartan_fbcon_early(void)
{
	spartan_fbcon_setup();
	return 0;
}
early_initcall(spartan_fbcon_early);

/* --- Continuous oplusreserve5 kmsg writeback --- */

#define TAG			"[op_kmsg_66] "
#define WB_BLOCK_SIZE		4096
#define BUF_SIZE_OF_LINE	2048
#define HEADER_BLOCK		1
#define KERNEL_HEAD_OFFSET	(4LL * 1024 * 1024)
#define PER_LOG_BLOCKS		512
#define MAX_LOG_NUM		8
#define MIN_PART_BYTES		(KERNEL_HEAD_OFFSET + \
				 ((loff_t)(HEADER_BLOCK + MAX_LOG_NUM * PER_LOG_BLOCKS) * \
				  WB_BLOCK_SIZE))

static const char LOG_THREAD_MAGIC[] = "PHOENIX2.0";

struct kernel_log_thread_header {
	u64 bootcount;
	char magic[12];
	char is_monitoring;
	char is_needfeedback;
	u64 last_bootcount;
	u64 nobootcount;
};

static char kmsg_wb_holder;

static int match_partlabel(struct device *dev, const void *data)
{
	struct block_device *bdev;
	const char *label = data;

	if (!dev->type || strcmp(dev->type->name, "partition") != 0)
		return 0;
	bdev = dev_to_bdev(dev);
	if (!bdev || !bdev->bd_meta_info || !bdev->bd_meta_info->volname[0])
		return 0;
	return strcmp(bdev->bd_meta_info->volname, label) == 0;
}

static dev_t find_oplusreserve5(void)
{
	struct device *dev;
	dev_t devt = 0;

	dev = class_find_device(&block_class, NULL, "oplusreserve5", match_partlabel);
	if (dev) {
		devt = dev->devt;
		put_device(dev);
	}
	return devt;
}

static void setup_bdev_file(struct file *filp, struct block_device *bdev)
{
	memset(filp, 0, sizeof(*filp));
	filp->f_mapping = bdev->bd_inode->i_mapping;
	filp->f_inode = bdev->bd_inode;
	filp->f_flags = O_DSYNC | __O_SYNC | O_NOATIME;
	filp->f_mode = FMODE_READ | FMODE_WRITE;
}

static int bdev_read_buf(struct block_device *bdev, void *buf, size_t len, loff_t pos)
{
	struct file filp;
	struct kiocb kiocb;
	struct iov_iter iter;
	struct kvec iov = { .iov_base = buf, .iov_len = len };
	ssize_t ret;

	setup_bdev_file(&filp, bdev);
	init_sync_kiocb(&kiocb, &filp);
	kiocb.ki_pos = pos;
	iov_iter_kvec(&iter, ITER_DEST, &iov, 1, len);
	ret = generic_file_read_iter(&kiocb, &iter);
	return ret > 0 ? 0 : (int)(ret ? ret : -EIO);
}

static int bdev_write_buf(struct block_device *bdev, const void *buf, size_t len, loff_t pos)
{
	struct file filp;
	struct kiocb kiocb;
	struct iov_iter iter;
	struct kvec iov = { .iov_base = (void *)buf, .iov_len = len };
	ssize_t ret;
	int err;

	setup_bdev_file(&filp, bdev);
	init_sync_kiocb(&kiocb, &filp);
	kiocb.ki_pos = pos;
	iov_iter_kvec(&iter, ITER_SOURCE, &iov, 1, len);
	ret = generic_write_checks(&kiocb, &iter);
	if (ret <= 0)
		return ret ? (int)ret : -EIO;
	ret = generic_perform_write(&kiocb, &iter);
	if (ret <= 0)
		return ret ? (int)ret : -EIO;
	err = file_write_and_wait_range(&filp, pos, pos + ret - 1);
	if (err)
		return err;
	blkdev_issue_flush(bdev);
	return (int)ret;
}

static int oplus_kmsg_wb_thread(void *unused)
{
	struct bdev_handle *handle = NULL;
	struct block_device *bdev;
	struct kernel_log_thread_header head;
	struct kmsg_dump_iter dumper;
	char *data_buf, *line_buf;
	loff_t slot_base, cur_pos;
	size_t len = 0;
	int temp_size = 0, block_cnt = 0, i;
	dev_t devt = 0;

	for (i = 0; i < 600 && !kthread_should_stop(); i++) {
		devt = find_oplusreserve5();
		if (devt)
			break;
		msleep(100);
	}
	if (!devt) {
		pr_err(TAG "oplusreserve5 partition not found after 60s\n");
		spartan_cp("CP8E: oplusreserve5 not found");
		return -ENODEV;
	}
	spartan_cp("CP8A: oplusreserve5 FOUND!");

	handle = bdev_open_by_dev(devt, BLK_OPEN_READ | BLK_OPEN_WRITE,
				  &kmsg_wb_holder, NULL);
	if (IS_ERR(handle)) {
		char msg[64];

		snprintf(msg, sizeof(msg), "CP8E: bdev_open err=%ld", PTR_ERR(handle));
		spartan_cp(msg);
		pr_err(TAG "bdev_open_by_dev failed: %ld\n", PTR_ERR(handle));
		return PTR_ERR(handle);
	}
	bdev = handle->bdev;
	if (bdev_nr_bytes(bdev) < MIN_PART_BYTES) {
		spartan_cp("CP8E: oplusreserve5 too small");
		bdev_release(handle);
		return -ENOSPC;
	}
	spartan_cp("CP8B: oplusreserve5 opened!");

	data_buf = kzalloc(WB_BLOCK_SIZE, GFP_KERNEL);
	line_buf = kzalloc(BUF_SIZE_OF_LINE, GFP_KERNEL);
	if (!data_buf || !line_buf) {
		kfree(line_buf);
		kfree(data_buf);
		bdev_release(handle);
		return -ENOMEM;
	}

	memset(&head, 0, sizeof(head));
	if (bdev_read_buf(bdev, &head, sizeof(head), KERNEL_HEAD_OFFSET) == 0 &&
	    memcmp(head.magic, LOG_THREAD_MAGIC, strlen(LOG_THREAD_MAGIC)) == 0) {
		head.bootcount++;
	} else {
		memset(&head, 0, sizeof(head));
		memcpy(head.magic, LOG_THREAD_MAGIC, strlen(LOG_THREAD_MAGIC));
		head.bootcount = 1;
	}
	{
		int wret = bdev_write_buf(bdev, &head, sizeof(head), KERNEL_HEAD_OFFSET);
		char msg[64];

		snprintf(msg, sizeof(msg), "CP8: oplusreserve5 wr=%d bc=%llu", wret, head.bootcount);
		spartan_cp(msg);
	}

	slot_base = KERNEL_HEAD_OFFSET +
		    ((loff_t)(HEADER_BLOCK + (head.bootcount % MAX_LOG_NUM) * PER_LOG_BLOCKS) *
		     WB_BLOCK_SIZE);
	cur_pos = slot_base;
	pr_info(TAG "writing 6.6 kmsg to slot %llu (bootcount=%llu off=%lld)\n",
		head.bootcount % MAX_LOG_NUM, head.bootcount, slot_base);

	memset(&dumper, 0, sizeof(dumper));
	kmsg_dump_rewind(&dumper);

	while (!kthread_should_stop()) {
		while (kmsg_dump_get_line(&dumper, true, line_buf, BUF_SIZE_OF_LINE, &len)) {
			if (!len)
				continue;
			if (temp_size + len > WB_BLOCK_SIZE) {
				bdev_write_buf(bdev, data_buf, WB_BLOCK_SIZE, cur_pos);
				memset(data_buf, 0, WB_BLOCK_SIZE);
				temp_size = 0;
				block_cnt++;
				if (block_cnt >= PER_LOG_BLOCKS)
					block_cnt = 0;
				cur_pos = slot_base + (loff_t)block_cnt * WB_BLOCK_SIZE;
			}
			memcpy(data_buf + temp_size, line_buf,
			       min_t(size_t, len, WB_BLOCK_SIZE - temp_size));
			temp_size += min_t(size_t, len, WB_BLOCK_SIZE - temp_size);
		}
		if (temp_size > 0)
			bdev_write_buf(bdev, data_buf, WB_BLOCK_SIZE, cur_pos);
		msleep(500);
	}

	kfree(line_buf);
	kfree(data_buf);
	bdev_release(handle);
	return 0;
}

static int __init oplus_kmsg_wb_init(void)
{
	struct task_struct *t;
	struct proc_dir_entry *ver_dir, *man_dir;

	ver_dir = proc_mkdir("oplusVersion", NULL);
	if (ver_dir) {
		proc_symlink("manifest", ver_dir,
			     "/vendor/odm/etc/vintf/manifest_dsds.xml");
		proc_symlink("telephony_manifest", ver_dir,
			     "/vendor/odm/etc/vintf/telephony_manifest_dsds.xml");
	}
	man_dir = proc_mkdir("oplusManifest", NULL);
	if (man_dir)
		proc_symlink("network_manifest", man_dir,
			     "/vendor/odm/etc/vintf/network_manifest_dsds.xml");

	t = kthread_run(oplus_kmsg_wb_thread, NULL, "op_kmsg_66");
	if (IS_ERR(t))
		pr_err(TAG "kthread_run failed: %ld\n", PTR_ERR(t));
	return 0;
}

late_initcall(oplus_kmsg_wb_init);
