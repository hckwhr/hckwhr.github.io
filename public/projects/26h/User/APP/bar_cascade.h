// Author: 郝晨凯
/**
 * bar_cascade.h —— 钢球位置角度 PD「停得住」版
 *
 * ★2026-08-01 目标改为"球能停下不动、梁不抖"，不追求精确 ±1cm。
 *   核心洞见：死区(1.34°)会把停下的球锁住 —— 所以让球一停就把梁保持水平、不再
 *   twitch，球停哪算哪、稳稳不动；只有球真被扰动滚起来(|v|>V_MOVE)才温和强阻尼
 *   刹停它，停下(|v|<V_STILL)又回到"冻住"。迟滞两个阈值拉开，避免状态来回抖。
 *
 * 控制律（迟滞状态机）：
 *   停稳(|v|<V_STILL) → theta = 0        （梁水平，死区静摩擦锁球，梁不动）
 *   在滚(|v|>V_MOVE)  → theta = Kp·(x−x_ref) + Kd·v   （弱居中 + 强阻尼刹停）
 *   绝对角度以真水平 BAR_P_LEVEL 为中心，位置模式(0xFD)下发，驱动器 20kHz 位置环跟踪。
 *
 * 方向：位置模式与点动(KEY2)同一下发路径，已验证。x>0→theta>0→+x端抬→球滚−x。
 * ⚠ 前提：机械底零点已由 KEY3顶到底 → KEY1单击 建立（BAR_P_LEVEL=250 才是真水平）。
 */
#ifndef __BAR_CASCADE_H
#define __BAR_CASCADE_H

#include "MyDefine.h"
#include "bar_mech.h"

/* ===================== 角度 PD（停得住版）===================== */
/** 位置误差(m)→角度(rad)。★弱居中：不追求精确，只在球滚时给点回中趋势 */
#define BARC_PD_KP          0.6f
/** 球速(m/s)→角度(rad)。★强阻尼：球一滚就用大角度刹停它，停下就交给冻住分支 */
#define BARC_PD_KD          1.0f
/** 球速物理限幅(m/s)：挡视觉 α-β 偶发 100~200cm/s 假速度 */
#define BARC_V_CLAMP        0.25f

/* ===================== "停得住"迟滞阈值 ===================== */
/** 球速 < 此(m/s) 判"停稳" → 梁水平冻住。1.5cm/s，高于视觉噪声地板(~1cm/s) */
#define BARC_V_STILL        0.015f
/** 球速 > 此(m/s) 才判"在滚" → 起 PD 刹停。2.5cm/s，与 V_STILL 拉开迟滞防抖动 */
#define BARC_V_MOVE         0.025f

/* ===================== 行程/换算/恢复 ===================== */
#define BARC_THETA_LIM      BAR_THETA_LIM_RAD
#define BARC_THETA_SOFT     BAR_THETA_SOFT_RAD
#define BARC_X_REF_LIM      0.10f
/** 视觉持续丢失(球滑到最左盲区)恢复角(rad)：梁往 +x 端下降,球滚右回视野 */
#define BARC_RECOVER_RAD    (2.0f * 0.0174533f)

/* ===================== VOFA+ 波形 =====================
 * ch0 x_ref|ch1 x|ch2 +1|ch3 −1|ch4=0|ch5 v|ch6=0|ch7 theta指令|ch8 vis (Δt=20,FireWater)
 */
#define BARC_VOFA_PRINT     1
#define BARC_VOFA_BAND      1
#define BARC_VOFA_DIV       1u

/* ===================== 接口 ===================== */
void  BarC_Init(void);
void  BarC_Loop(void);
void  BarC_Task(void);
void  BarC_SetEnable(uint8_t on);
uint8_t BarC_IsEnabled(void);
void  BarC_SetRefCm(float x_cm);
float BarC_GetRefCm(void);
float BarC_GetBallCm(void);
float BarC_GetBallVelCms(void);
float BarC_GetVRefCms(void);
float BarC_GetOmegaDps(void);
float BarC_GetThetaDeg(void);
uint8_t BarC_IsBallOk(void);
uint32_t BarC_GetLimitHits(void);

#endif /* __BAR_CASCADE_H */
