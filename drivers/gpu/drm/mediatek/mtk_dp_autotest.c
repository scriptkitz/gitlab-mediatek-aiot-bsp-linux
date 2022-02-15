
#include "mtk_dp.h"
#include "mtk_dp_hal.h"
#include "mtk_dp_api.h"
#include "mtk_dp_reg.h"

#define PATTERN_NONE			0x0
#define PATTERN_D10_2			0x1
#define PATTERN_SYMBOL_ERR		0x2
#define PATTERN_PRBS7			0x3
#define PATTERN_80B			0x4
#define PATTERN_HBR2_COM_EYE		0x5
#define CP2520_PATTERN2                 0x6
#define CP2520_PATTERN3                 0x7

struct DP_CTS_AUTO_REQ {
	unsigned int test_link_training;
	unsigned int test_pattern_req;
	unsigned int test_edid_read;
	unsigned int test_link_rate;	//06h:1.62Gbps, 0Ah:2.7Gbps
	unsigned int test_lane_count;
	//01h:color ramps,02h:black&white vertical,03h:color square
	unsigned int test_pattern;
	unsigned int test_h_total;
	unsigned int test_v_total;
	unsigned int test_h_start;
	unsigned int test_v_start;
	unsigned int test_hsync_width;
	unsigned int test_hsync_polarity;
	unsigned int test_vsync_width;
	unsigned int test_vsync_polarity;
	unsigned int test_h_width;
	unsigned int test_v_height;
	unsigned int test_sync_clk;
	unsigned int test_color_fmt;
	unsigned int test_dynamic_range;
	unsigned int test_YCbCr_coefficient;
	unsigned int test_bit_depth;
	unsigned int test_refresh_denominator;
	unsigned int test_interlaced;
	unsigned int test_refresh_rate_numerator;
	unsigned int test_aduio_channel_count;
	unsigned int test_aduio_samling_rate;
};

enum DPTx_PG_Sel {
	DPTx_PG_20bit	= 0,
	DPTx_PG_80bit	= 1,
	DPTx_PG_11bit	= 2,
	DPTx_PG_8bit	= 3,
	DPTx_PG_PRBS7	= 4,
};

