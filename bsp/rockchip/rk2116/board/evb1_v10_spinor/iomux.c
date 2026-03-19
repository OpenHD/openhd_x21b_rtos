/*
 * Copyright (c) 2024 Rockchip Electronics Co., Ltd.
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2024-11-08     Jason Zhu    first implementation
 */

/** @addtogroup RKBSP_Board_Driver
 *  @{
 */

/** @addtogroup IOMUX
 *  @{
 */

/** @defgroup How_To_Use How To Use
 *  @{
 @verbatim

 ==============================================================================
                    #### How to use ####
 ==============================================================================
 This file provide IOMUX for board, it will be invoked when board initialization.

 @endverbatim
 @} */
#include "rtdef.h"
#include "iomux.h"
#include "hal_base.h"

/********************* Private MACRO Definition ******************************/
/** @defgroup IOMUX_Private_Macro Private Macro
 *  @{
 */

/** @} */  // IOMUX_Private_Macro

/********************* Private Structure Definition **************************/
/** @defgroup IOMUX_Private_Structure Private Structure
 *  @{
 */

/** @} */  // IOMUX_Private_Structure

/********************* Private Variable Definition ***************************/
/** @defgroup IOMUX_Private_Variable Private Variable
 *  @{
 */

/** @} */  // IOMUX_Private_Variable

/********************* Private Function Definition ***************************/
/** @defgroup IOMUX_Private_Function Private Function
 *  @{
 */

/** @} */  // IOMUX_Private_Function

/********************* Public Function Definition ****************************/
#ifdef RT_USING_CEC
/**
 * @brief  Config iomux for CEC
 */
void cec_iomux_config(void)
{
    WRITE_REG_MASK_WE(PERIA_GRF->SOC_CON10,
                      PERIA_GRF_SOC_CON10_I2C3_SEL_MASK,
                      (0x1 << PERIA_GRF_SOC_CON10_I2C3_SEL_SHIFT));

    HAL_PINCTRL_SetIOMUX(GPIO_BANK0,
                         GPIO_PIN_B3 |  // HDMI_I2C_SCL
                         GPIO_PIN_B4 |  // HDMI_I2C_SDA
                         GPIO_PIN_B7 |  // HDMI_CEC
                         GPIO_PIN_C0,   // HDMI_HPD
                         PIN_CONFIG_MUX_FUNC1);

    HAL_PINCTRL_SetParam(GPIO_BANK0,
                         GPIO_PIN_B3 |  // HDMI_I2C_SCL
                         GPIO_PIN_B4 |  // HDMI_I2C_SDA
                         GPIO_PIN_B7 |  // HDMI_CEC
                         GPIO_PIN_C0,   // HDMI_HPD
                         PIN_CONFIG_IE_ENABLE);

    HAL_GPIO_SetPinDirection(GPIO0, GPIO_PIN_A4, GPIO_OUT);
    HAL_GPIO_SetPinLevel(GPIO0, GPIO_PIN_A4, GPIO_HIGH);
}
#endif

/**
 * @brief  Config iomux for FSPI0
 */
void fspi0_iomux_config(void)
{
    HAL_PINCTRL_SetIOMUX(GPIO_BANK4,
                         GPIO_PIN_A0 |  // FSPI_D3
                         GPIO_PIN_A1 |  // FSPI_D1
                         GPIO_PIN_A2 |  // FSPI_CSN
                         GPIO_PIN_A3 |  // FSPI_D0
                         GPIO_PIN_A4 |  // FSPI_CLK
                         GPIO_PIN_A5,   // FSPI_D2
                         PIN_CONFIG_MUX_FUNC1);
}

#ifdef RT_USING_I2C1
/**
 * @brief  Config iomux for I2C1
 */
void i2c1_iomux_config(void)
{
    HAL_PINCTRL_SetRMIO(GPIO_BANK2,
                        GPIO_PIN_A6,   // I2C1_SCL,
                        RM0_IO_I2C1_SCL);

    HAL_PINCTRL_SetRMIO(GPIO_BANK2,
                        GPIO_PIN_A7,   // I2C1_SDA
                        RM0_IO_I2C1_SDA);
}
#endif

#ifdef RT_USING_I2C4
/**
 * @brief  Config iomux for I2C4
 */
