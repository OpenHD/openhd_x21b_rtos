/**
  * Copyright (c) 2025 Rockchip Electronics Co., Ltd.
  *
  * SPDX-License-Identifier: Apache-2.0
  ******************************************************************************
  * @file    serdes_core.c
  * @author  Zitong Cai
  * @version V0.1
  * @date    12-Mar-2025
  * @brief   serdes driver
  *
  ******************************************************************************
  */

#include "core.h"
#ifdef RT_USING_SPI_EXTERNAL_MCU
#include "spi_external_mcu.h"
#endif
#ifdef RT_USING_IOEXPANDER
#include "nca9539.h"
#endif

RT_WEAK const struct serdes_desc rk_board_display_serdes[] = {0};

static const struct serdes_id_data serdes_of_match[] =
{
#ifdef RT_USING_SERDES_CHIP_MAXIM_MAX96789
    {.name = "max96789", .data = &serdes_max96789_data},
#endif
#ifdef RT_USING_SERDES_CHIP_MAXIM_MAX96752
    {.name = "max96752", .data = &serdes_max96752_data},
#endif
    { /* sentinel */ }
};

static int rt_ext_mcu_control(const struct rt_serdes_gpio *gpio, rt_bool_t state)
{
#ifdef RT_USING_SPI_EXTERNAL_MCU
    rt_size_t ret;
    rt_size_t size = 12;
    uint8_t spiBuf[13] = {0};
    struct rt_device_spi *rk_spi_dev;

    if (!gpio->name)
    {
        rt_kprintf("%s: gpio chip is null!\n", __func__);
        return -RT_ERROR;
    }

    rk_spi_dev = (struct rt_device_spi *)rt_device_find(gpio->name);
    if (rk_spi_dev == RT_NULL)
    {
        rt_kprintf("failed to find %s device\n", gpio->name);
        return -RT_ERROR;
    }

    get_buff_pwrctrl(spiBuf, gpio->bank_pin, state);

    if (rk_spi_dev->ops && rk_spi_dev->ops->write)
    {
        ret = rk_spi_dev->ops->write((struct rt_device *)rk_spi_dev, 0, spiBuf, size);
        if (ret != size)
            return -RT_ERROR;
    }

    return RT_EOK;
#else
    return -RT_ERROR;
#endif
}

static int rt_nca9539_control(const struct rt_serdes_gpio *gpio, rt_bool_t state)
{
#ifdef RT_USING_IOEXPANDER
    struct rt_device_pin *nca9539;

    if (!gpio->name)
    {
        rt_kprintf("%s: gpio chip is null!\n", __func__);
        return -RT_ERROR;
    }

    nca9539 = (struct rt_device_pin *)rt_device_find(gpio->name);
    if (nca9539 == RT_NULL)
    {
        rt_kprintf("failed to find %s device\n", gpio->name);
        return -RT_ERROR;
    }

    if (nca9539->ops && nca9539->ops->pin_mode)
        nca9539->ops->pin_mode(&nca9539->parent, gpio->bank_pin, PIN_MODE_OUTPUT);

    if (nca9539->ops && nca9539->ops->pin_write)
        nca9539->ops->pin_write(&nca9539->parent, gpio->bank_pin, state);

    return RT_EOK;
#else
    return -RT_ERROR;
#endif
}

