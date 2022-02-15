/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * Copyright (c) 2021 MediaTek Inc.
 */

#ifndef __MTK_MDP_RDMA_H__
#define __MTK_MDP_RDMA_H__

enum mtk_mdp_rdma_profile {
	RDMA_CSC_RGB_TO_JPEG = 0,
	RDMA_CSC_RGB_TO_FULL709 = 1,
	RDMA_CSC_RGB_TO_BT601 = 2,
	RDMA_CSC_RGB_TO_BT709 = 3,
	RDMA_CSC_JPEG_TO_RGB = 4,
	RDMA_CSC_FULL709_TO_RGB = 5,
	RDMA_CSC_BT601_TO_RGB = 6,
	RDMA_CSC_BT709_TO_RGB = 7,
	RDMA_CSC_JPEG_TO_BT601 = 8,
	RDMA_CSC_JPEG_TO_BT709 = 9,
	RDMA_CSC_BT601_TO_JPEG = 10,
	RDMA_CSC_BT709_TO_BT601 = 11,
	RDMA_CSC_BT601_TO_BT709 = 12
};

struct mtk_mdp_rdma_cfg {
	enum mtk_mdp_rdma_profile profile;
	unsigned int pitch;
	unsigned int addr0;
	unsigned int width;
	unsigned int height;
	unsigned int x_left;
	unsigned int y_top;
	bool csc_enable;
	int fmt;
};

#endif // __MTK_MDP_RDMA_H__