void i2c4_iomux_config(void)
{
    HAL_PINCTRL_SetRMIO(GPIO_BANK5,
                        GPIO_PIN_A1,   // I2C4_SCL,
                        RM1_IO_I2C4_SCL);

    HAL_PINCTRL_SetRMIO(GPIO_BANK5,
                        GPIO_PIN_A2,   // I2C4_SDA
                        RM1_IO_I2C4_SDA);
}
#endif

#ifdef RT_USING_LED_TUBE
/**
 * @brief  Config iomux for LED_TUBE
 */
void led_tube_iomux_config(void)
{
    HAL_PINCTRL_SetIOMUX(GPIO_BANK2,
                         GPIO_PIN_B4 |   // CLK
                         GPIO_PIN_B5 |   // data
                         GPIO_PIN_B6,    // power
                         PIN_CONFIG_MUX_FUNC0);

    HAL_PINCTRL_SetParam(GPIO_BANK2,
                         GPIO_PIN_B4 |
                         GPIO_PIN_B5 |
                         GPIO_PIN_B6,
                         PIN_CONFIG_PUL_NORMAL);   //HI-Z

    HAL_GPIO_SetPinDirection(GPIO2, GPIO_PIN_B4, GPIO_OUT);
    HAL_GPIO_SetPinDirection(GPIO2, GPIO_PIN_B5, GPIO_OUT);

    HAL_GPIO_SetPinDirection(GPIO2, GPIO_PIN_B6, GPIO_OUT);
    HAL_GPIO_SetPinLevel(GPIO2, GPIO_PIN_B6, GPIO_HIGH);
}
#endif

#ifdef RT_USING_PMIC
/**
 * @brief  Config iomux for opt PDM
 */
void pdm_iomux_config(void)
{
    HAL_PINCTRL_SetRMIO(GPIO_BANK2,
                        GPIO_PIN_B2,        //PDM_CLK
                        RM2_IO_PDM_CLK0);

    HAL_PINCTRL_SetRMIO(GPIO_BANK2,
                        GPIO_PIN_B3,        // PDM_SDI0
                        RM2_IO_PDM_SDI0);
}
#endif

#ifdef RT_USING_PWM0
/**
 * @brief  Config iomux for pwm0
 */
void pwm0_iomux_config(void)
{
    HAL_PINCTRL_SetRMIO(GPIO_BANK0,
                        GPIO_PIN_A5,   // PWM0_0
                        RM0_IO_PWM0_CH0);

    HAL_PINCTRL_SetIOMUX(GPIO_BANK0,
                         GPIO_PIN_B0,  // PWM0_3 IR
                         PIN_CONFIG_MUX_FUNC2);

    HAL_PINCTRL_SetParam(GPIO_BANK0,
                         GPIO_PIN_B0,       //PULL-UP
                         PIN_CONFIG_PUL_UP);
}
#endif

#ifdef RT_USING_PWM1
/**
 * @brief  Config iomux for pwm1
 */
void pwm1_iomux_config(void)
{
    HAL_PINCTRL_SetRMIO(GPIO_BANK4,
                        GPIO_PIN_B3,   // PWM1_0
                        RM1_IO_PWM1_CH0);

    HAL_PINCTRL_SetParam(GPIO_BANK4,
                         GPIO_PIN_B3,       //PULL-NORMAL
                         PIN_CONFIG_PUL_NORMAL);
}
#endif

#ifdef RT_USING_GMAC0
/**
 * @brief  Config iomux for RMII
 */
void rmii_iomux_config(void)
{
    HAL_PINCTRL_SetIOMUX(GPIO_BANK3,
                         GPIO_PIN_B0 |  // ETH_RMII_RXD0
                         GPIO_PIN_B1 |  // ETH_RMII_RXD1
                         GPIO_PIN_B2 |  // ETH_RMII_CLK
                         GPIO_PIN_B3 |  // ETH_RMII_TXD0
                         GPIO_PIN_B4 |  // ETH_RMII_TXD1
                         GPIO_PIN_B5 |  // ETH_RMII_TXEN
                         GPIO_PIN_B6 |  // ETH_RMII_MDC
                         GPIO_PIN_B7 |  // ETH_RMII_MDIO
                         GPIO_PIN_C0,   // ETH_RMII_CRSDV
                         PIN_CONFIG_MUX_FUNC1);
}
#endif

