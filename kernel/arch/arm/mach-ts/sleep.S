/***************************************************************************
 *                      COPYRIGHT NOTICE
 *               Copyright 2023 Tsingmicro, Inc.
 *                     All rights reserved.
 ***************************************************************************/

#include <linux/linkage.h>


.text
.align
	

/*
 * ts_cpu_resume()
 * resume code entry for loader to call
 */
ENTRY(ts_resume)
	b	cpu_resume
ENDPROC(ts_resume)



/*
 *  set resume PC for loader,
 *  switch sp for loader, 
 *  then jump to loader to suspend
 *  r0 = kerner pc, for resume
 *  r1 = loader pc, jump to this pc for real suspend
 *  r2 = loader sp
 */
ENTRY(ts_suspend_hw)
	mov sp, r2	/* switch stack for loader */
	mrc p15, 0, r0, c1, c0, 0
	bic r0, r0, #0x1
	mcr p15, 0, r0, c1, c0, 0 /* disable mmu */
	isb
	bx r1           /* jump to loader, r0 save the resume pc */
ENDPROC(ts_suspend_hw)