struct DP_CTS_AUTO_REQ cts_req;
bool mdrv_DPTx_Video_PG_AutoTest(struct mtk_dp *mtk_dp)//, BYTE ubDPCD_201)
{
	BYTE i;
	BYTE dpcd22x[16];  //220~22F
	BYTE dpcd23x[5];   //230~234
	BYTE dpcd27x[10];	//220~22F
	BYTE ucMISC[2] = {0x00};

	drm_dp_dpcd_read(&mtk_dp->aux, DPCD_00220, dpcd22x, 16);
	drm_dp_dpcd_read(&mtk_dp->aux, DPCD_00230, dpcd23x, 5);
	drm_dp_dpcd_read(&mtk_dp->aux, DPCD_00271, dpcd27x, 10);

	for (i = 0; i < 10; i++)
		DPTXMSG("dpcd27%d = 0x%x\n", i+1, dpcd27x[i]);

	cts_req.test_aduio_channel_count = (((dpcd27x[0]) & 0xF0) >> 4) + 1;
	cts_req.test_aduio_samling_rate = ((dpcd27x[0]) & 0x0F) + 1;
	DPTXMSG("channel = %d, sr = %d\n",
		cts_req.test_aduio_channel_count,
		cts_req.test_aduio_samling_rate);
	cts_req.test_pattern = (dpcd22x[1]);
	cts_req.test_h_total = ((dpcd22x[2]<<8) + (dpcd22x[3]));
	cts_req.test_v_total = ((dpcd22x[4]<<8) + (dpcd22x[5]));
	cts_req.test_h_start = ((dpcd22x[6]<<8) + (dpcd22x[7]));
	cts_req.test_v_start = ((dpcd22x[8]<<8) + (dpcd22x[9]));
	cts_req.test_hsync_polarity = ((dpcd22x[0xa] & 0x80)>>7);
	cts_req.test_hsync_width =
		(((dpcd22x[0xa] & 0x7f)<<8) + (dpcd22x[0xb]));
	cts_req.test_vsync_polarity = ((dpcd22x[0xc] & 0x80)>>7);
	cts_req.test_vsync_width =
		(((dpcd22x[0xc] & 0x7f)<<8) + (dpcd22x[0xd]));
	cts_req.test_h_width = ((dpcd22x[0xe]<<8) + (dpcd22x[0xf]));
	cts_req.test_v_height = ((dpcd23x[0]<<8) + (dpcd23x[1]));
	cts_req.test_sync_clk = (dpcd23x[2] & 0x1);
	cts_req.test_color_fmt = ((dpcd23x[2] & 0x6)>>1);
	cts_req.test_dynamic_range = ((dpcd23x[2] & 0x8)>>3);
	cts_req.test_YCbCr_coefficient = ((dpcd23x[2] & 0x10)>>4);
	cts_req.test_bit_depth = ((dpcd23x[2] & 0xe0)>>5);
	cts_req.test_refresh_denominator = (dpcd23x[3] & 0x1);
	cts_req.test_interlaced = ((dpcd23x[3] & 0x2)>>1);
	cts_req.test_refresh_rate_numerator = (dpcd23x[4]);

	DPTXMSG("[DPTXCTS] test request:\n");
	DPTXMSG("req.test_pattern = %d\n", cts_req.test_pattern);
	DPTXMSG("req.test_h_total = %d\n", cts_req.test_h_total);
	DPTXMSG("req.test_v_total = %d\n", cts_req.test_v_total);
	DPTXMSG("req.test_h_start = %d\n", cts_req.test_h_start);
	DPTXMSG("req.test_v_start = %d\n", cts_req.test_v_start);
	DPTXMSG("req.test_hsync_polarity = %d\n",
		cts_req.test_hsync_polarity);
	DPTXMSG("req.test_hsync_width = d\n",
		cts_req.test_hsync_width);
	DPTXMSG("req.test_vsync_polarity = %d\n",
		cts_req.test_vsync_polarity);
	DPTXMSG("req.test_vsync_width =  %d\n",
		cts_req.test_vsync_width);
	DPTXMSG("req.test_h_width = %d\n", cts_req.test_h_width);
	DPTXMSG("req.test_v_height = %d\n", cts_req.test_v_height);
	DPTXMSG("req.test_sync_clk = %d\n", cts_req.test_sync_clk);
	DPTXMSG("req.test_color_fmt = %d\n", cts_req.test_color_fmt);
	DPTXMSG("req.test_dynamic_range = %d\n",
		cts_req.test_dynamic_range);
	DPTXMSG("req.test_YCbCr_coefficient = %d\n",
		cts_req.test_YCbCr_coefficient);
	DPTXMSG("req.test_bit_depth = %d\n", cts_req.test_bit_depth);
	DPTXMSG("req.test_refresh_denominator = %d\n",
		cts_req.test_refresh_denominator);
	DPTXMSG("req.test_interlaced = %d\n",
		cts_req.test_interlaced);
	DPTXMSG("req.test_refresh_rate_numerator = %d\n",
		cts_req.test_refresh_rate_numerator);

	mtk_dp->info.DPTX_OUTBL.Htt = cts_req.test_h_total;
	mtk_dp->info.DPTX_OUTBL.Hde = cts_req.test_h_width;
	mtk_dp->info.DPTX_OUTBL.Hfp = cts_req.test_h_total
		- cts_req.test_h_start - cts_req.test_h_width;
	mtk_dp->info.DPTX_OUTBL.Hsw = cts_req.test_hsync_width;
	mtk_dp->info.DPTX_OUTBL.bHsp = cts_req.test_hsync_polarity;
	mtk_dp->info.DPTX_OUTBL.Hbp = cts_req.test_h_start
		- cts_req.test_hsync_width;
	mtk_dp->info.DPTX_OUTBL.Vtt = cts_req.test_v_total;
	mtk_dp->info.DPTX_OUTBL.Vde = cts_req.test_v_height;
	mtk_dp->info.DPTX_OUTBL.Vfp = cts_req.test_v_total
		- cts_req.test_v_start - cts_req.test_v_height;
	mtk_dp->info.DPTX_OUTBL.Vsw = cts_req.test_vsync_width;
	mtk_dp->info.DPTX_OUTBL.bVsp = cts_req.test_vsync_polarity;
	mtk_dp->info.DPTX_OUTBL.Vbp = cts_req.test_v_start
		- cts_req.test_vsync_width;
	mtk_dp->info.DPTX_OUTBL.Hbk = cts_req.test_h_total
		- cts_req.test_h_width;
	mtk_dp->info.DPTX_OUTBL.FrameRate = cts_req.test_refresh_rate_numerator;
	mtk_dp->info.DPTX_OUTBL.PixRateKhz = 0;
	mtk_dp->info.DPTX_OUTBL.Video_ip_mode = DPTX_VIDEO_PROGRESSIVE;
	if (cts_req.test_interlaced)
		DPTXMSG("Warning: not support interlace\n");

	//Clear MISC1&0 except [2:1]Colorfmt & [7:5]ColorDepth
	mhal_DPTx_SetMISC(mtk_dp, ucMISC);

	mtk_dp->info.format = cts_req.test_color_fmt;
	mtk_dp->info.depth = cts_req.test_bit_depth;
	//mtk_dp->info.DPTX_MISC.dp_misc.spec_def1 = cts_req.test_dynamic_range;

	mhal_DPTx_SetColorFormat(mtk_dp, mtk_dp->info.format);
	mhal_DPTx_SetColorDepth(mtk_dp, mtk_dp->info.depth);
	mhal_DPTx_SetMSA(mtk_dp);
	mdrv_DPTx_SetDPTXOut(mtk_dp);
	mdrv_DPTx_VideoMute(mtk_dp, false);

	return 0;
}