#ifdef RT_USING_HDMI_SWITCH_DRIVERS
/**
 * @brief  Config iomux for REPEAT POWER_EN
 */
void repeat_iomux_config(void)
{
    HAL_PINCTRL_SetIOMUX(GPIO_BANK2,
                         GPIO_PIN_B1,       //repeat power en
                         PIN_CONFIG_MUX_FUNC0);

    HAL_PINCTRL_SetParam(GPIO_BANK2,
                         GPIO_PIN_B1, // HI-Z
                         PIN_CONFIG_PUL_NORMAL);

    HAL_GPIO_SetPinDirection(GPIO2, GPIO_PIN_B1, GPIO_OUT);
    HAL_GPIO_SetPinLevel(GPIO2, GPIO_PIN_B1, GPIO_HIGH);
}
#endif

/**
 * @brief  Config iomux for SAI0
 */
void sai0_iomux_config(void)
{
    HAL_PINCTRL_SetRMIO(GPIO_BANK5,
                        GPIO_PIN_A5,   // SAI0_MCLK
                        RM2_IO_MCLK0);

    HAL_PINCTRL_SetRMIO(GPIO_BANK5,
                        GPIO_PIN_A6,   // SAI0_SCLK
                        RM2_IO_SAI0_SCLK);

    HAL_PINCTRL_SetRMIO(GPIO_BANK5,
                        GPIO_PIN_A7,   // SAI0_LRCK
                        RM2_IO_SAI0_LRCK);

    HAL_PINCTRL_SetRMIO(GPIO_BANK5,
                        GPIO_PIN_B0,   // SAI0_SDI0
                        RM2_IO_SAI0_SDI0);

    HAL_PINCTRL_SetRMIO(GPIO_BANK5,
                        GPIO_PIN_B1,   // SAI0_SDI1
                        RM2_IO_SAI0_SDI1);

    HAL_PINCTRL_SetRMIO(GPIO_BANK5,
                        GPIO_PIN_B2,   // SAI0_SDI2
                        RM2_IO_SAI0_SDI2);

    HAL_PINCTRL_SetRMIO(GPIO_BANK5,
                        GPIO_PIN_B3,   // SAI0_SDI3
                        RM2_IO_SAI0_SDI3);

}

/**
 * @brief  Config iomux for SAI1
 */
void sai1_iomux_config(void)
{
    HAL_PINCTRL_SetRMIO(GPIO_BANK1,
                        GPIO_PIN_A0,   // SAI1_SCLK
                        RM2_IO_SAI1_SCLK);

    HAL_PINCTRL_SetRMIO(GPIO_BANK1,
                        GPIO_PIN_A1,   // SAI1_LRCK
                        RM2_IO_SAI1_LRCK);

    HAL_PINCTRL_SetRMIO(GPIO_BANK1,
                        GPIO_PIN_A2,   // SAI1_SDO0
                        RM2_IO_SAI1_SDO0);

    HAL_PINCTRL_SetRMIO(GPIO_BANK1,
                        GPIO_PIN_A3,   // SAI1_SDO1
                        RM2_IO_SAI1_SDO1);
}

/**
 * @brief  Config iomux for SAI2
 */
void sai2_iomux_config(void)
{
    HAL_PINCTRL_SetRMIO(GPIO_BANK1,
                        GPIO_PIN_A4,   // SAI2_SDO0
                        RM2_IO_SAI2_SDO0);
}

/**
 * @brief  Config iomux for SAI4
 */
void sai4_iomux_config(void)
{
    HAL_PINCTRL_SetRMIO(GPIO_BANK5,
                        GPIO_PIN_B5,   // SAI4_MCLK
                        RM2_IO_MCLK4);

    HAL_PINCTRL_SetRMIO(GPIO_BANK5,
                        GPIO_PIN_B6,   // SAI4_SCLK
                        RM2_IO_SAI4_SCLK);

    HAL_PINCTRL_SetRMIO(GPIO_BANK5,
                        GPIO_PIN_B7,   // SAI4_LRCK
                        RM2_IO_SAI4_LRCK);

    HAL_PINCTRL_SetRMIO(GPIO_BANK5,
                        GPIO_PIN_C0,   // SAI4_SDI0
                        RM2_IO_SAI4_SDI);
}

