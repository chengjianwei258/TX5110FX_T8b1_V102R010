#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <arm_neon.h>
#include "alphabet.h"
#include "soft_alphabet_overlay.h"

static char *alphabet = { "abcdefghijklmnopqrstuvwxyz" };
static int overlay_digital(unsigned char *yuvOut, const unsigned char *osd, int osdW, int osdH, int yuvW, int yuvH,
			   int x, int y)
{
    int i = 0, j = 0;
    if (x > yuvW || y > yuvH) {
        printf("pram err\n");
        return 0;
    }

    // 处理Y平面 (亮度)
    uint8x16_t zero_vec = vdupq_n_u8(0x00);    // 全0向量
    uint8x16_t eighty_vec = vdupq_n_u8(0x80);  // 全0x80向量

    // 计算Y平面的起始地址
    unsigned char *y_plane = yuvOut;
    const unsigned char *osd_y = osd;

    // 按16字节块处理Y平面 (SIMD宽度)
    const int y_block_size = 16;
    for (i = 0; i < osdH; i++) {
        unsigned char *dst = y_plane + yuvW * (i + y) + x;
        const unsigned char *src = osd_y + osdW * i;

        // 处理对齐的16字节块
        for (j = 0; j < osdW - y_block_size; j += y_block_size) {
            uint8x16_t osd_data = vld1q_u8(src + j);
            uint8x16_t mask = vceqq_u8(osd_data, zero_vec);
			mask = vmvnq_u8(mask);
			//根据掩码混合0x80和0x00
            uint8x16_t result = vbslq_u8(mask, eighty_vec, zero_vec);
            vst1q_u8(dst + j, result);
        }

        // 处理剩余的字节 (非对齐部分)
        for (; j < osdW; j++) {
            unsigned char osddata = src[j];
            dst[j] = (osddata != 0x00) ? 0x80 : 0x00;
        }
    }

	unsigned char *uvOut = yuvOut + yuvW * yuvH;
	for (i = 0; i < osdH / 2; i++) {
		for (j = 0; j < osdW / 2; j++) {
			unsigned char osddata = osd[osdW * i * 2 + j * 2];
			if (osddata != 0x00) {
				uvOut[yuvW * (i + y / 2) + x + j * 2] = 0xff; //u
				uvOut[yuvW * (i + y / 2) + x + j * 2 + 1] = 0x80; //v
			}
		}
	}

	return 0;
}

int overlay_id(int id, unsigned char *yuvOut, int yuvW, int yuvH, int x, int y)
{
	int temp_id = id;
	int units_digit = 0;
	int temp_x = (x / 2) * 2; //x need devided by 2
	int i = 0;
	int units_digit_num = 3;
	int postion = temp_x + digital_width * units_digit_num;
	int ret = 0;
	if (id == -1) {
		for (i = 0; i < units_digit_num; i++) {
			if (units_digit >= 0 && units_digit <= 9) {
				overlay_digital(yuvOut, DigitalArray[0], digital_width, digital_height, yuvW, yuvH,
						postion, y);
			}
			postion -= digital_width;
		}
	} else {
		for (i = 0; i < units_digit_num; i++) {
			units_digit = temp_id % 10;
			temp_id = temp_id / 10;
			if (units_digit >= 0 && units_digit <= 9) {
				overlay_digital(yuvOut, DigitalArray[units_digit], digital_width, digital_height, yuvW,
						yuvH, postion, y);
			}
			postion -= digital_width;
		}
	}
	return ret;
}

int overlay_confidence(float confidence, unsigned char *yuvOut, int yuvW, int yuvH, int x, int y)
{
	int temp_id = confidence * 100;
	int units_digit = 0;
	int temp_x = (x / 2) * 2; //x need devided by 2
	int i = 0;
	int units_digit_num = 4;
	int postion = temp_x + digital_width * units_digit_num;
	int ret = 0;
	if (confidence == -1) {
		for (i = 0; i < units_digit_num; i++) {
			if (units_digit >= 0 && units_digit <= 9) {
				overlay_digital(yuvOut, DigitalArray[0], digital_width, digital_height, yuvW, yuvH,
						postion, y);
			}
			postion -= digital_width;
		}
	} else {
		for (i = 0; i < units_digit_num; i++) {
			units_digit = temp_id % 10;
			temp_id = temp_id / 10;
			if (i == 2) {
				overlay_digital(yuvOut, DigitalArray[12], digital_width, digital_height, yuvW, yuvH,
						postion, y);
			} else {
				if (units_digit >= 0 && units_digit <= 9) {
					overlay_digital(yuvOut, DigitalArray[units_digit], digital_width,
							digital_height, yuvW, yuvH, postion, y);
				}
			}
			postion -= digital_width;
		}
	}
	return ret;
}

int overlay_letter(char *name, unsigned char *yuvOut, int yuvW, int yuvH, int x, int y)
{
	//int units_digit = 0;
	int temp_x = (x / 2) * 2 + 8; //x need devided by 2
	int alphabet_index = 0;
	int name_index = 0;
	int units_letter_num = strlen(name);
	//printf("letter len :%d\n", units_letter_num);
	int postion = temp_x;
	int ret = 0;
	for (name_index = 0; name_index < units_letter_num; name_index++) {
		for (alphabet_index = 0; alphabet_index < 26; alphabet_index++) {
			if (name[name_index] == alphabet[alphabet_index]) {
				break;
			}
		}
		if (alphabet_index < 26) {
			overlay_digital(yuvOut, LetterArray[alphabet_index], digital_width, digital_height, yuvW, yuvH, postion,
				y + 8);
			postion += letter_position_width;
		}
	}
	return ret;
}

int overlay_letter_confidence(char *name, float confidence, unsigned char *yuvOut, int yuvW, int yuvH, int x, int y)
{
	//int units_digit = 0;
	int temp_x = (x / 2) * 2 + 8; //x need devided by 2
	int alphabet_index = 0;
	int name_index = 0;
	int units_letter_num = strlen(name);
	//printf("letter len :%d\n", units_letter_num);
	int postion = temp_x;
	int ret = 0;
	for (name_index = 0; name_index < units_letter_num; name_index++) {
		for (alphabet_index = 0; alphabet_index < 26; alphabet_index++) {
			if (name[name_index] == alphabet[alphabet_index]) {
				break;
			}
		}
		if (alphabet_index < 26) {
			overlay_digital(yuvOut, LetterArray[alphabet_index], digital_width, digital_height, yuvW, yuvH, postion,
				y + 8);
			postion += letter_position_width;
		}
	}
	overlay_confidence(confidence, yuvOut, yuvW, yuvH, postion, y + 8);
	return ret;
}