void mdrv_DPTx_Audio_PG_AutoTest(struct mtk_dp *mtk_dp)
{
	BYTE SDP_DB[32] = {0};
	BYTE SDP_HB[4] = {0};
	BYTE ucWordlength = WL_24bit;

	mhal_DPTx_Audio_SDP_Setting(mtk_dp, cts_req.test_aduio_channel_count);
	mhal_DPTx_Audio_Ch_Status_Set(mtk_dp, cts_req.test_aduio_channel_count,
		cts_req.test_aduio_samling_rate, ucWordlength);
	mdrv_DPTx_I2S_Audio_Enable(mtk_dp, false);

	SDP_HB[1] = DP_SPEC_SDPTYP_AINFO;
	SDP_HB[2] = 0x1B;
	SDP_HB[3] = 0x48;

	mdrv_DPTx_SPKG_SDP(mtk_dp, 1, 4, SDP_HB, SDP_DB);
}

bool mdrv_DPTx_PHY_AdjustSwingPre(struct mtk_dp *mtk_dp, BYTE ubLaneCount)
{
	BYTE ubSwingValue;
	BYTE ubPreemphasis;
	BYTE ubTempBuf1[0x2];
	BYTE ubDPCP_Buffer1[0x4];
	bool bReplyStatus = false;

	memset(ubDPCP_Buffer1, 0x0, sizeof(ubDPCP_Buffer1));
	bReplyStatus = drm_dp_dpcd_read(&mtk_dp->aux, DPCD_00206,
				ubTempBuf1, 0x2);
	drm_dp_dpcd_write(&mtk_dp->aux, DPCD_00103, ubDPCP_Buffer1, 0x4);
	if (bReplyStatus) {
		if (ubLaneCount >= 0x1) {
			ubSwingValue = (ubTempBuf1[0x0]&0x3);
			ubPreemphasis = ((ubTempBuf1[0x0]&0x0C)>>2);
			//Adjust the swing and pre-emphasis
			mhal_DPTx_SetSwingtPreEmphasis(mtk_dp, DPTx_LANE0,
				ubSwingValue, ubPreemphasis);
			//Adjust the swing and pre-emphasis done,
				//notify Sink Side
			ubDPCP_Buffer1[0x0] =
				ubSwingValue | (ubPreemphasis << 3);
			//MAX_SWING_REACHED
			if (ubSwingValue == DPTx_SWING3)
				ubDPCP_Buffer1[0x0] |= BIT(2);

			//MAX_PRE-EMPHASIS_REACHED
			if (ubPreemphasis == DPTx_PREEMPHASIS3)
				ubDPCP_Buffer1[0x0] |= BIT(5);

		}

		if (ubLaneCount >= 0x2) {
			ubSwingValue = (ubTempBuf1[0x0]&0x30) >> 4;
			ubPreemphasis = ((ubTempBuf1[0x0]&0xC0)>>6);
			//Adjust the swing and pre-emphasis
			mhal_DPTx_SetSwingtPreEmphasis(mtk_dp, DPTx_LANE1,
				ubSwingValue, ubPreemphasis);
			//Adjust the swing and pre-emphasis done,
				//notify Sink Side
			ubDPCP_Buffer1[0x1] =
				ubSwingValue | (ubPreemphasis << 3);
			if (ubSwingValue == DPTx_SWING3) {  //MAX_SWING_REACHED
				ubDPCP_Buffer1[0x1] |= BIT(2);
			}
			//MAX_PRE-EMPHASIS_REACHED
			if (ubPreemphasis == DPTx_PREEMPHASIS3)
				ubDPCP_Buffer1[0x1] |= BIT(5);

		}

		if (ubLaneCount == 0x4) {
			ubSwingValue = (ubTempBuf1[0x1]&0x3);
			ubPreemphasis = ((ubTempBuf1[0x1]&0x0C)>>2);

			//Adjust the swing and pre-emphasis
			mhal_DPTx_SetSwingtPreEmphasis(mtk_dp, DPTx_LANE2,
				ubSwingValue, ubPreemphasis);
			//Adjust the swing and pre-emphasis done,
				//notify Sink Side
			ubDPCP_Buffer1[0x2] =
				ubSwingValue | (ubPreemphasis << 3);
			if (ubSwingValue == DPTx_SWING3) { //MAX_SWING_REACHED
				ubDPCP_Buffer1[0x2] |= BIT(2);
			}
			//MAX_PRE-EMPHASIS_REACHED
			if (ubPreemphasis == DPTx_PREEMPHASIS3)
				ubDPCP_Buffer1[0x2] |= BIT(5);


			ubSwingValue = (ubTempBuf1[0x1]&0x30) >> 4;
			ubPreemphasis = ((ubTempBuf1[0x1]&0xC0)>>6);

			//Adjust the swing and pre-emphasis
			mhal_DPTx_SetSwingtPreEmphasis(mtk_dp, DPTx_LANE3,
				ubSwingValue, ubPreemphasis);
			//Adjust the swing and pre-emphasis done,
				//notify Sink Side
			ubDPCP_Buffer1[0x3] =
				ubSwingValue | (ubPreemphasis << 3);
			if (ubSwingValue == DPTx_SWING3) { //MAX_SWING_REACHED
				ubDPCP_Buffer1[0x3] |= BIT(2);
			}
			//MAX_PRE-EMPHASIS_REACHED
			if (ubPreemphasis == DPTx_PREEMPHASIS3)
				ubDPCP_Buffer1[0x3] |= BIT(5);

		}
		drm_dp_dpcd_write(&mtk_dp->aux, DPCD_00103,
			ubDPCP_Buffer1, 0x4);
	}
	return true;
}