/**
 * @brief  Config iomux for SAI5
 */
void sai5_iomux_config(void)
{
    HAL_PINCTRL_SetRMIO(GPIO_BANK5,
                        GPIO_PIN_C1,   // SAI5_SDI0
                        RM2_IO_SAI5_SDI);
}

/**
 * @brief  Config iomux for sdmmc
 */
#ifdef RT_USING_SDIO
void sdmmc_iomux_config(void)
{
    HAL_PINCTRL_SetIOMUX(GPIO_BANK2,
                         GPIO_PIN_A0 |  // SDMMC_CLK
                         GPIO_PIN_A1 |  // SDMMC_CMD
                         GPIO_PIN_A2 |  // SDMMC_D0
                         GPIO_PIN_A3 |  // SDMMC_D1
                         GPIO_PIN_A4 |  // SDMMC_D2
                         GPIO_PIN_A5,   // SDMMC_D3
                         PIN_CONFIG_MUX_FUNC1);

    HAL_PINCTRL_SetParam(GPIO_BANK2,
                         GPIO_PIN_A1 |   // SDMMC_CMD
                         GPIO_PIN_A2 |   // SDMMC_D0
                         GPIO_PIN_A3 |   // SDMMC_D1
                         GPIO_PIN_A4 |   // SDMMC_D2
                         GPIO_PIN_A5,    // SDMMC_D3
                         PIN_CONFIG_PUL_UP);

    HAL_PINCTRL_SetIOMUX(GPIO_BANK3,
                         GPIO_PIN_A0,   // SDMMC_DET_L
                         PIN_CONFIG_MUX_FUNC1);

    HAL_PINCTRL_SetIOMUX(GPIO_BANK0,
                         GPIO_PIN_A3,   // SD_PWREN_H GPIO
                         PIN_CONFIG_MUX_FUNC0);
}
#endif

/**
 * @brief  Config iomux for arc SPDIF_RX ARC
 */
void spdif_rx_arc_iomux_config(void)
{
    HAL_PINCTRL_SetRMIO(GPIO_BANK3,
                        GPIO_PIN_A5,
                        RM2_IO_NO_FUNCTION);

    HAL_PINCTRL_SetRMIO(GPIO_BANK5,
                        GPIO_PIN_B4,
                        RM2_IO_NO_FUNCTION);

    HAL_PINCTRL_SetRMIO(GPIO_BANK4,
                        GPIO_PIN_A6,   // SPDIF_RX ARC
                        RM2_IO_SPDIF_RX);
}

/**
 * @brief  Config iomux for arc SPDIF_RX OPT
 */
void spdif_rx_opt_iomux_config(void)
{
    HAL_PINCTRL_SetRMIO(GPIO_BANK4,
                        GPIO_PIN_A6,
                        RM2_IO_NO_FUNCTION);

    HAL_PINCTRL_SetRMIO(GPIO_BANK5,
                        GPIO_PIN_B4,
                        RM2_IO_NO_FUNCTION);

    HAL_PINCTRL_SetRMIO(GPIO_BANK3,
                        GPIO_PIN_A5,   // SPDIF_RX OPT
                        RM2_IO_SPDIF_RX);
}

/**
 * @brief  Config iomux for arc SPDIF_RX RP
 */
void spdif_rx_rp_iomux_config(void)
{
    HAL_PINCTRL_SetRMIO(GPIO_BANK4,
                        GPIO_PIN_A6,
                        RM2_IO_NO_FUNCTION);

    HAL_PINCTRL_SetRMIO(GPIO_BANK3,
                        GPIO_PIN_A5,
                        RM2_IO_NO_FUNCTION);

    HAL_PINCTRL_SetRMIO(GPIO_BANK5,
                        GPIO_PIN_B4,   // SPDIF_RX RP
                        RM2_IO_SPDIF_RX);
}

/**
 * @brief  Config iomux for SPDIF_TX
 */
void spdif_tx_iomux_config(void)
{
    HAL_PINCTRL_SetRMIO(GPIO_BANK3,
                        GPIO_PIN_A4,   // SPDIF_TX
                        RM2_IO_SPDIF_TX);
}