int rt_serdes_reset_control(struct rt_serdes *serdes, rt_bool_t state)
{
    int ret = 0;
    enum control_type type;
    const struct rt_serdes_gpio *reset_gpio;
    const struct serdes_desc *serdes_desc = serdes->serdes_desc;

    if (!serdes || !serdes_desc)
        return -RT_ERROR;

    reset_gpio = serdes_desc->reset_gpio;
    if (!reset_gpio)
    {
        SERDES_DBG_MFD("serdes %s reset gpio is null\n", serdes->dev_name);
        return 0;
    }

    type = reset_gpio->type;
    if (!reset_gpio->active_state)
        state = !state;

    switch (type)
    {
    case CONSTANT:
        return 0;
    case GPIO:
        rt_pin_mode(reset_gpio->bank_pin, PIN_MODE_OUTPUT);
        rt_pin_write(reset_gpio->bank_pin, state);
        break;
    case NCA9539_GPIO:
        ret = rt_nca9539_control(reset_gpio, state);
        break;
    case EXTERNAL_MCU_GPIO:
        ret = rt_ext_mcu_control(reset_gpio, state);
        break;
    default:
        rt_kprintf("serdes %s reset gpio control type invalid\n", serdes->dev_name);
        return -RT_ERROR;
    }

    if (ret != RT_EOK)
        rt_kprintf("serdes %s %s reset-gpio %d fail\n",
                   serdes->dev_name, state ? "enable" : "disable", reset_gpio->bank_pin);
    else
        SERDES_DBG_MFD("serdes %s %s reset-gpio %d success\n",
                       serdes->dev_name, state ? "enable" : "disable", reset_gpio->bank_pin);

    return ret;
}

int rt_serdes_enable_control(struct rt_serdes *serdes, rt_bool_t state)
{
    int ret = 0;
    enum control_type type;
    const struct rt_serdes_gpio *enable_gpio;
    const struct serdes_desc *serdes_desc = serdes->serdes_desc;

    if (!serdes || !serdes_desc)
        return -RT_ERROR;

    enable_gpio = serdes_desc->enable_gpio;
    if (!enable_gpio)
    {
        SERDES_DBG_MFD("serdes %s enable gpio is null\n", serdes->dev_name);
        return 0;
    }

    type = enable_gpio->type;
    if (!enable_gpio->active_state)
        state = !state;

    switch (type)
    {
    case CONSTANT:
        return 0;
    case GPIO:
        rt_pin_mode(enable_gpio->bank_pin, PIN_MODE_OUTPUT);
        rt_pin_write(enable_gpio->bank_pin, state);
        break;
    case NCA9539_GPIO:
        ret = rt_nca9539_control(enable_gpio, state);
        break;
    case EXTERNAL_MCU_GPIO:
        ret = rt_ext_mcu_control(enable_gpio, state);
        break;
    default:
        rt_kprintf("serdes %s enable gpio control type invalid\n", serdes->dev_name);
        return -RT_ERROR;
    }

    if (ret != RT_EOK)
        rt_kprintf("serdes %s %s enable-gpio %d fail\n",
                   serdes->dev_name, state ? "enable" : "disable", enable_gpio->bank_pin);
    else
        SERDES_DBG_MFD("serdes %s %s enable-gpio %d success\n",
                       serdes->dev_name, state ? "enable" : "disable", enable_gpio->bank_pin);

    return ret;
}

rt_serdes_t rt_serdes_match(const struct serdes_desc *desc)
{
    rt_uint8_t i;
    rt_serdes_t serdes;
    const struct serdes_id_data *match;

    if (!desc || !desc->name)
        return RT_NULL;

    serdes = (rt_serdes_t)rt_calloc(1, sizeof(struct rt_serdes));
    if (!serdes)
    {
        rt_kprintf("%s: serdes failed to apply for memory\n", __func__);
        return RT_NULL;
    }

    for (match = serdes_of_match; match->name && desc->i2c_bus; match++)
    {
        if (strcmp(match->name, desc->name) == 0)
        {
            serdes->serdes_desc = desc;
            serdes->chip_data = match->data;
            rt_snprintf(serdes->dev_name, sizeof(serdes->dev_name),
                        "%s-00%02x-%s", desc->i2c_bus, desc->i2c_addr, desc->name);

            return serdes;
        }
    }

    rt_free(serdes);
    serdes = RT_NULL;

    SERDES_DBG_MFD("serdes %s match fail\n", desc->name);

    return RT_NULL;
}