void mhal_DPTx_PHY_ResetPattern(struct mtk_dp *mtk_dp)
{
	DPTXFUNC();
	//reset pattern
	mhal_DPTx_SetTxLane(mtk_dp, DPTx_LANE_4);
	mhal_DPTx_ProgramPatternEnable(mtk_dp, false);
	mhal_DPTx_PatternSelect(mtk_dp, 0x00);
	mhal_DPTx_PRBSEnable(mtk_dp, false);
	mhal_DPTx_ComplianceEyeEnSetting(mtk_dp, false);
}

void mhal_DPTx_PRBSEnable(struct mtk_dp *mtk_dp, bool bENABLE)
{
	DPTXFUNC();
	if (bENABLE)
		msWriteByteMask(mtk_dp, REG_3444_DP_TRANS_P0, (BIT3), BIT3);
	else
		msWriteByteMask(mtk_dp, REG_3444_DP_TRANS_P0, (0), BIT3);
}

void mhal_DPTx_ProgramPatternEnable(struct mtk_dp *mtk_dp, bool bENABLE)
{
	DPTXFUNC();
	if (bENABLE)
		msWriteByteMask(mtk_dp,
			REG_3440_DP_TRANS_P0,
			0x0F,
			MASKBIT(3 : 0));
	else
		msWriteByteMask(mtk_dp,
			REG_3440_DP_TRANS_P0,
			0,
			MASKBIT(3 : 0));
}