#ifdef RT_USING_UART0
/**
 * @brief  Config iomux for UART0
 */
void uart0_iomux_config(void)
{
    HAL_PINCTRL_SetRMIO(GPIO_BANK0,
                        GPIO_PIN_B1,   // UART0_TX_M0
                        RM2_IO_UART0_TX);

    HAL_PINCTRL_SetRMIO(GPIO_BANK0,
                        GPIO_PIN_B2,   // UART0_RX_M0
                        RM2_IO_UART0_RX);
}
#endif

#ifdef RT_USING_UART1
/**
 * @brief  Config iomux for UART1 BT
 */
void uart1_iomux_config(void)
{
    HAL_PINCTRL_SetRMIO(GPIO_BANK1,
                        GPIO_PIN_B0,   // UART1_TX_M0
                        RM0_IO_UART1_TX);

    HAL_PINCTRL_SetRMIO(GPIO_BANK1,
                        GPIO_PIN_B1,   // UART1_RX_M0
                        RM0_IO_UART1_RX);
}
#endif

#ifdef RT_USING_UART2
/**
 * @brief  Config iomux for UART2
 */
void uart2_iomux_config(void)
{
    HAL_PINCTRL_SetRMIO(GPIO_BANK3,
                        GPIO_PIN_A6,   // UART2_RX
                        RM1_IO_UART2_RX);

    HAL_PINCTRL_SetRMIO(GPIO_BANK3,
                        GPIO_PIN_A7,   // UART2_TX
                        RM1_IO_UART2_TX);
}
#endif

#ifdef RT_USING_USB_HOST
/**
 * @brief  Config iomux for usb host
 */
void usb_host_iomux_config(void)
{
    HAL_PINCTRL_SetIOMUX(GPIO_BANK0,
                         GPIO_PIN_A6,
                         PIN_CONFIG_MUX_FUNC0);

    HAL_PINCTRL_SetParam(GPIO_BANK0,
                         GPIO_PIN_A6, // HI-Z
                         PIN_CONFIG_PUL_NORMAL);

    HAL_GPIO_SetPinDirection(GPIO0, GPIO_PIN_A6, GPIO_OUT);
    HAL_GPIO_SetPinLevel(GPIO0, GPIO_PIN_A6, GPIO_HIGH);
}
#endif

/** @defgroup IOMUX_Public_Functions Public Functions
 *  @{
 */

void rt_hw_iomux_config(void)
{
    sai_mclkout_config_all();
#ifdef RT_USING_CEC
    cec_iomux_config();
#endif
    fspi0_iomux_config();
#ifdef RT_USING_I2C1
    i2c1_iomux_config();
#endif
#ifdef RT_USING_I2C4
    i2c4_iomux_config();
#endif
#ifdef RT_USING_LED_TUBE
    led_tube_iomux_config();
#endif
#ifdef RT_USING_PMIC
    pdm_iomux_config();
#endif
#ifdef RT_USING_PWM0
    pwm0_iomux_config();
#endif
#ifdef RT_USING_PWM1
    pwm1_iomux_config();
#endif
#ifdef RT_USING_GMAC0
    rmii_iomux_config();
#endif
    sai0_iomux_config();
    sai1_iomux_config();
    sai2_iomux_config();
    sai4_iomux_config();
    sai5_iomux_config();
#ifdef RT_USING_SDIO
    sdmmc_iomux_config();
#endif
    spdif_rx_arc_iomux_config();
    spdif_rx_opt_iomux_config();
    spdif_rx_rp_iomux_config();
#ifdef RT_USING_HDMI_SWITCH_DRIVERS
    repeat_iomux_config();
#endif
    spdif_tx_iomux_config();
#ifdef RT_USING_UART0
    uart0_iomux_config();
#endif
#ifdef RT_USING_UART1
    uart1_iomux_config();
#endif
#ifdef RT_USING_UART2
    uart2_iomux_config();
#endif
#ifdef RT_USING_USB_HOST
    usb_host_iomux_config();
#endif
}

/** @} */  // IOMUX_Public_Functions

/** @} */  // IOMUX

/** @} */  // RKBSP_Board_Driver
