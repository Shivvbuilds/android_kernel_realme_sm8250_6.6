/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * Copyright (C) 2018-2020 Oplus. All rights reserved.
 */

#ifndef __FOCAL_COMMON_H__
#define __FOCAL_COMMON_H__

/*********PART1:Head files**********************/
#include <linux/firmware.h>
#include <linux/rtc.h>
#include <linux/syscalls.h>
#include <linux/timer.h>
#include <linux/time.h>
#include <linux/proc_fs.h>

#include "../touchpanel_common.h"
#include "../touch_comon_api/touch_comon_api.h"
#include "../touchpanel_autotest/touchpanel_autotest.h"
#include "../touchpanel_healthinfo/touchpanel_healthinfo.h"
#include "../touchpanel_healthinfo/touchpanel_exception.h"
#include <soc/oplus/device_info.h>

/*********PART2:Define Area**********************/
/*create apk debug channel*/
#define PROC_UPGRADE                            0
#define PROC_READ_REGISTER                      1
#define PROC_WRITE_REGISTER                     2
#define PROC_AUTOCLB                            4
#define PROC_UPGRADE_INFO                       5
#define PROC_WRITE_DATA                         6
#define PROC_READ_DATA                          7
#define PROC_SET_TEST_FLAG                      8
#define PROC_SET_SLAVE_ADDR                     10
#define PROC_HW_RESET                           11

#define WRITE_BUF_SIZE                          512
#define READ_BUF_SIZE                           512
#define FILE_NAME_LENGTH                        128

struct focal_testdata{
    int TX_NUM;
    int RX_NUM;
    int fd;
    int irq_gpio;
    int key_TX;
    int key_RX;
    uint64_t  TP_FW;
    const struct firmware *fw;
    bool fd_support;
    bool fingerprint_underscreen_support;
    uint64_t test_item;
};

//test item
enum {
    TYPE_ERROR                                  = 0x00,
    TYPE_NOISE_DATA                             = 0x01,
    TYPE_RAW_DATA                               = 0x02,
    TYPE_UNIFORMITY_DATA                        = 0x03,
    TYPE_SCAP_CB_DATA                           = 0x04,
    TYPE_SCAP_RAW_DATA                          = 0x05,
    TYPE_SCAP_CB_WATERPROOF_DATA                = 0x06,
    TYPE_PANEL_DIFFER_DATA                      = 0x07,
    TYPE_SCAP_RAW_WATERPROOF_DATA               = 0x08,
    TYPE_SHORT_DATA                             = 0x09,
    TYPE_OPEN_DATA                              = 0x0A,
    TYPE_CB_DATA                                = 0x0B,

    TYPE_BLACK_CB_DATA                          = 0x10,
    TYPE_BLACK_RAW_DATA                         = 0x11,
    TYPE_BLACK_NOISE_DATA                       = 0x12,
    

    TYPE_FACTORY_NOISE_DATA                     = 0x15,            /*limit from panel factory*/
    TYPE_FACTORY_RAW_DATA                       = 0x16,
    TYPE_FACTORY_UNIFORMITY_DATA                = 0x17,
    TYPE_FACTORY_SCAP_CB_DATA                   = 0x18,
    TYPE_FACTORY_SCAP_RAW_DATA                  = 0x19,
    TYPE_FACTORY_SCAP_CB_WATERPROOF_DATA        = 0x1A,
    TYPE_FACTORY_PANEL_DIFFER_DATA              = 0x1B,
    TYPE_FACTORY_SCAP_RAW_WATERPROOF_DATA       = 0x1C,

    TYPE_MAX                                    = 0xFF,
};

struct fts_proc_operations {
    void (*auto_test)    (struct seq_file *s, void *chip_data, struct focal_testdata *focal_testdata);
    void (*set_touchfilter_state)  (void *chip_data, uint8_t range_size);
    uint8_t (*get_touchfilter_state)  (void *chip_data);
};

int fts_create_proc(struct touchpanel_data *ts, struct fts_proc_operations *syna_ops);




/*********PART3:Struct Area**********************/
struct focal_debug_func
{
    void (*esd_check_enable)(void *chip_data, bool enable);
    bool (*get_esd_check_flag)(void *chip_data);
    void (*reset)(void *chip_data, int msecond);
    int  (*get_fw_version)(void *chip_data);
    int  (*dump_reg_sate)(void *chip_data, char *buf);
    void (*set_grip_handle)  (void *chip_data, int para_num, char *buf);
};

/*********PART4:function declare*****************/
int focal_create_sysfs(struct i2c_client * client);
int focal_create_apk_debug_channel(struct touchpanel_data *ts);
void ft_limit_read_std(struct seq_file *s, struct touchpanel_data *ts);

#endif /*__FOCAL_COMMON_H__*/
