// SPDX-License-Identifier: GPL-2.0+
/*
 * (C) Copyright 2008 - 2009
 * Windriver, <www.windriver.com>
 * Tom Rix <Tom.Rix@windriver.com>
 *
 * Copyright 2011 Sebastian Andrzej Siewior <bigeasy@linutronix.de>
 *
 * Copyright 2014 Linaro, Ltd.
 * Rob Herring <robh@kernel.org>
 */
#include <command.h>
#include <config.h>
#include <common.h>
#include <env.h>
#include <errno.h>
#include <fastboot.h>
#include <log.h>
#include <malloc.h>
#include <linux/usb/ch9.h>
#include <linux/usb/gadget.h>
#include <linux/usb/composite.h>
#include <linux/compiler.h>
#include <g_dnl.h>

#define FASTBOOT_INTERFACE_CLASS    0xff
#define FASTBOOT_INTERFACE_SUB_CLASS    0xff//0x42
#define FASTBOOT_INTERFACE_PROTOCOL 0xff //0x03

#define RX_ENDPOINT_MAXIMUM_PACKET_SIZE_2_0  (0x0200)
#define RX_ENDPOINT_MAXIMUM_PACKET_SIZE_1_1  (0x0040)
#define TX_ENDPOINT_MAXIMUM_PACKET_SIZE      (0x0040)

#define EP_BUFFER_SIZE          512 //4096

static int fastboot_tx_write_str(const char *buffer);
static int fastboot_tx_write(const char *buffer, unsigned int buffer_size);

/*usb ftempl offset list
bin name                            |      offset        | partition total len
tx5112_lock_rgbir_pack.bin                   0                  16M
tx5112_lock_rgbir_firmware.bin               0                 6784KB
system.squashfs                           0x6A0000             9320kB
tx5112_lock_rgbir_face_feature.bin        0xFBA000             200KB
tx5112_lock_rgbir_user_cfg.bin            0xFEC000              80KB
*/

/*usb ftempl update define start*/
#define FTEMPL_UPDATE_CMD_HANDSHAKE_REQ  (0x10)
#define FTEMPL_UPDATE_CMD_HANDSHAKE_RES  (0x30)
#define FTEMPL_UPDATE_CMD_BIN_INFO_REQ   (0x11)
#define FTEMPL_UPDATE_CMD_BIN_INFO_RES   (0x31)
#define FTEMPL_UPDATE_CMD_TRANSPORT_REQ  (0x12)
#define FTEMPL_UPDATE_CMD_TRANSPORT_RES  (0x32)
#define FTEMPL_UPDATE_CMD_PROGRAM_REQ    (0x13)
#define FTEMPL_UPDATE_CMD_PROGRAM_RES    (0x33)
#define FTEMPL_UPDATE_CMD_RESET_REQ      (0x14)
#define FTEMPL_UPDATE_CMD_RESET_RES      (0x34)
#define FTEMPL_UPDATE_CMD_ERASE_CHIP_REQ (0x16)
#define FTEMPL_UPDATE_CMD_ERASE_CHIP_RES (0x36)
#define FTEMPL_UPDATE_CMD_READ_FLASH_REQ (0x15)
#define FTEMPL_UPDATE_CMD_READ_FLASH_RES (0x35)

#define FTEMPL_UPDATE_BIN_TOTAL_LEN (0x1000000)
/*usb ftempl update define end*/

/*usb ftempl update struct start*/

/*usb ftempl update struct end*/


