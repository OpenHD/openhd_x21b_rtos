/**
  * Copyright (c) 2025 Fuzhou Rockchip Electronics Co., Ltd
  *
  * SPDX-License-Identifier: Apache-2.0
  ******************************************************************************
  * @file    icc_base.c
  * @version V0.1
  * @brief   interconnect init table
  *
  * Change Logs:
  * Date           Author          Notes
  * 2025-06-26     Canyang He      first implementation
  *
  ******************************************************************************
  */

#include <rtdevice.h>
#include <rtthread.h>

#if defined(RT_USING_ICC)
#include "drv_icc.h"

/** @addtogroup RKBSP_Driver_Reference
 *  @{
 */

/** @addtogroup ICC
 *  @{
 */

/** @defgroup ICC_How_To_Use How To Use
 *  @{
 @} */

/** @defgroup ICC_Private_Definition Private Definition
 *  @{
 */
/********************* Private MACRO Definition ******************************/

/********************* Private Structure Definition **************************/

/********************* Private Variable Definition ***************************/
RT_WEAK struct HAL_ICC_INIT icc_inits[] =
{
    /**
     * other init seting can be set like below as you need:
     * ICC_P0(3), ICC_P1(3), ICC_MODE(ICC_FIXED), ICC_BW(1), ICC_SAT(1), ICC_EXTPRI(1), ICC_SHAP(16)
     */
    INIT_ICC(ICC_DSP0, ICC_P0(2), ICC_P1(2)),
    INIT_ICC(ICC_DSP1, ICC_P0(2), ICC_P1(2)),
    INIT_ICC(ICC_COREMST, ICC_P0(2), ICC_P1(2)),
    INIT_ICC(ICC_CRYPTO, ICC_P0(1), ICC_P1(1)),
    INIT_ICC(ICC_DFT2APB, ICC_P0(1), ICC_P1(1)),
    INIT_ICC(ICC_FLEXBUS, ICC_P0(4), ICC_P1(4)),
    INIT_ICC(ICC_I2C2APB, ICC_P0(1), ICC_P1(1)),
    INIT_ICC(ICC_SPI2APB, ICC_P0(3), ICC_P1(3)),
    INIT_ICC(ICC_USB, ICC_P0(4), ICC_P1(4)),
    INIT_ICC(ICC_VOP, ICC_P0(3), ICC_P1(3)),
    INIT_ICC(ICC_DMACPERIA, ICC_P0(3), ICC_P1(3)),
    INIT_ICC(ICC_SDMMC, ICC_P0(3), ICC_P1(3)),
    INIT_ICC(ICC_DMACPERIB, ICC_P0(3), ICC_P1(3)),
    INIT_ICC(ICC_FSPI, ICC_P0(3), ICC_P1(3)),
    INIT_ICC(ICC_MAC, ICC_P0(3), ICC_P1(3)),
    /* sentinel */
    INIT_ICC(ICC_ID_MAX, {}),
};

/********************* Private Function Definition ***************************/

/** @} */
/********************* Public Function Definition ****************************/
/** @} */

/** @} */
#endif
