/*
 * Country-specific MCS/rate max TX power LUT (driver -> firmware via WSM MIB)
 *
 * Controlled by CONFIG_ATBM_COUNTRY_MCS_POWER_LUT.
 * LUT data lives in country_mcs_power_lut.c (country_pwr_*), separate from MCS_LUT_*.
 */
#ifndef ATBM_COUNTRY_MCS_POWER_H
#define ATBM_COUNTRY_MCS_POWER_H

#include "apollo.h"

#ifdef CONFIG_ATBM_COUNTRY_MCS_POWER_LUT

#define WSM_COUNTRY_MCS_POWER_VER		1
#define WSM_COUNTRY_MCS_POWER_HDR_SIZE	8

#define WSM_MCS_POWER_PROFILE_CRONUS_LITE	0	/* 6062C / 6062D firmware */
#define WSM_MCS_POWER_PROFILE_OCEANUS		1	/* 6162 firmware */
#define WSM_MCS_POWER_PROFILE_OCEANUS_LITE	2	/* 6162C firmware */

#define WSM_COUNTRY_MCS_POWER_FLAG_LAST_SEG	BIT(0)

#define WSM_COUNTRY_MCS_POWER_PAYLOAD_MAX	64

struct wsm_country_mcs_power_req {
	u8 version;
	u8 chip_profile;
	u8 band;
	u8 bw;
	u8 country[2];
	u8 rate_count;
	u8 flags;
	s8 power_lut[WSM_COUNTRY_MCS_POWER_PAYLOAD_MAX];
} __packed;

struct atbm_country_mcs_lut_blob {
	const s8 *lut_24g_20m;
	u8 len_24g_20m;
	const s8 *lut_24g_40m;
	u8 len_24g_40m;
	const s8 *lut_5g_20m;
	u8 len_5g_20m;
	const s8 *lut_5g_40m;
	u8 len_5g_40m;
	bool has_5g;
};

extern const struct atbm_country_mcs_lut_blob country_pwr_blob_6062c;
extern const struct atbm_country_mcs_lut_blob country_pwr_blob_6062d;
extern const struct atbm_country_mcs_lut_blob country_pwr_blob_6162;
extern const struct atbm_country_mcs_lut_blob country_pwr_blob_6162c;

enum atbm_mcs_power_chip_variant {
	ATBM_MCS_POWER_CHIP_6062C = 0,
	ATBM_MCS_POWER_CHIP_6062D = 1,
	ATBM_MCS_POWER_CHIP_6162  = 2,
	ATBM_MCS_POWER_CHIP_6162C = 3,
	ATBM_MCS_POWER_CHIP_MAX,
};

int atbm_country_mcs_power_apply(struct atbm_common *hw_priv,
				 const char country[2]);

enum atbm_mcs_power_chip_variant
atbm_mcs_power_chip_variant_from_id(u32 chip_id);

u8 atbm_mcs_power_wsm_profile_from_variant(enum atbm_mcs_power_chip_variant variant);

#endif /* CONFIG_ATBM_COUNTRY_MCS_POWER_LUT */

#endif /* ATBM_COUNTRY_MCS_POWER_H */
