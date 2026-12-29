/*
 * @copyright (c) 2025 Tsingmicro Intelligent Technology Co., Limited
 * @FilePath: /develop/libs/apps/sample/drv/fbs/sample_fbs.c
 * @brief: An example for user to get aov encoded bitstream.
 *  	   [!!!NOTE!!!]:now just support normal bitstream, snap bitstream & jpeg not support yet.
 * @Author: 
 * @Version: 1.0
 * @Date: 2025-04-11
 */
#include <sys/mman.h>
#include <errno.h>
#include <signal.h>
#include <unistd.h>
#include <string.h>
#include <sys/prctl.h>
#include <stdio.h>
#include <sys/sysinfo.h>
#include <signal.h>
#include <unistd.h>
#include <string.h>
#include <sys/prctl.h>
#include <stdio.h>
#include <sys/ioctl.h>
#include <sys/sysinfo.h>
#include <stdbool.h>
#include <stdint.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <linux/ioctl.h>

#include "sharemsg_uapi.h"

#define SHAREMSG_DEV "/dev/sharemsg"
// #define DEBUG_SHAREMSG_MEM

int sharemsg_get_status(int fd, struct sharemsg_status *sharemsg_status)
{
    int ret;

    ret = ioctl(fd, SHAREMSG_IOC_GET_STATUS, sharemsg_status);
    if (ret == -1) {
        printf("GET STATUS fail, ret [%d] errno=%d-[%s]\n", ret, errno, strerror(errno));
        return -1;
    }
	printf("sharemsg_status->mem_len:0x%x\n", sharemsg_status->mem_len);
	printf("sharemsg_status->phy_addr:0x%x\n", sharemsg_status->phy_addr);

    return 0;
}

int sharemsg_mem_free(int fd)
{
    int ret;

    ret = ioctl(fd, SHAREMSG_IOC_FREE_MEM);
    if (ret == -1) {
        printf("FREE PIC fail, ret [%d] errno=%d-[%s]\n", ret, errno, strerror(errno));
        return -1;
    }

    return 0;
}

void usage(char* prog)
{
    printf("Usage: %s [path/to/save]\n", prog);
	printf("\n");
	printf("Example:\n");
	printf("%s /tmp/stream.dat\n", prog);
	printf("Tips: \n");
	printf(" Ensure the path have sufficient storage space.\n");
	printf(" After save, Press enter twice to exit.\n");

    return;
}

void reload_stub_data(void *vir_addr, size_t len)
{
	int rfd = open("/tmp/1118_whole.bin", O_RDONLY, 0777);
	if (rfd == -1) {
		printf("ERROR: could not open whole.bin...\n");
		perror("open");
		return;
	}

	size_t rd_num = read(rfd, vir_addr, len);
	printf("rfd %d, rd_num: 0x%x, len 0x%x\n", rfd, rd_num, len);
	close(rfd);
}