void mhal_DPTx_PatternSelect(struct mtk_dp *mtk_dp, int Value)
{
	DPTXFUNC();
	msWriteByteMask(mtk_dp,
		REG_3440_DP_TRANS_P0, (Value << 4), MASKBIT(6 : 4));
	msWriteByteMask(mtk_dp,
		REG_3440_DP_TRANS_P0 + 1, (Value), MASKBIT(2 : 0));
	msWriteByteMask(mtk_dp,
		REG_3440_DP_TRANS_P0 + 1, (Value << 4), MASKBIT(6 : 4));
	msWriteByteMask(mtk_dp,
		REG_3444_DP_TRANS_P0, (Value), MASKBIT(2 : 0));
}

void mhal_DPTx_SetProgramPattern(struct mtk_dp *mtk_dp,
	BYTE Value, BYTE  *usData)
{
	DPTXFUNC();
	//16bit RG need *2
	msWriteByte(mtk_dp, REG_3448_DP_TRANS_P0 + Value*6*2, usData[0]);
	msWriteByte(mtk_dp, REG_3448_DP_TRANS_P0 + 1 + Value*6*2, usData[1]);
	msWriteByte(mtk_dp, REG_344C_DP_TRANS_P0 + Value*6*2, usData[2]);
	msWriteByte(mtk_dp, REG_344C_DP_TRANS_P0 + 1 + Value*6*2, usData[3]);
	msWriteByte(mtk_dp, REG_3450_DP_TRANS_P0 + Value*6*2, usData[4]);
	msWriteByte(mtk_dp, REG_3450_DP_TRANS_P0 + 1 + Value*6*2, 0x00);
}

void mhal_DPTx_ComplianceEyeEnSetting(struct mtk_dp *mtk_dp, bool bENABLE)
{
	DPTXFUNC();
	if (bENABLE)
		msWriteByteMask(mtk_dp, REG_3478_DP_TRANS_P0, (BIT0), BIT0);
	else
		msWriteByteMask(mtk_dp, REG_3478_DP_TRANS_P0, (0), BIT0);
}

