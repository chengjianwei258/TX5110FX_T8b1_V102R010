/***************************************************************************
 * COPYRIGHT NOTICE
 * Copyright 2022 Tsingmicro, Inc.
 * All rights reserved.
 *
 * This program is free software and is provided to you under the terms of the
 * GNU General Public License version 2 as published by the Free Software
 * Foundation, and any use by you of this program is subject to the terms
 * of such GNU licence.
 *
 * Nema DC dpu driver
 ***************************************************************************/


#ifndef __TS_VIRT_ENC_CON_H__
#define __TS_VIRT_ENC_CON_H__

#include <drm/drm_panel.h>

int ts_virt_attach_panel(struct drm_panel *panel);
int ts_virt_deattach_panel(void);

#endif /* __TS_VIRT_ENC_CON_H__ */