int main(int argc, char *argv[])
{
    int i;
    int fd;
    //int wfd;
	int wfd2;
    void *vir_addr;
    //int len;
    int off;
    int ret;
    char *savefile = NULL;
	venc_para_t *venc_para;
	rne_alg_para_t *alg_para;
	snap_bs_para_t *snap_bs_para;
	snap_jpeg_para_t *snap_jpeg_para;
	bare_paras_t *bare_paras;
    int bare_paras_size = sizeof(bare_paras_t);
    struct sharemsg_status sharemsg_status = {0};

	/* ==================================support now=============================================== */
    if (argc != 2) {
		printf("param number err!\n\n");
        usage(argv[0]);
        return 0;
    }
	if (0 == strcmp(argv[1], "--help")) {
        usage(argv[0]);
        return -1;
    }
    printf("=[APP]=\n");
    savefile = argv[1];
    printf("%s\n", savefile);
    if ((fd = open(SHAREMSG_DEV, (O_RDWR | O_SYNC))) == -1) {
        printf("ERROR: could not open %s...\n", SHAREMSG_DEV);
        return -1;
    }
    ret = sharemsg_get_status(fd, &sharemsg_status);
    printf("sharemsg mem-len:%x\n", sharemsg_status.mem_len);
    printf("sharemsg bare_paras_t size:%x\n", bare_paras_size);
    bare_paras = (bare_paras_t *)mmap(NULL, sharemsg_status.mem_len, (PROT_READ | PROT_WRITE),
                    MAP_SHARED, fd, 0);
    if (bare_paras == MAP_FAILED) {
        printf("ERROR: mmap() failed...\n");
        close(fd);
        return -1;
    }
    printf("mmap done, bare_paras %p ~ %p\n", bare_paras, (void *)bare_paras + sharemsg_status.mem_len);

#if 0 //reload
	reload_stub_data(bare_paras, sharemsg_status.mem_len);
#endif

    for (i = 0; i < MAX_MAIN_INST_NUM; i++) {
		venc_para = &bare_paras->venc_paras[i];
		printf("--------venc_para %p, size 0x%x----------\r\n", venc_para, sizeof(venc_para_t));
		printf("venc_para[%d]->fbs_base:%p\n", i, venc_para->fbs_base);
		printf("venc_para[%d]->fbs_len:0x%x\n", i, venc_para->fbs_len);
		printf("venc_para[%d]->fbs_eof:0x%x\n", i, venc_para->fbs_eof);
		printf("venc_para[%d]->fbs_rewind:0x%x\n", i, venc_para->fbs_rewind);
		printf("venc_para[%d]->rd_ptr1:%p\n", i, venc_para->rd_ptr1);
		printf("venc_para[%d]->rd_len1:0x%x\n", i, venc_para->rd_len1);
		printf("venc_para[%d]->rd_ptr2:%p\n", i, venc_para->rd_ptr2);
		printf("venc_para[%d]->rd_len2:0x%x\n", i, venc_para->rd_len2);
	}
	for (i = 0; i < MAX_SUB_INST_NUM; i++) {
		alg_para = &bare_paras->alg_paras[i];
		printf("--------alg_para %p, size 0x%x----------\r\n", alg_para, sizeof(rne_alg_para_t));
		printf("alg_para[%d]->curr_perdestrain_det:0x%x\n", i, alg_para->curr_perdestrain_det);
	}

	for (i = 0; i < 1; i++) {
		snap_bs_para = &bare_paras->snap_bs_paras[i];
		printf("--------snap_bs_para %p, size 0x%x----------\r\n", snap_bs_para, sizeof(snap_bs_para_t));
		printf("snap_bs[%d]->fbs_base:%p\n", i, snap_bs_para->fbs_base);
		printf("snap_bs[%d]->fbs_len:0x%x\n", i, snap_bs_para->fbs_len);
		printf("snap_bs[%d]->fbs_max_size:0x%x\n", i, snap_bs_para->fbs_max_size);
	}

	for (i = 0; i < 1; i++) {
		snap_jpeg_para = &bare_paras->snap_jpeg_paras[i];
		printf("--------snap_jpeg_para %p, size 0x%x----------\r\n", snap_jpeg_para, sizeof(snap_jpeg_para_t));
		printf("snap_jpeg[%d]->pic_base:%p\n", i, snap_jpeg_para->pic_base);
		printf("snap_jpeg[%d]->pic_len:0x%x\n", i, snap_jpeg_para->pic_len);
		printf("snap_jpeg[%d]->pic_max_size:0x%x\n", i, snap_jpeg_para->pic_max_size);
	}

#if 0
    wfd = open(savefile, O_WRONLY|O_CREAT|O_TRUNC,0777);
    if (wfd == -1) {
        printf("ERROR: could not open %s...\n", savefile);
        perror("open");
        return -1;
    }
#endif

#if 1  // backup whole paras
	if (!access("/tmp/rec_whole_paras", 0)) {
		int para_back_fd = open("/tmp/bare_paras.bin", O_WRONLY|O_CREAT|O_TRUNC,0777);
		if (para_back_fd == -1) {
			printf("ERROR: could not open /tmp/bare_paras.bin...\n");
		} else {
			size_t wr_back_num = write(para_back_fd, bare_paras, sharemsg_status.mem_len);
			printf("=[WRITE]=bare_paras %p, wr_num 0x%x, len 0x%x\n", bare_paras, wr_back_num, sharemsg_status.mem_len);
			close(para_back_fd);
		}
	}
#endif

	printf("\r\n>>>normal bit stream>>>\r\n");

    wfd2 = open(savefile, O_WRONLY|O_CREAT|O_TRUNC,0777);
    if (wfd2 == -1) {
        printf("ERROR: could not open savefile...\n");
        perror("open");
        return -1;
    }

    for (i = 0; i < MAX_MAIN_INST_NUM; i++) {
		venc_para = &bare_paras->venc_paras[i];
        // off = venc_para[i]->fbs_base - sharemsg_status.phy_addr;
        // printf("offset:0x%x\n", i, off);
        // vir_addr = (bare_paras_t *)mmap(NULL, venc_para[i]->fbs_len, (PROT_READ | PROT_WRITE),
        //                 MAP_SHARED, fd, off);
        // if (bare_paras == MAP_FAILED) {
        //     printf("ERROR: mmap() failed...\n");
        //     close(fd);
        //     return -1;
        // }
        off = (uint32_t)venc_para->fbs_base - sharemsg_status.phy_addr;
        printf("off:%x\n", off);
        vir_addr = (char *)bare_paras + off;
#ifdef DEBUG_SHAREMSG_MEM
		int j;
        printf("original data:\n");
        for (j = 0; j < 16; j++) {
            printf("%x ", *((char *)vir_addr + j));
        }
        for (j = 0; j < 16; j++) {
            *((char *)vir_addr + j) = 30 + j + i;
        }
        printf("\nmodified data:\n");
        for (j = 0; j < 16; j++) {
            printf("%x ", *((char *)vir_addr + j));
        }
        printf("\n");
        char dump_file[30] = {0};
    	snprintf(dump_file, sizeof(dump_file), "dump_fbs[%d]", i);
        printf("dump_file:%s\n", dump_file);
        int dumpfd = open(dump_file, O_WRONLY|O_CREAT|O_TRUNC,0777);
        if (dumpfd == -1) {
            printf("ERROR: could not open dump file...\n");
            perror("open");
            return -1;
        }
        write(dumpfd, vir_addr, venc_para->fbs_len);
        close(dumpfd);
	#endif
        //write(wfd, vir_addr, venc_para->fbs_len);
        //write(wfd, bare_paras, off + venc_para->fbs_max_size);
        //printf("=[WRITE0]=\n");
#ifndef DEBUG_SHAREMSG_MEM
		if (venc_para->rd_ptr1 != NULL) {
			vir_addr = (char *)bare_paras + off + (venc_para->rd_ptr1 - venc_para->fbs_base);
			void *start_addr = vir_addr;
			void *end_addr = vir_addr + venc_para->rd_len1;

			bs_hdr_t *bs_hdr = NULL;
			void *wr_start = NULL;
			unsigned int wr_len = 0;
			while (start_addr < end_addr) {
				bs_hdr = start_addr;
				if (bs_hdr->magic != BS_MAGIC) {
					start_addr++;
					continue;
				}
				printf("[bs_hdr] at %p: magic 0x%x, bs_type 0x%x, frm_id 0x%x, bs_len 0x%x, [%04d-%02d-%02d %02d:%02d:%02d]\n",
					bs_hdr, bs_hdr->magic, bs_hdr->bs_type, bs_hdr->frm_id, bs_hdr->bs_len,
					bs_hdr->tm.year, bs_hdr->tm.month, bs_hdr->tm.day, bs_hdr->tm.hour, bs_hdr->tm.minute, bs_hdr->tm.seconds);
				wr_start = start_addr + sizeof(bs_hdr_t);
				void *tail_addr = wr_start + bs_hdr->bs_len;
				if (tail_addr <= end_addr) {
					wr_len = bs_hdr->bs_len;
				} else {
					wr_len = end_addr - wr_start;
				}

				size_t wr_num = write(wfd2, wr_start, wr_len);
				printf("=[WRITE2]=wr_start %p, wr_num 0x%x, len 0x%x\n", wr_start, wr_num, wr_len);
				start_addr = tail_addr;
			}
			//printf("after while start_addr %p, end_addr %p\n", start_addr, end_addr);
	        //size_t wr_num = write(wfd2, vir_addr, venc_para->rd_len1);
        	//printf("=[WRITE2]=vir_addr %p, wr_num 0x%x, len 0x%x\n", vir_addr, wr_num, venc_para->rd_len1);
		}
		if (venc_para->rd_ptr2 != NULL) {
			vir_addr = (char *)bare_paras + off + (venc_para->rd_ptr2 - venc_para->fbs_base);
	        size_t wr_num = write(wfd2, vir_addr, venc_para->rd_len2);
			printf("=[WRITE3]=vir_addr %p, wr_num 0x%x, len 0x%x\n", vir_addr, wr_num, venc_para->rd_len2);
		}
#endif
	}

	/* ==================================support now=============================================== */

	/* ===========================note:below not support yet======================================= */

	printf("\r\n[NOTE:BELOW NOT SUPPORT YET]\r\n");
	printf("\r\n>>>snap bit stream>>>\r\n");

    int wfd3 = open("/tmp/snap.h265", O_WRONLY|O_CREAT|O_TRUNC,0777);
    if (wfd3 == -1) {
        printf("ERROR: could not open /tmp/snap.h265...\n");
        perror("open");
        return -1;
    }

	for (i = 0; i < 1; i++) {
		snap_bs_para = &bare_paras->snap_bs_paras[i];
		off = (uint32_t)snap_bs_para->fbs_base - sharemsg_status.phy_addr;
		printf("off:%x\n", off);
		vir_addr = (char *)bare_paras + off;

		if (snap_bs_para->fbs_base != NULL) {
			//vir_addr = (char *)bare_paras + off + (venc_para->rd_ptr1 - venc_para->fbs_base);
			void *start_addr = vir_addr;
			void *end_addr = vir_addr + snap_bs_para->fbs_len;

			bs_hdr_t *bs_hdr = NULL;
			void *wr_start = NULL;
			unsigned int wr_len = 0;
			while (start_addr < end_addr) {
				bs_hdr = start_addr;
				if (bs_hdr->magic != BS_MAGIC) {
					start_addr++;
					continue;
				}
				printf("[bs_hdr] at %p: magic 0x%x, bs_type 0x%x, frm_id 0x%x, bs_len 0x%x, [%04d-%02d-%02d %02d:%02d:%02d]\n",
					bs_hdr, bs_hdr->magic, bs_hdr->bs_type, bs_hdr->frm_id, bs_hdr->bs_len,
					bs_hdr->tm.year, bs_hdr->tm.month, bs_hdr->tm.day, bs_hdr->tm.hour, bs_hdr->tm.minute, bs_hdr->tm.seconds);
				wr_start = start_addr + sizeof(bs_hdr_t);
				void *tail_addr = wr_start + bs_hdr->bs_len;
				if (tail_addr <= end_addr) {
					wr_len = bs_hdr->bs_len;
				} else {
					wr_len = end_addr - wr_start;
				}

				size_t wr_num = write(wfd3, wr_start, wr_len);
				printf("=[WRITE3]=wr_start %p, wr_num 0x%x, len 0x%x\n", wr_start, wr_num, wr_len);
				start_addr = tail_addr;
			}
		}
	}

	printf("\r\n>>>snap jpeg>>>\r\n");

    int wfd5 = open("/tmp/snap.jpeg", O_WRONLY|O_CREAT|O_TRUNC,0777);
    if (wfd5 == -1) {
        printf("ERROR: could not open /tmp/snap.h265...\n");
        perror("open");
        return -1;
    }

	for (i = 0; i < 1; i++) {
		snap_jpeg_para = &bare_paras->snap_jpeg_paras[i];
		off = (uint32_t)snap_jpeg_para->pic_base - sharemsg_status.phy_addr;
		printf("off:%x\n", off);
		vir_addr = (char *)bare_paras + off;

		if (snap_jpeg_para->pic_base != NULL) {
			//vir_addr = (char *)bare_paras + off + (venc_para->rd_ptr1 - venc_para->fbs_base);
			size_t wr_num = write(wfd5, vir_addr, snap_jpeg_para->pic_len);
			printf("=[WRITE5]=wr_start %p, wr_num 0x%x, len 0x%x\n", vir_addr, wr_num, snap_jpeg_para->pic_len);
		}
	}
	/* ===========================note:up not support yet======================================= */

    getchar();
    sharemsg_mem_free(fd);
    getchar();

    close(fd);
    //close(wfd);
	close(wfd2);
	close(wfd3);
	close(wfd5);
    printf("=============[END]==============\n");

	(void)ret;
    return 0;
}