bool mdrv_DPTx_PHY_PatternSetting(struct mtk_dp *mtk_dp, BYTE ubPatternType,
	BYTE ubTEST_LANE_COUNT)
{
	BYTE i;
	BYTE PGdata[5] = {0x1F, 0x7C, 0xF0, 0xC1, 0x07};

	mhal_DPTx_DataLanePNSwap(mtk_dp, false);
	mhal_DPTx_PHY_ResetPattern(mtk_dp);
	switch (ubPatternType) {
	case PATTERN_NONE:
		//Disable U02 patch code, add interskew for test pattern,
			//lane1/2/3 select lane0 pipe delay
		break;
	case PATTERN_D10_2:
		mhal_DPTx_SetTxTrainingPattern(mtk_dp, BIT(4));
		mhal_DPTx_SetTxLane(mtk_dp, (ubTEST_LANE_COUNT/2));
		break;
	case PATTERN_SYMBOL_ERR:
		break;
	case PATTERN_PRBS7:
		mhal_DPTx_DataLanePNSwap(mtk_dp, true);
		mhal_DPTx_ProgramPatternEnable(mtk_dp, true);
		mhal_DPTx_PRBSEnable(mtk_dp, true);
		mhal_DPTx_ProgramPatternEnable(mtk_dp, true);
		mhal_DPTx_PRBSEnable(mtk_dp, true);
		mhal_DPTx_PatternSelect(mtk_dp, DPTx_PG_PRBS7);
		break;
	case PATTERN_80B:
		for (i = 0x0; i < 4; i++)
			mhal_DPTx_SetProgramPattern(mtk_dp, i, PGdata);

		mhal_DPTx_ProgramPatternEnable(mtk_dp, true);
		mhal_DPTx_PatternSelect(mtk_dp, DPTx_PG_80bit);
		break;
	case PATTERN_HBR2_COM_EYE:
		mhal_DPTx_ComplianceEyeEnSetting(mtk_dp, true);
		break;
	};
	return true;
}

bool mdrv_DPTx_CheckSSC(struct mtk_dp *mtk_dp)
{
	BYTE ubTempBuffer[0x2];

	drm_dp_dpcd_read(&mtk_dp->aux,
		DPCD_00003 + DPCD_02200*mtk_dp->training_info.bSinkEXTCAP_En,
		ubTempBuffer, 0x1);

	if (ubTempBuffer[0x0] & 0x1) {
		ubTempBuffer[0x0] = 0x10;
		drm_dp_dpcd_write(&mtk_dp->aux, DPCD_00107, ubTempBuffer, 0x1);
		mtk_dp->info.bSinkSSC_En = true;
		mhal_DPTx_SSCOnOffSetting(mtk_dp, true);
	} else {
		mtk_dp->info.bSinkSSC_En = false;
		mhal_DPTx_SSCOnOffSetting(mtk_dp, false);
	}

	return true;
}