/*usb ftempl update variable start*/
static uint8_t sf_probe_flag = 0;
static uint8_t sf_read_pack_flag = 0;
static uint32_t sf_read_flash_offset = 0;
static uint32_t load_addr_offset = 0;
static uint32_t load_addr_base = 0x02000000;
//static uint32_t current_bin_len = 0;
static uint32_t bin_total_len = 0;
static uint32_t burn_addr = 0;
static uint32_t ftempl_crc_table[256];
static char ftempl_handshake_res[25] = {0x54, 0x53, 0x4d, FTEMPL_UPDATE_CMD_HANDSHAKE_RES, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x08, 0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88, 0x00, 0x00, 0x00, 0x00};
static char ftempl_read_flahs_res[512] = {0x54, 0x53, 0x4d, FTEMPL_UPDATE_CMD_READ_FLASH_RES, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
static char ftempl_bin_info_res[17] = {0x54, 0x53, 0x4d, FTEMPL_UPDATE_CMD_BIN_INFO_RES, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
static char ftempl_transport_res[17] = {0x54, 0x53, 0x4d, FTEMPL_UPDATE_CMD_TRANSPORT_RES, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
static char ftempl_program_res[17] = {0x54, 0x53, 0x4d, FTEMPL_UPDATE_CMD_PROGRAM_RES, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
static char ftempl_reset_res[17] = {0x54, 0x53, 0x4d, FTEMPL_UPDATE_CMD_RESET_RES, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
static char ftempl_erase_chip_res[17] = {0x54, 0x53, 0x4d, FTEMPL_UPDATE_CMD_ERASE_CHIP_RES, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
/*usb ftempl update variable end*/

/*usb ftempl update function declaration start*/
static uint64_t ftempl_crc_reflect(uint64_t ref, uint8_t ch);
static void ftempl_crc_gen_normal_table(uint32_t *table);
static uint32_t ftempl_crc_reverse_table_crc(uint8_t *data, int32_t len, uint32_t *table);
static uint32_t ftempl_crc_crc32_bit(uint8_t *ptr, uint32_t len);
static void ftempl_handle_cmd(struct usb_request *req);
static void ftempl_handle_handshake(void);
static void ftempl_handle_bin_info(void);
static void ftempl_handle_transport(const char *data_addr, uint32_t len);
static void ftempl_handle_program(void);
static void ftempl_handle_reset(void);
static void ftempl_handle_erase_chip(void);
static void ftempl_handle_read_flash(uint32_t read_flash_offeset, uint32_t read_flash_len);
static void ftempl_cp_date_to_load_addr(const char *date_addr, uint32_t data_len);
static void ftempl_sf_update_pack(void);
static void ftempl_sf_read_flash(char *date_addr, uint32_t flash_offset,
                                 uint32_t read_len);
static void ftempl_sf_read_pack(void);
__attribute__((unused)) static void ftempl_sf_erase_full_flash(void);
static void ftempl_reset_cmd(void);
static void ftempl_sf_probe(void);
__attribute__((unused)) static void ftempl_test_cp_cmd(void);
__attribute__((unused)) static void ftempl_test_run_command(void);
__attribute__((unused)) static void ftempl_test_sf_read_cmd(void);
/*usb ftempl update function declaration end*/

/*usb ftempl update function realize start*/
static void ftempl_reset_cmd(void)
{
    run_command("reset", 0);
}

static void ftempl_sf_erase_full_flash(void)
{
    ftempl_sf_probe();
    run_command("sf erase 0 0x01000000", 0);
}

static void ftempl_sf_read_flash(char *date_addr, uint32_t flash_offset, uint32_t read_len)
{
#if 0
    char cli_cmd[100] = {0};
    snprintf(cli_cmd, sizeof(cli_cmd), "sf read 0x%x 0x%x 0x%x", (unsigned int)date_addr, flash_offset,
             read_len);
    ftempl_sf_probe();
//    printf("cmd:%s\n", cli_cmd);
    run_command(cli_cmd, 0);
#else
    uint32_t read_addr = load_addr_base + flash_offset;
    if(0 == sf_read_pack_flag) {
        ftempl_sf_read_pack();
        sf_read_pack_flag = 1;
    }
    memcpy((void *)date_addr, (const void *)read_addr, read_len);
    sf_read_flash_offset += flash_offset;
//    printf("read addr:%x flash_offset:%x\n", read_addr, flash_offset);
#endif
#if 0
    uint32_t i = 0;
    for(i = 0; i < read_len; i++) {
        printf("%x ", date_addr[i]);
    }
    printf("\n");
#endif
}

static void ftempl_test_sf_read_cmd(void)
{
    char cli_cmd[100] = {0};
    char temp_date[512] = {0};
    uint32_t i = 0;
    snprintf(cli_cmd, sizeof(cli_cmd), "sf read 0x%x 0 0x200", (unsigned int)temp_date);
    ftempl_sf_probe();
    run_command(cli_cmd, 0);
    for(i = 0; i < 512; i++) {
        printf("%x ", temp_date[i]);
    }
    printf("\n");
}

static void ftempl_sf_probe(void)
{
    if(0 == sf_probe_flag) {
        run_command("sf probe", 0);
        sf_probe_flag = 1;
    }
}

static void ftempl_sf_update_pack(void)
{
    char cli_cmd[100] = {0};
    if(load_addr_offset == bin_total_len) {
        ftempl_sf_probe();
        snprintf(cli_cmd, sizeof(cli_cmd), "sf update 0x02000000 0x%x 0x%x", burn_addr, bin_total_len);
        // printf("burn_addr = 0x%x, bin_total_len = 0x%x\n", burn_addr, bin_total_len);
        run_command(cli_cmd, 0);
		load_addr_offset = 0;
        burn_addr = 0;
        bin_total_len = 0;
    }
}

static void ftempl_sf_read_pack(void)
{
    ftempl_sf_probe();
    run_command("sf read 0x02000000 0x000000 0x01000000", 0);
}

static void ftempl_test_run_command(void)
{
    run_command("env print ipaddr", 0);
}

static void ftempl_test_cp_cmd(void)
{
    char cli_cmd[100] = {0};
    char temp_date[25] = {0};
    uint8_t i = 0;
    snprintf(cli_cmd, sizeof(cli_cmd), "cp.b 0x%x 0x%x 25", (unsigned int)ftempl_handshake_res,
             (unsigned int)temp_date);
    run_command(cli_cmd, 0);
    for(i = 0; i < 25; i++) {
        printf("%x ", temp_date[i]);
    }
    printf("\n");
}

static void ftempl_cp_date_to_load_addr(const char *date_addr, uint32_t data_len)
{
    char cli_cmd[100] = {0};
    uint32_t load_addr = load_addr_base + load_addr_offset;
    if(load_addr_offset < FTEMPL_UPDATE_BIN_TOTAL_LEN) {
        snprintf(cli_cmd, sizeof(cli_cmd), "cp.b 0x%x 0x%x 0x%x", (unsigned int)date_addr,
                 (unsigned int)load_addr, data_len);
//    printf("cli_cmd : %s\n", cli_cmd);
        run_command(cli_cmd, 0);
        load_addr_offset += data_len;
    }
    // printf("load_addr:0x%x load_addr_offset:0x%x data_len:0x%x\n", (unsigned int)load_addr,
    //        load_addr_offset, data_len);
}

static void ftempl_handle_handshake(void)
{
	load_addr_offset = 0;
    uint32_t crc = ftempl_crc_crc32_bit((uint8_t *)&ftempl_handshake_res[13], 8);
//    printf("crc : %x\n", crc);
    ftempl_handshake_res[21] = (0xff) & (crc >> 24);
    ftempl_handshake_res[22] = (0xff) & (crc >> 16);
    ftempl_handshake_res[23] = (0xff) & (crc >> 8);
    ftempl_handshake_res[24] = (0xff) & (crc >> 0);
    fastboot_tx_write((char *)ftempl_handshake_res, 25);
}

static void ftempl_handle_bin_info(void)
{
    uint32_t crc = ftempl_crc_crc32_bit((uint8_t *)&ftempl_bin_info_res[13], 0);
//    printf("crc : %x\n", crc);
    ftempl_bin_info_res[13] = (0xff) & (crc >> 24);
    ftempl_bin_info_res[14] = (0xff) & (crc >> 16);
    ftempl_bin_info_res[15] = (0xff) & (crc >> 8);
    ftempl_bin_info_res[16] = (0xff) & (crc >> 0);
    fastboot_tx_write((char *)ftempl_bin_info_res, 17);
}

static void ftempl_handle_transport(const char *data_addr, uint32_t len)
{
    // current_bin_len += len;
    // if (current_bin_len <= bin_total_len) {
    ftempl_cp_date_to_load_addr(data_addr, len);
    uint32_t crc = ftempl_crc_crc32_bit((uint8_t *)&ftempl_transport_res[13], 0);
//    printf("crc : %x\n", crc);
    ftempl_transport_res[13] = (0xff) & (crc >> 24);
    ftempl_transport_res[14] = (0xff) & (crc >> 16);
    ftempl_transport_res[15] = (0xff) & (crc >> 8);
    ftempl_transport_res[16] = (0xff) & (crc >> 0);
    fastboot_tx_write((char *)ftempl_transport_res, 17);
    // }
}

static void ftempl_handle_program(void)
{
    uint32_t crc = ftempl_crc_crc32_bit((uint8_t *)&ftempl_program_res[13], 0);
//    printf("crc : %x\n", crc);
    ftempl_program_res[13] = (0xff) & (crc >> 24);
    ftempl_program_res[14] = (0xff) & (crc >> 16);
    ftempl_program_res[15] = (0xff) & (crc >> 8);
    ftempl_program_res[16] = (0xff) & (crc >> 0);
    fastboot_tx_write((char *)ftempl_program_res, 17);
}

static void ftempl_handle_reset(void)
{
    uint32_t crc = ftempl_crc_crc32_bit((uint8_t *)&ftempl_reset_res[13], 0);
//    printf("crc : %x\n", crc);
    ftempl_reset_res[13] = (0xff) & (crc >> 24);
    ftempl_reset_res[14] = (0xff) & (crc >> 16);
    ftempl_reset_res[15] = (0xff) & (crc >> 8);
    ftempl_reset_res[16] = (0xff) & (crc >> 0);
    fastboot_tx_write((char *)ftempl_reset_res, 17);
}

static void ftempl_handle_erase_chip(void)
{
    uint32_t crc = ftempl_crc_crc32_bit((uint8_t *)&ftempl_erase_chip_res[13], 0);
//    printf("crc : %x\n", crc);
    ftempl_erase_chip_res[13] = (0xff) & (crc >> 24);
    ftempl_erase_chip_res[14] = (0xff) & (crc >> 16);
    ftempl_erase_chip_res[15] = (0xff) & (crc >> 8);
    ftempl_erase_chip_res[16] = (0xff) & (crc >> 0);
    fastboot_tx_write((char *)ftempl_erase_chip_res, 17);
}

static void ftempl_handle_read_flash(uint32_t read_flash_offeset, uint32_t read_flash_len)
{
    uint32_t total_date_len = read_flash_len + 8;
    uint32_t crc = 0;
    uint32_t res_read_date_start_offset = 21;
    uint32_t res_read_date_end_offset = res_read_date_start_offset + read_flash_len - 1;
    uint32_t res_total_len = 21 + read_flash_len + 4; // head + read_flash_len + crc
//    printf("total_date_len:%x\n", total_date_len);
    /* response packet
        +-------+----+------+-----+------+-----------------------------------+------+
        |head[3]|cmd |result|id[4]|len[4]|         data                      |crc[4]|
        +-------+----+------+-----+------+------------+-----------+----------+------+
                 0x35   0      0         |read_addr[4]|read_len[4]|flash data|
                                         +------------+-----------+----------+
    */
    /*total len*/
    ftempl_read_flahs_res[9] = (0xff) & (total_date_len >> 24);
    ftempl_read_flahs_res[10] = (0xff) & (total_date_len >> 16);
    ftempl_read_flahs_res[11] = (0xff) & (total_date_len >> 8);
    ftempl_read_flahs_res[12] = (0xff) & (total_date_len >> 0);
    /*read flash offset*/
    ftempl_read_flahs_res[13] = (0xff) & (read_flash_offeset >> 24);
    ftempl_read_flahs_res[14] = (0xff) & (read_flash_offeset >> 16);
    ftempl_read_flahs_res[15] = (0xff) & (read_flash_offeset >> 8);
    ftempl_read_flahs_res[16] = (0xff) & (read_flash_offeset >> 0);
    /*read flash len*/
    ftempl_read_flahs_res[17] = (0xff) & (read_flash_len >> 24);
    ftempl_read_flahs_res[18] = (0xff) & (read_flash_len >> 16);
    ftempl_read_flahs_res[19] = (0xff) & (read_flash_len >> 8);
    ftempl_read_flahs_res[20] = (0xff) & (read_flash_len >> 0);
    ftempl_sf_read_flash(&ftempl_read_flahs_res[res_read_date_start_offset], read_flash_offeset,
                         read_flash_len);
    crc = ftempl_crc_crc32_bit((uint8_t *)&ftempl_read_flahs_res[res_read_date_start_offset - 8],
                               total_date_len);
//    printf("crc : %x\n", crc);
    ftempl_read_flahs_res[res_read_date_end_offset + 1] = (0xff) & (crc >> 24);
    ftempl_read_flahs_res[res_read_date_end_offset + 2] = (0xff) & (crc >> 16);
    ftempl_read_flahs_res[res_read_date_end_offset + 3] = (0xff) & (crc >> 8);
    ftempl_read_flahs_res[res_read_date_end_offset + 4] = (0xff) & (crc >> 0);
    fastboot_tx_write((char *)ftempl_read_flahs_res, res_total_len);
}

static void ftempl_handle_cmd(struct usb_request *req)
{
    char *cmdbuf = req->buf;
    uint8_t cmd = 0;
    uint32_t read_flash_offset = 0;
    uint32_t read_flash_len = 0;
    uint32_t len = 0;
    // printf("recv len:%d,actual:%d\n", req->length, req->actual);
    if(req->actual <= req->length) {
        /*debug start*/
#if 0
        printf("recv len:%d,actual:%d\n", req->length, req->actual);
        for(int i = 0; i < (req->length); i++) {
            printf("%x ", cmdbuf[i]);
        }
        printf("\n");
#endif
        /*debug end*/
        cmd = cmdbuf[3];
        switch(cmd) {
            case FTEMPL_UPDATE_CMD_HANDSHAKE_REQ:
                printf("\n---ftempl update---> hand shake!\n\n");
                ftempl_handle_handshake();
                break;
            case FTEMPL_UPDATE_CMD_BIN_INFO_REQ:
                printf("\n---ftempl update---> bin info!\n\n");
                burn_addr = (cmdbuf[12] << 24) + (cmdbuf[13] << 16) + (cmdbuf[14] << 8) + (cmdbuf[15] << 0);
                bin_total_len = (cmdbuf[16] << 24) + (cmdbuf[17] << 16) + (cmdbuf[18] << 8) + (cmdbuf[19] << 0);
                ftempl_handle_bin_info();
                break;
            case FTEMPL_UPDATE_CMD_TRANSPORT_REQ:
                // printf("\n---ftempl update---> transport!\n\n");
                len = (cmdbuf[8] << 24) + (cmdbuf[9] << 16) + (cmdbuf[10] << 8) + (cmdbuf[11] << 0);
                // printf("len = 0x%x, burn_addr = 0x%x, bin_total_len = 0x%x\n", len, burn_addr, bin_total_len);
                ftempl_handle_transport(&cmdbuf[12], len);
                break;
            case FTEMPL_UPDATE_CMD_PROGRAM_REQ:
                printf("\n---ftempl update---> program!\n\n");
                ftempl_sf_update_pack();
                ftempl_handle_program();
                break;
            case FTEMPL_UPDATE_CMD_RESET_REQ:
                printf("\n---ftempl update---> reset!\n\n");
                ftempl_handle_reset();
                ftempl_reset_cmd();
                break;
            case FTEMPL_UPDATE_CMD_ERASE_CHIP_REQ:
                printf("\n---ftempl update---> erase chip!\n\n");
                ftempl_handle_erase_chip();
                break;
            case FTEMPL_UPDATE_CMD_READ_FLASH_REQ:
                printf("\n---ftempl update---> read flash!\n\n");
                read_flash_offset = (cmdbuf[12] << 24) + (cmdbuf[13] << 16) + (cmdbuf[14] << 8) + (cmdbuf[15] << 0);
                read_flash_len = (cmdbuf[16] << 24) + (cmdbuf[17] << 16) + (cmdbuf[18] << 8) + (cmdbuf[19] << 0);
//                printf("read_lfash_offset:%d,read_flash_len:%d\n", read_flash_offset, read_flash_len);
                ftempl_handle_read_flash(read_flash_offset, read_flash_len);
                break;
            default:
                printf("unknow cmd : %d\n", cmd);
                break;
        }
    } else {
        printf("buffer overflow.\n");
    }
}

static uint64_t ftempl_crc_reflect(uint64_t ref, uint8_t ch)
{
    int i;
    uint64_t value = 0;
    for(i = 1; i < (ch + 1); i++) {
        if(ref & 1) {
            value |= 1 << (ch - i);
        }
        ref >>= 1;
    }
    return value;
}

static void ftempl_crc_gen_normal_table(uint32_t *table)
{
    uint32_t gx = 0x04c11db7;
    uint32_t temp;
    int i, j;
    for(i = 0; i <= 0xFF; i++) {
        temp = ftempl_crc_reflect(i, 8);
        table[i] = temp << 24;
        for(j = 0; j < 8; j++) {
            unsigned long int t1, t2;
            unsigned long int flag = table[i] & 0x80000000;
            t1 = (table[i] << 1);
            if(flag == 0) {
                t2 = 0;
            } else {
                t2 = gx;
            }
            table[i] = t1 ^ t2;
        }
        table[i] = ftempl_crc_reflect(table[i], 32);
    }
}

static uint32_t ftempl_crc_reverse_table_crc(uint8_t *data, int32_t len, uint32_t *table)
{
    uint32_t crc = 0xffffffff;
    uint8_t *p = data;
    int i;
    for(i = 0; i < len; i++) {
        crc = table[(crc ^ (*(p + i))) & 0xff] ^ (crc >> 8);
    }
    return ~crc;
}

static uint32_t ftempl_crc_crc32_bit(uint8_t *ptr, uint32_t len)
{
    uint32_t crc;
    static uint8_t init_table = 0;
    if(init_table == 0) {
        init_table = 1;
        ftempl_crc_gen_normal_table(ftempl_crc_table);
    }
    crc = ftempl_crc_reverse_table_crc(ptr, len, ftempl_crc_table);
    return crc;
}
/*usb ftempl update function realize end*/

/*
 * EP_BUFFER_SIZE must always be an integral multiple of maxpacket size
 * (64 or 512 or 1024), else we break on certain controllers like DWC3
 * that expect bulk OUT requests to be divisible by maxpacket size.
 */

struct f_fastboot {
    struct usb_function usb_function;

    /* IN/OUT EP's and corresponding requests */
    struct usb_ep *in_ep, *out_ep;
    struct usb_request *in_req, *out_req;
};

static inline struct f_fastboot *func_to_fastboot(struct usb_function *f)
{
    return container_of(f, struct f_fastboot, usb_function);
}

static struct f_fastboot *fastboot_func;
#if 1
static struct usb_endpoint_descriptor hs_ep_in_int = {
    .bLength            = USB_DT_ENDPOINT_SIZE,
    .bDescriptorType    = USB_DT_ENDPOINT,
    .bEndpointAddress   = 0x81,
    .bmAttributes       = USB_ENDPOINT_XFER_INT,
    .wMaxPacketSize     = cpu_to_le16(8),
    //.bInterval          = 0,
    .bInterval          = 8,
};
static struct usb_endpoint_descriptor hs_ep_out_int = {
    .bLength            = USB_DT_ENDPOINT_SIZE,
    .bDescriptorType    = USB_DT_ENDPOINT,
    .bEndpointAddress   = 0x01,
    .bmAttributes       = USB_ENDPOINT_XFER_INT,
    .wMaxPacketSize     = cpu_to_le16(8),
    //.bInterval          = 0,
    .bInterval          = 8,
};
#endif
static struct usb_endpoint_descriptor fs_ep_in = {
    .bLength            = USB_DT_ENDPOINT_SIZE,
    .bDescriptorType    = USB_DT_ENDPOINT,
    .bEndpointAddress   = USB_DIR_IN,
    .bmAttributes       = USB_ENDPOINT_XFER_BULK,
    .wMaxPacketSize     = cpu_to_le16(64),
};

static struct usb_endpoint_descriptor fs_ep_out = {
    .bLength        = USB_DT_ENDPOINT_SIZE,
    .bDescriptorType    = USB_DT_ENDPOINT,
    .bEndpointAddress   = USB_DIR_OUT,
    .bmAttributes       = USB_ENDPOINT_XFER_BULK,
    .wMaxPacketSize     = cpu_to_le16(64),
};

static struct usb_endpoint_descriptor hs_ep_in = {
    .bLength        = USB_DT_ENDPOINT_SIZE,
    .bDescriptorType    = USB_DT_ENDPOINT,
    .bEndpointAddress   = USB_DIR_IN,
    .bmAttributes       = USB_ENDPOINT_XFER_BULK,
    .wMaxPacketSize     = cpu_to_le16(512),
};

static struct usb_endpoint_descriptor hs_ep_out = {
    .bLength        = USB_DT_ENDPOINT_SIZE,
    .bDescriptorType    = USB_DT_ENDPOINT,
    .bEndpointAddress   = USB_DIR_OUT,
    .bmAttributes       = USB_ENDPOINT_XFER_BULK,
    .wMaxPacketSize     = cpu_to_le16(512),
};

static struct usb_interface_descriptor interface_desc = {
    .bLength        = USB_DT_INTERFACE_SIZE,
    .bDescriptorType    = USB_DT_INTERFACE,
    .bInterfaceNumber   = 0x00,
    .bAlternateSetting  = 0x00,
    //.bNumEndpoints        = 0x02,
    .bNumEndpoints      = 0x04,
    .bInterfaceClass    = FASTBOOT_INTERFACE_CLASS,
    .bInterfaceSubClass = FASTBOOT_INTERFACE_SUB_CLASS,
    .bInterfaceProtocol = FASTBOOT_INTERFACE_PROTOCOL,
};

static struct usb_descriptor_header *fb_fs_function[] = {
    (struct usb_descriptor_header *) &interface_desc,
    (struct usb_descriptor_header *) &hs_ep_in_int,
    (struct usb_descriptor_header *) &hs_ep_out_int,
    (struct usb_descriptor_header *) &fs_ep_in,
    (struct usb_descriptor_header *) &fs_ep_out,
};
#if 1
static struct usb_descriptor_header *fb_hs_function[] = {
    (struct usb_descriptor_header *) &interface_desc,
    (struct usb_descriptor_header *) &hs_ep_in_int,
    (struct usb_descriptor_header *) &hs_ep_out_int,
    (struct usb_descriptor_header *) &hs_ep_in,
    (struct usb_descriptor_header *) &hs_ep_out,
    NULL,
};
#endif
static struct usb_endpoint_descriptor *
fb_ep_desc(struct usb_gadget *g, struct usb_endpoint_descriptor *fs,
           struct usb_endpoint_descriptor *hs)
{
    if(gadget_is_dualspeed(g) && g->speed == USB_SPEED_HIGH) {
			//printf("%s: gadget_is_dualspeed\n", __func__);
        return hs;
    }
    return fs;
}

/*
 * static strings, in UTF-8
 */
static const char fastboot_name[] = "ts uboot Fastboot";

static struct usb_string fastboot_string_defs[] = {
    [0].s = fastboot_name,
    {  }            /* end of list */
};

static struct usb_gadget_strings stringtab_fastboot = {
    .language   = 0x0409,   /* en-us */
    .strings    = fastboot_string_defs,
};

static struct usb_gadget_strings *fastboot_strings[] = {
    &stringtab_fastboot,
    NULL,
};

static void rx_handler_command(struct usb_ep *ep, struct usb_request *req);

static void fastboot_complete(struct usb_ep *ep, struct usb_request *req)
{
    int status = req->status;
    if(!status) {
        //printf("status: %d ep '%s' trans: %d\n", status, ep->name, req->actual);
        //fastboot_tx_write_str(test_usb_update_1);
    }
    return;
}


static int fastboot_bind(struct usb_configuration *c, struct usb_function *f)
{
    int id;
    struct usb_gadget *gadget = c->cdev->gadget;
    struct f_fastboot *f_fb = func_to_fastboot(f);
    const char *s;
	//printf("%s: \n", __func__);
    /* DYNAMIC interface numbers assignments */
    id = usb_interface_id(c, f);
    if(id < 0)
        return id;
    interface_desc.bInterfaceNumber = id;
    id = usb_string_id(c->cdev);
    if(id < 0)
        return id;
    fastboot_string_defs[0].id = id;
    interface_desc.iInterface = id;
    f_fb->in_ep = usb_ep_autoconfig(gadget, &fs_ep_in);
    if(!f_fb->in_ep)
        return -ENODEV;
    f_fb->in_ep->driver_data = c->cdev;
    f_fb->out_ep = usb_ep_autoconfig(gadget, &fs_ep_out);
    if(!f_fb->out_ep)
        return -ENODEV;
    f_fb->out_ep->driver_data = c->cdev;
    f->descriptors = fb_fs_function;
#if 1
    if(gadget_is_dualspeed(gadget)) {
		//printf("%s: 22222 gadget_is_dualspeed is true\n", __func__);
        /* Assume endpoint addresses are the same for both speeds */
        hs_ep_in.bEndpointAddress = fs_ep_in.bEndpointAddress;
        hs_ep_out.bEndpointAddress = fs_ep_out.bEndpointAddress;
        /* copy HS descriptors */
        f->hs_descriptors = fb_hs_function;
    }
#endif
	//printf("%s: 22222\n", __func__);
    s = env_get("serial#");
    if(s)
        g_dnl_set_serialnumber((char *)s);
    return 0;
}

static void fastboot_unbind(struct usb_configuration *c, struct usb_function *f)
{
    memset(fastboot_func, 0, sizeof(*fastboot_func));
}

static void fastboot_disable(struct usb_function *f)
{
    struct f_fastboot *f_fb = func_to_fastboot(f);
    usb_ep_disable(f_fb->out_ep);
    usb_ep_disable(f_fb->in_ep);
    if(f_fb->out_req) {
        free(f_fb->out_req->buf);
        usb_ep_free_request(f_fb->out_ep, f_fb->out_req);
        f_fb->out_req = NULL;
    }
    if(f_fb->in_req) {
        free(f_fb->in_req->buf);
        usb_ep_free_request(f_fb->in_ep, f_fb->in_req);
        f_fb->in_req = NULL;
    }
}

static struct usb_request *fastboot_start_ep(struct usb_ep *ep)
{
    struct usb_request *req;
    req = usb_ep_alloc_request(ep, 0);
    if(!req)
        return NULL;
    req->length = EP_BUFFER_SIZE;
    req->buf = memalign(CONFIG_SYS_CACHELINE_SIZE, EP_BUFFER_SIZE);
    if(!req->buf) {
        usb_ep_free_request(ep, req);
        return NULL;
    }
    memset(req->buf, 0, req->length);
    return req;
}

static int fastboot_set_alt(struct usb_function *f,
                            unsigned interface, unsigned alt)
{
    int ret;
    struct usb_composite_dev *cdev = f->config->cdev;
    struct usb_gadget *gadget = cdev->gadget;
    struct f_fastboot *f_fb = func_to_fastboot(f);
    const struct usb_endpoint_descriptor *d;
	//printf("%s: !!!!!!!!!!!!!!!!!\n", __func__);
	//printf("%s: func: %s intf: %d alt: %d\n",
	//      __func__, f->name, interface, alt);
    d = fb_ep_desc(gadget, &fs_ep_out, &hs_ep_out);
    ret = usb_ep_enable(f_fb->out_ep, d);
    //ret = dwc2_ep_enable(f_fb->out_ep, d);
    if(ret) {
        printf("failed to enable out ep\n");
        return ret;
    }
    f_fb->out_req = fastboot_start_ep(f_fb->out_ep);
    if(!f_fb->out_req) {
        printf("failed to alloc out req\n");
        ret = -EINVAL;
        goto err;
    }
    f_fb->out_req->complete = rx_handler_command;
    d = fb_ep_desc(gadget, &fs_ep_in, &hs_ep_in);
    ret = usb_ep_enable(f_fb->in_ep, d);
    if(ret) {
        printf("failed to enable in ep\n");
        goto err;
    }
    f_fb->in_req = fastboot_start_ep(f_fb->in_ep);
    if(!f_fb->in_req) {
        printf("failed alloc req in\n");
        ret = -EINVAL;
        goto err;
    }
    f_fb->in_req->complete = fastboot_complete;
    ret = usb_ep_queue(f_fb->out_ep, f_fb->out_req, 0);
    if(ret)
        goto err;
    return 0;
err:
    fastboot_disable(f);
    return ret;
}

static int fastboot_add(struct usb_configuration *c)
{
    struct f_fastboot *f_fb = fastboot_func;
    int status;
	//printf("%s: cdev: 0x%p\n", __func__, c->cdev);
	//printf("%s: cdev: 0x%p\n", __func__, c->cdev);
    if(!f_fb) {
        f_fb = memalign(CONFIG_SYS_CACHELINE_SIZE, sizeof(*f_fb));
        if(!f_fb)
            return -ENOMEM;
        fastboot_func = f_fb;
        memset(f_fb, 0, sizeof(*f_fb));
    }
    f_fb->usb_function.name = "f_fastboot";
    f_fb->usb_function.bind = fastboot_bind;
    f_fb->usb_function.unbind = fastboot_unbind;
    f_fb->usb_function.set_alt = fastboot_set_alt;
    f_fb->usb_function.disable = fastboot_disable;
    f_fb->usb_function.strings = fastboot_strings;
    status = usb_add_function(c, &f_fb->usb_function);
    if(status) {
        free(f_fb);
        fastboot_func = f_fb;
    }
    return status;
}
DECLARE_GADGET_BIND_CALLBACK(usb_dnl_fastboot, fastboot_add);

static int fastboot_tx_write(const char *buffer, unsigned int buffer_size)
{
    struct usb_request *in_req = fastboot_func->in_req;
    int ret;
    //printf("%s: buffer_size  =%d\n", __func__, buffer_size);
    memcpy(in_req->buf, buffer, buffer_size);
    //memcpy(in_req->buf, buffer, 8);
    in_req->length = buffer_size;
    //printf("%s: in_req->length  =%d\n", __func__, in_req->length);
    usb_ep_dequeue(fastboot_func->in_ep, in_req);
    ret = usb_ep_queue(fastboot_func->in_ep, in_req, 0);
    if(ret)
        printf("Error %d on queue\n", ret);
    return 0;
}

static int fastboot_tx_write_str(const char *buffer)
{
    return fastboot_tx_write(buffer, strlen(buffer));
}

void compl_do_reset(struct usb_ep *ep, struct usb_request *req)
{
    do_reset(NULL, 0, 0, NULL);
}

static unsigned int rx_bytes_expected(struct usb_ep *ep)
{
    int rx_remain = fastboot_data_remaining();
    unsigned int rem;
    unsigned int maxpacket = ep->maxpacket;
    if(rx_remain <= 0)
        return 0;
    else if(rx_remain > EP_BUFFER_SIZE)
        return EP_BUFFER_SIZE;
    /*
     * Some controllers e.g. DWC3 don't like OUT transfers to be
     * not ending in maxpacket boundary. So just make them happy by
     * always requesting for integral multiple of maxpackets.
     * This shouldn't bother controllers that don't care about it.
     */
    rem = rx_remain % maxpacket;
    if(rem > 0)
        rx_remain = rx_remain + (maxpacket - rem);
    return rx_remain;
}

void rx_handler_dl_image(struct usb_ep *ep, struct usb_request *req)
{
    char response[FASTBOOT_RESPONSE_LEN] = {0};
    unsigned int transfer_size = fastboot_data_remaining();
    const unsigned char *buffer = req->buf;
    unsigned int buffer_size = req->actual;
    if(req->status != 0) {
        printf("Bad status: %d\n", req->status);
        return;
    }
    if(buffer_size < transfer_size)
        transfer_size = buffer_size;
    fastboot_data_download(buffer, transfer_size, response);
    if(response[0]) {
        fastboot_tx_write_str(response);
    } else if(!fastboot_data_remaining()) {
        fastboot_data_complete(response);
        /*
         * Reset global transfer variable
         */
        req->complete = rx_handler_command;
        req->length = EP_BUFFER_SIZE;
        fastboot_tx_write_str(response);
    } else {
        req->length = rx_bytes_expected(ep);
    }
    req->actual = 0;
    usb_ep_queue(ep, req, 0);
}

static void do_exit_on_complete(struct usb_ep *ep, struct usb_request *req)
{
    g_dnl_trigger_detach();
}

void do_bootm_on_complete(struct usb_ep *ep, struct usb_request *req)
{
    fastboot_boot();
    do_exit_on_complete(ep, req);
}




static void rx_handler_command(struct usb_ep *ep, struct usb_request *req)
{
    char *cmdbuf = req->buf;
    //char response[FASTBOOT_RESPONSE_LEN] = {0};
    //int cmd = -1;
    if(req->status != 0 || req->length == 0)
        return;
#if 0
    if(req->actual < req->length) {
        cmdbuf[req->actual] = '\0';
        cmd = fastboot_handle_command(cmdbuf, response);
    } else {
        pr_err("buffer overflow");
        fastboot_fail("buffer overflow", response);
    }
    if(!strncmp("DATA", response, 4)) {
        req->complete = rx_handler_dl_image;
        req->length = rx_bytes_expected(ep);
    }
    if(!strncmp("OKAY", response, 4)) {
        switch(cmd) {
            case FASTBOOT_COMMAND_BOOT:
                fastboot_func->in_req->complete = do_bootm_on_complete;
                break;
            case FASTBOOT_COMMAND_CONTINUE:
                fastboot_func->in_req->complete = do_exit_on_complete;
                break;
            case FASTBOOT_COMMAND_REBOOT:
            case FASTBOOT_COMMAND_REBOOT_BOOTLOADER:
            case FASTBOOT_COMMAND_REBOOT_FASTBOOTD:
            case FASTBOOT_COMMAND_REBOOT_RECOVERY:
                fastboot_func->in_req->complete = compl_do_reset;
                break;
        }
    }
#else
    ftempl_handle_cmd(req);
#endif
    *cmdbuf = '\0';
    req->actual = 0;
    usb_ep_queue(ep, req, 0);
}