rt_err_t serdes_reg_read(struct rt_serdes *serdes, rt_uint16_t reg, rt_uint8_t *val)
{
    rt_err_t ret;
    rt_uint8_t i2c_reg[2] = {0, 0};
    struct rt_i2c_msg msgs[2] = {0, 0};
    struct rt_i2c_client *serdes_client = serdes->serdes_client;

    if (!serdes_client)
        return -RT_ERROR;

    i2c_reg[0] = ((uint16_t)(reg >> 8) & 0xFF);
    i2c_reg[1] = ((uint16_t)(reg) & 0xFF);

    msgs[0].addr = serdes_client->client_addr;
    msgs[0].flags = RT_I2C_WR;
    msgs[0].buf = i2c_reg;
    msgs[0].len = 2;

    msgs[1].addr = serdes_client->client_addr;
    msgs[1].flags = RT_I2C_RD;
    msgs[1].buf = val;
    msgs[1].len = 1;

    ret = rt_i2c_transfer(serdes_client->bus, msgs, 2);

    SERDES_DBG_I2C("%s %s read Reg%04x %04x ret=%d\n",
                   __func__, serdes->dev_name, reg, *val, ret);

    if (ret == 2)
        return RT_EOK;

    return -RT_ERROR;
}

rt_err_t serdes_reg_write(struct rt_serdes *serdes, rt_uint16_t reg, rt_uint8_t val)
{
    rt_err_t ret;
    rt_uint8_t buf[4];
    struct rt_i2c_msg msgs;
    struct rt_i2c_client *serdes_client = serdes->serdes_client;

    if (!serdes_client)
        return -RT_ERROR;

    buf[0] = ((uint16_t)(reg >> 8) & 0xFF);
    buf[1] = ((uint16_t)(reg) & 0xFF);
    buf[2] = val;

    msgs.addr = serdes_client->client_addr;
    msgs.flags = RT_I2C_WR;
    msgs.buf = buf;
    msgs.len = 3;

    ret = rt_i2c_transfer(serdes_client->bus, &msgs, 1);

    SERDES_DBG_I2C("%s %s Write Reg%04x %04x ret=%d\n",
                   __func__, serdes->dev_name, reg, val, ret);

    if (ret == 1)
        return RT_EOK;

    return -RT_ERROR;
}

rt_err_t serdes_set_bits(struct rt_serdes *serdes, rt_uint16_t reg,
                         rt_uint8_t mask, rt_uint8_t val)
{
    rt_err_t ret;
    rt_uint8_t value;
    struct rt_i2c_client *serdes_client = serdes->serdes_client;

    if (!serdes_client)
        return -RT_ERROR;

    SERDES_DBG_I2C("%s %s update Reg%04x %04x mask %04x\n",
                   __func__, serdes->dev_name, reg, val, mask);

    ret = serdes_reg_read(serdes, reg, &value);
    if (ret != RT_EOK)
        return ret;

    value &= ~mask;
    value |= val;
    ret = serdes_reg_write(serdes, reg, value);
    if (ret != RT_EOK)
        return ret;

    return RT_EOK;
}