bool mdrv_DPTx_PHY_AutoTest(struct mtk_dp *mtk_dp, BYTE ubDPCD_201)
{
	bool bAutoTestIRQ = false;
	BYTE ubDPCD_218 = 0x0;
	BYTE ubTempBuffer[0x10];
	BYTE ubDPCD_248;
	WORD usSYMERRCNT_N;             // for sym Error Count
	// for  1.sym Error Count (DPCD0210-0217)  / 2.PHY 80b(DPCD_0250-0259)
	BYTE ubDPCDRDBUF[10];
	BYTE ubTEST_LINK_RATE;   // DPCD_219
	BYTE ubTEST_LANE_COUNT;  // DPCD_220

	memset(ubTempBuffer, 0x0, sizeof(ubTempBuffer));
	DPTXMSG("PHY_AutoTest Start\n");
	DPTXMSG("DPCD 201 = 0x%x\n", ubDPCD_201);

	if (ubDPCD_201 & BIT(1)) {
		bAutoTestIRQ = true;
		drm_dp_dpcd_write(&mtk_dp->aux, DPCD_00201, &ubDPCD_201, 0x1);
		usleep_range(1000, 2000);
		drm_dp_dpcd_read(&mtk_dp->aux, DPCD_00218, &ubDPCD_218, 0x1);
		DPTXMSG("DPCD 218 = 0x%x\n", ubDPCD_218);

		switch (ubDPCD_218 & 0xFF)	{
		case BIT0://TEST_LINK_TRAINING:
			DPTXMSG("TEST_LINK_TRAINING\n");
			ubTempBuffer[0x0] = 0x01;
			drm_dp_dpcd_write(&mtk_dp->aux, DPCD_00260,
				ubTempBuffer, 0x1);
			drm_dp_dpcd_read(&mtk_dp->aux, DPCD_00219,
				&ubTEST_LINK_RATE, 0x1);
			drm_dp_dpcd_read(&mtk_dp->aux, DPCD_00220,
				&ubTEST_LANE_COUNT, 0x1);
			mtk_dp->training_info.bDPTxAutoTest_EN = true;

			if ((ubTEST_LINK_RATE != 0x0) &&
				(ubTEST_LANE_COUNT != 0x0)) {
				mtk_dp->training_info.ubLinkRate
					= ubTEST_LINK_RATE;
				mtk_dp->training_info.ubLinkLaneCount =
					ubTEST_LANE_COUNT;
				ubTempBuffer[0x0] = 0x0;
				drm_dp_dpcd_write(&mtk_dp->aux, DPCD_00102,
					ubTempBuffer, 0x1);
				ubTempBuffer[0x0] = 0x2;
				drm_dp_dpcd_write(&mtk_dp->aux, DPCD_00600,
					ubTempBuffer, 0x1);
				mdrv_DPTx_SetTrainingStart(mtk_dp);
			}
			return true;
			break;

		case BIT1: //TEST_VIDEO_PATTERN
			DPTXMSG("TEST_PATTERN\n");
			mtk_dp->training_info.bDPTxAutoTest_EN = true;
			mdrv_DPTx_Video_PG_AutoTest(mtk_dp);
/*
 *			ubTempBuffer[0x0] = 0x01;
 *			drm_dp_dpcd_write(&mtk_dp->aux, DPCD_00260,
 *				ubTempBuffer, 0x1);
 */
			return true;
			break;

		case (BIT1 | BIT5)://(TEST_VIDEO_PATTERN | TEST_AUDIO_PATTERN)
			DPTXMSG("TEST VIDEO/AUDIO PATTERN\n");
			mtk_dp->training_info.bDPTxAutoTest_EN = true;
			mdrv_DPTx_Video_PG_AutoTest(mtk_dp);
			mdrv_DPTx_Audio_PG_AutoTest(mtk_dp);
			ubTempBuffer[0x0] = 0x01;
			drm_dp_dpcd_write(&mtk_dp->aux, DPCD_00260,
				ubTempBuffer, 0x1);
			return true;

		case BIT2: //TEST_EDID_READ
			DPTXMSG("TEST_EDID_R\n");
			if (mtk_dp->edid)
				kfree(mtk_dp->edid);
			mtk_dp->edid = mtk_dp_handle_edid(mtk_dp);
			msleep(20);
			ubTempBuffer[0x0] = mtk_dp->edid->checksum;
			drm_dp_dpcd_write(&mtk_dp->aux, DPCD_00261, ubTempBuffer, 0x1);
			ubTempBuffer[0x0] = 0x05;
			drm_dp_dpcd_write(&mtk_dp->aux, DPCD_00260, ubTempBuffer, 0x1);
			return true;
			break;

		case BIT3://TEST_PHY_PATTERN
			DPTXMSG("PHY_TEST_PATTERN");
			drm_dp_dpcd_read(&mtk_dp->aux, 0x00248,
				&ubDPCD_248, 0x1);
			drm_dp_dpcd_read(&mtk_dp->aux, 0x00220,
				&ubTEST_LANE_COUNT, 0x1);
			mdrv_DPTx_PHY_AdjustSwingPre(mtk_dp, ubTEST_LANE_COUNT);
			switch (ubDPCD_248&0x07) {
			case PATTERN_NONE:
				mdrv_DPTx_PHY_PatternSetting(mtk_dp,
					PATTERN_NONE, ubTEST_LANE_COUNT);
				ubTempBuffer[0x0] = 0x01;
				drm_dp_dpcd_write(&mtk_dp->aux,
					DPCD_00260, ubTempBuffer, 0x1);
				break;
			case PATTERN_D10_2:
				mdrv_DPTx_PHY_PatternSetting(mtk_dp,
					PATTERN_D10_2, ubTEST_LANE_COUNT);
				usleep_range(2000, 3000);
				ubTempBuffer[0x0] = 0x01;
				drm_dp_dpcd_write(&mtk_dp->aux, DPCD_00260,
					ubTempBuffer, 0x1);
				break;
			case PATTERN_SYMBOL_ERR:
				mdrv_DPTx_PHY_PatternSetting(mtk_dp,
					PATTERN_SYMBOL_ERR, ubTEST_LANE_COUNT);
				ubTempBuffer[0x0] = 0x01;
				drm_dp_dpcd_write(&mtk_dp->aux, DPCD_00260,
					ubTempBuffer, 0x1);
				usSYMERRCNT_N = 0x0005;
				msleep(1000);
				drm_dp_dpcd_read(&mtk_dp->aux, DPCD_00210,
					ubDPCDRDBUF, 8);
				break;
			case PATTERN_PRBS7:
				mdrv_DPTx_PHY_PatternSetting(mtk_dp,
					PATTERN_PRBS7, ubTEST_LANE_COUNT);
				ubTempBuffer[0x0] = 0x01;
				drm_dp_dpcd_write(&mtk_dp->aux, DPCD_00260,
					ubTempBuffer, 0x1);
				msleep(1000);
				drm_dp_dpcd_read(&mtk_dp->aux, DPCD_00210,
					ubDPCDRDBUF, 8);
				break;
			case PATTERN_80B:
				mdrv_DPTx_PHY_PatternSetting(mtk_dp,
					PATTERN_80B, ubTEST_LANE_COUNT);
				drm_dp_dpcd_read(&mtk_dp->aux, DPCD_00250,
					ubDPCDRDBUF, 10);
				ubTempBuffer[0x0] = 0x01;
				drm_dp_dpcd_write(&mtk_dp->aux, DPCD_00260,
					ubTempBuffer, 0x1);
				break;

			case PATTERN_HBR2_COM_EYE:
				mdrv_DPTx_PHY_PatternSetting(mtk_dp,
					PATTERN_HBR2_COM_EYE,
					ubTEST_LANE_COUNT);
				ubTempBuffer[0x0] = 0x01;
				drm_dp_dpcd_write(&mtk_dp->aux, DPCD_00260,
					ubTempBuffer, 0x1);
				drm_dp_dpcd_read(&mtk_dp->aux, DPCD_00210,
					ubDPCDRDBUF, 8);
				ubTempBuffer[0x0] = 0x01;
				drm_dp_dpcd_write(&mtk_dp->aux, DPCD_00260,
					ubTempBuffer, 0x1);
				break;
			case CP2520_PATTERN3:
				mhal_DPTx_SetTxTrainingPattern(mtk_dp, BIT(7));
				mhal_DPTx_SetTxLane(mtk_dp,
					ubTEST_LANE_COUNT / 2);
				break;
			default:
				break;
			};
			break;

		default:
			DPTXMSG("DPCD 218 Not support\n");
			return false;
		}
	} else {
		bAutoTestIRQ = false;
		return false;
	}

	usleep_range(1000, 2000);
	mdrv_DPTx_CheckSSC(mtk_dp);
	return true;
}

void mdrv_DPTx_CheckSinkESI(struct mtk_dp *mtk_dp, u8 *pDPCD20x, u8 *pDPCD2002)
{
	u8 ubTempValue;

	if ((pDPCD20x[0x1]&BIT1) || (pDPCD2002[0x1]&BIT1)) {
		if (!mdrv_DPTx_PHY_AutoTest(mtk_dp,
			pDPCD20x[0x1] | pDPCD2002[0x1])) {
			if (mtk_dp->training_state > DPTX_NTSTATE_TRAINING_PRE)
				mtk_dp->training_state
					= DPTX_NTSTATE_TRAINING_PRE;
		}
	}

	if (pDPCD20x[0x1]&BIT0) { // not support, clrear it.
		ubTempValue = BIT0;
		drm_dp_dpcd_write(&mtk_dp->aux, DPCD_00201, &ubTempValue, 0x1);
	}
}

