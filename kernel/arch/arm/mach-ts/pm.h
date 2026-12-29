/***************************************************************************
 *                      COPYRIGHT NOTICE
 *               Copyright 2023 Tsingmicro, Inc.
 *                     All rights reserved.
 ***************************************************************************/

#ifndef __TS_PM_H__

#define ARM_THUMB_FLAG (0x00000001)
#define DDR_RETETION_FLG (0xAB)

struct ts_pm {
	uint32_t g_pm_ldr_pc;	// loader
	uint32_t g_pm_ldr_sp;
	uint32_t g_pm_ker_sp;	// kernel
	uint32_t g_pm_sleep_pin;// sleep-pin

	uint32_t g_ddr_pa;
	void __iomem *g_ddr_la;	
	uint32_t g_ddr_sz;
};

extern struct ts_pm g_tspm;

/* define in sleep.S */
void ts_resume(void);
void ts_suspend_hw(u32 ker_pc, u32 ldr_pc, u32 ldr_sp);

#endif /* __TS_PM_H */