int serdes_i2c_set_sequence(struct rt_serdes *serdes)
{
    int ret;
    rt_uint8_t i, def, num = 0;
    const struct rt_serdes_config *serdes_init_seq;
    const struct serdes_desc *serdes_desc = serdes->serdes_desc;
    const struct serdes_chip_data *chip_data = serdes->chip_data;

    if (!serdes_desc)
        return -RT_ERROR;

    serdes_init_seq = &serdes_desc->serdes_init_seq;
    if (!serdes_init_seq->reg_config)
    {
        SERDES_DBG_MFD("serdes %s init seq is null!\n", serdes->dev_name);
        return RT_EOK;
    }

    for (i = 0; i < serdes_init_seq->reg_config_cnt; i++)
    {
        if (num >= RT_I2C_ERROR_TIMES)
            return -RT_ERROR;

        if (serdes_init_seq->reg_config[i].reg == 0xffff)
        {
            SERDES_DBG_MFD("serdes %s delay %d ms\n", serdes->dev_name,
                           serdes_init_seq->reg_config[i].def);

            rt_thread_mdelay(serdes_init_seq->reg_config[i].def);
            continue;
        }

        ret = serdes_reg_write(serdes, serdes_init_seq->reg_config[i].reg,
                               serdes_init_seq->reg_config[i].def);

        if (ret != RT_EOK)
        {
            rt_kprintf("%s write reg %04x fali, ret=%d, again now\n", serdes->dev_name,
                       serdes_init_seq->reg_config[i].reg, ret);
            ret = serdes_reg_write(serdes, serdes_init_seq->reg_config[i].reg,
                                   serdes_init_seq->reg_config[i].def);
            if (ret != RT_EOK)
            {
                num++;
                rt_kprintf("%s write reg %04x fali\n", serdes->dev_name,
                           serdes_init_seq->reg_config[i].reg);
                continue;
            }
        }

        serdes_reg_read(serdes, serdes_init_seq->reg_config[i].reg, &def);
        if ((def != serdes_init_seq->reg_config[i].def) || (ret < 0))
        {
            /* if read value != write value then write again */
            rt_kprintf("%s read %04x %04x != %04x\n", serdes->dev_name,
                       serdes_init_seq->reg_config[i].reg,
                       def, serdes_init_seq->reg_config[i].def);
            serdes_reg_write(serdes, serdes_init_seq->reg_config[i].reg,
                             serdes_init_seq->reg_config[i].def);
        }
    }

    if (chip_data && chip_data->iomux_ops && chip_data->iomux_ops->set_mux)
    {
        ret = chip_data->iomux_ops->set_mux(serdes);
        if (ret != RT_EOK)
        {
            rt_kprintf("serdes %s failed to set iomux\n", serdes->dev_name);
            return -RT_ERROR;
        }
    }

    if (chip_data && chip_data->serdes_id == MAXIM_ID_MAX96752)
    {
        ret = serdes_reg_write(serdes, 0x10, 0x21);
        if (ret != RT_EOK)
            rt_kprintf("%s reset oneshot fali, ret=%d\n", serdes->dev_name, ret);
        else
            rt_kprintf("%s reset oneshot\n", serdes->dev_name);
        rt_thread_mdelay(20);
    }

    SERDES_DBG_MFD("serdes %s sequence init complete!\n", serdes->dev_name);
    return RT_EOK;
}

int serdes_i2c_set_iomux(struct rt_serdes *serdes)
{
    int ret;
    rt_uint8_t i, num = 0;
    const struct rt_serdes_config *serdes_init_iomux;
    const struct serdes_desc *serdes_desc = serdes->serdes_desc;

    if (!serdes_desc)
        return -RT_ERROR;

    serdes_init_iomux = &serdes_desc->serdes_init_iomux;
    if (!serdes_init_iomux->reg_config)
    {
        SERDES_DBG_MFD("serdes %s init iomux is null!\n", serdes->dev_name);
        return RT_EOK;
    }

    for (i = 0; i < serdes_init_iomux->reg_config_cnt; i++)
    {
        if (num >= RT_I2C_ERROR_TIMES)
            return -RT_ERROR;

        if (serdes_init_iomux->reg_config[i].reg == 0xffff)
        {
            SERDES_DBG_MFD("serdes %s delay %d ms\n", serdes->dev_name,
                           serdes_init_iomux->reg_config[i].def);

            rt_thread_mdelay(serdes_init_iomux->reg_config[i].def);
            continue;
        }

        ret = serdes_set_bits(serdes, serdes_init_iomux->reg_config[i].reg,
                              serdes_init_iomux->reg_config[i].mask,
                              serdes_init_iomux->reg_config[i].def);
        if (ret != RT_EOK)
        {
            num++;
            rt_kprintf("%s serdes_set_bits Reg%04x fali, ret=%d\n", serdes->dev_name,
                       serdes_init_iomux->reg_config[i].reg, ret);
            continue;
        }
    }

    SERDES_DBG_MFD("serdes %s iomux complete!\n", serdes->dev_name);
    return RT_EOK;
}

static rt_err_t rt_serdes_init(rt_device_t dev)
{
    int ret;
    struct rt_serdes *serdes;

    if (!dev)
    {
        rt_kprintf("%s: serdes dev is NULL\n", __func__);
        return -RT_ERROR;
    }

    serdes = rt_container_of(dev, struct rt_serdes, parent);

    ret = serdes_i2c_set_sequence(serdes);
    if (ret != RT_EOK)
    {
        rt_kprintf("serdes %s failed to set sequence\n", serdes->dev_name);
        return -RT_ERROR;
    }

    return RT_EOK;
}

static rt_err_t rt_serdes_control(rt_device_t dev, int cmd, void *args)
{
    int ret = 0;
    rt_bool_t state;
    struct rt_serdes *serdes;

    if (!dev)
    {
        rt_kprintf("%s: serdes dev is NULL\n", __func__);
        return -RT_ERROR;
    }

    serdes = rt_container_of(dev, struct rt_serdes, parent);

    switch (cmd)
    {
    case RT_SERDES_PWR_CONTROL:
        state = *(rt_bool_t *)args;
        ret = rt_serdes_enable_control(serdes, state);
        break;
    case RT_SERDES_RST_CONTROL:
        state = *(rt_bool_t *)args;
        ret = rt_serdes_reset_control(serdes, state);
        break;
    case RT_SERDES_DETECT:
        if (serdes->chip_data->bridge_ops)
        {
            ret = serdes->chip_data->bridge_ops->detect(serdes, SER_LINKA);
        }
        break;
    default:
        return -RT_ERROR;
    }

    return ret;
}

#ifdef RT_USING_DEVICE_OPS
const static struct rt_device_ops rt_serdes_ops =
{
    rt_serdes_init,
    RT_NULL,
    RT_NULL,
    RT_NULL,
    RT_NULL,
    rt_serdes_control
};
#endif

/*
 * serdes register
 */
static int rt_hw_serdes_register(struct rt_serdes *serdes,
                                 const char              *name,
                                 rt_uint32_t              flag,
                                 void                    *data)
{
    rt_int8_t result;
    rt_device_t device;
    RT_ASSERT(serdes != RT_NULL);

    device = &serdes->parent;

#ifdef RT_USING_DEVICE_OPS
    device->ops         = &rt_serdes_ops;
#else
    device->init        = rt_serdes_init;
    device->open        = RT_NULL;
    device->close       = RT_NULL;
    device->read        = RT_NULL;
    device->write       = RT_NULL;
    device->control     = rt_serdes_control;
#endif
    device->type        = RT_Device_Class_I2CBUS;
    device->rx_indicate = RT_NULL;
    device->tx_complete = RT_NULL;
    device->user_data   = data;

    result = rt_device_register(device, name, flag);

    if (result != RT_EOK)
    {
        rt_kprintf("serdes register err code: %d", result);
        return result;
    }

    SERDES_DBG_MFD("serdes %s registered\n", name);

    return RT_EOK;
}

rt_err_t rt_serdes_device_init(struct rt_serdes *serdes)
{
    rt_int8_t ret;
    struct rt_i2c_client *serdes_client;
    const struct serdes_desc *serdes_desc = serdes->serdes_desc;

    if (!serdes || !serdes_desc)
        return -RT_ERROR;

    serdes_client = (struct rt_i2c_client *)rt_calloc(1, sizeof(struct rt_i2c_client));
    if (!serdes_client)
    {
        rt_kprintf("%s: serdes_cient failed to apply for memory\n", __func__);
        return -RT_ERROR;
    }

    serdes_client->client_addr = serdes_desc->i2c_addr;
    serdes_client->bus = (struct rt_i2c_bus_device *)rt_device_find(serdes_desc->i2c_bus);
    if (!serdes_client->bus)
    {
        rt_kprintf("%s: unable to find %s\n", __func__, serdes_desc->i2c_bus);
        rt_free(serdes_client);
        return -RT_ERROR;
    }

    ret = rt_hw_serdes_register(serdes, serdes->dev_name, RT_DEVICE_FLAG_RDWR, RT_NULL);
    if (ret)
    {
        rt_kprintf("failed to register serdes %s\n", serdes->dev_name);
        rt_free(serdes_client);
        return -RT_ERROR;
    }

    serdes->serdes_client = serdes_client;

    return RT_EOK;
}