/**
  * Copyright (c) 2025 Rockchip Electronics Co., Ltd
  *
  * SPDX-License-Identifier: Apache-2.0
  */

#ifndef ZEPHYR_INCLUDE_LOGGING_H_
#define ZEPHYR_INCLUDE_LOGGING_H_

#include <zephyr/kernel.h>


#define BT_DEBUG_LOG_DBG                                4
#define BT_DEBUG_LOG_INF                                3
#define BT_DEBUG_LOG_WRN                                2
#define BT_DEBUG_LOG_ERR                                1

#define CONFIG_BT_H4_LOG_LEVEL                          BT_DEBUG_LOG_INF
#define CONFIG_BT_HCI_CORE_LOG_LEVEL                    BT_DEBUG_LOG_INF
#define CONFIG_BT_CONN_LOG_LEVEL                        BT_DEBUG_LOG_INF

#define CONFIG_BT_ATT_LOG_LEVEL                         BT_DEBUG_LOG_DBG
#define CONFIG_BT_GATT_LOG_LEVEL                        BT_DEBUG_LOG_DBG
#define CONFIG_BT_CRYPTO_LOG_LEVEL                      BT_DEBUG_LOG_INF
#define CONFIG_BT_EAD_LOG_LEVEL                         BT_DEBUG_LOG_INF
#define CONFIG_BT_KEYS_LOG_LEVEL                        BT_DEBUG_LOG_INF
#define CONFIG_BT_RPA_LOG_LEVEL                         BT_DEBUG_LOG_INF
#define CONFIG_BT_RFCOMM_LOG_LEVEL                      BT_DEBUG_LOG_INF
#define CONFIG_BT_L2CAP_LOG_LEVEL                       BT_DEBUG_LOG_DBG
#define CONFIG_BT_SDP_LOG_LEVEL                         BT_DEBUG_LOG_DBG
#define CONFIG_BT_SMP_LOG_LEVEL                         BT_DEBUG_LOG_DBG
#define CONFIG_BT_SETTINGS_LOG_LEVEL                    BT_DEBUG_LOG_INF

#define CONFIG_BT_A2DP_LOG_LEVEL                        BT_DEBUG_LOG_DBG
#define CONFIG_BT_AVCTP_LOG_LEVEL                       BT_DEBUG_LOG_DBG
#define CONFIG_BT_AVDTP_LOG_LEVEL                       BT_DEBUG_LOG_DBG
#define CONFIG_BT_AVRCP_LOG_LEVEL                       BT_DEBUG_LOG_DBG
#define CONFIG_BT_HFP_AG_LOG_LEVEL                      BT_DEBUG_LOG_DBG
#define CONFIG_BT_HFP_HF_LOG_LEVEL                      BT_DEBUG_LOG_DBG

#define CONFIG_BT_AICS_LOG_LEVEL                        BT_DEBUG_LOG_DBG
#define CONFIG_BT_AICS_CLIENT_LOG_LEVEL                 BT_DEBUG_LOG_DBG
#define CONFIG_BT_ASCS_LOG_LEVEL                        BT_DEBUG_LOG_DBG
#define CONFIG_BT_AUDIO_LOG_LEVEL                       BT_DEBUG_LOG_DBG
#define CONFIG_BT_AUDIO_CODEC_LOG_LEVEL                 BT_DEBUG_LOG_DBG
#define CONFIG_BT_BAP_BASE_LOG_LEVEL                    BT_DEBUG_LOG_DBG
#define CONFIG_BT_BAP_BROADCAST_ASSISTANT_LOG_LEVEL     BT_DEBUG_LOG_DBG
#define CONFIG_BT_BAP_BROADCAST_SINK_LOG_LEVEL          BT_DEBUG_LOG_DBG
#define CONFIG_BT_BAP_BROADCAST_SOURCE_LOG_LEVEL        BT_DEBUG_LOG_DBG
#define CONFIG_BT_BAP_ISO_LOG_LEVEL                     BT_DEBUG_LOG_DBG
#define CONFIG_BT_BAP_SCAN_DELEGATOR_LOG_LEVEL          BT_DEBUG_LOG_DBG
#define CONFIG_BT_BAP_STREAM_LOG_LEVEL                  BT_DEBUG_LOG_DBG
#define CONFIG_BT_BAP_UNICAST_CLIENT_LOG_LEVEL          BT_DEBUG_LOG_DBG
#define CONFIG_BT_BAP_UNICAST_SERVER_LOG_LEVEL          BT_DEBUG_LOG_DBG
#define CONFIG_BT_CAP_ACCEPTOR_LOG_LEVEL                BT_DEBUG_LOG_DBG
#define CONFIG_BT_CAP_COMMANDER_LOG_LEVEL               BT_DEBUG_LOG_DBG
#define CONFIG_BT_CAP_COMMON_LOG_LEVEL                  BT_DEBUG_LOG_DBG
#define CONFIG_BT_CAP_INITIATOR_LOG_LEVEL               BT_DEBUG_LOG_DBG
#define CONFIG_BT_CAP_STREAM_LOG_LEVEL                  BT_DEBUG_LOG_DBG
#define CONFIG_BT_CSIP_SET_COORDINATOR_LOG_LEVEL        BT_DEBUG_LOG_DBG
#define CONFIG_BT_CSIP_SET_MEMBER_LOG_LEVEL             BT_DEBUG_LOG_DBG
#define CONFIG_BT_CSIP_SET_MEMBER_CRYPTO_LOG_LEVEL      BT_DEBUG_LOG_DBG
#define CONFIG_BT_HAS_LOG_LEVEL                         BT_DEBUG_LOG_DBG
#define CONFIG_BT_HAS_CLIENT_LOG_LEVEL                  BT_DEBUG_LOG_DBG
#define CONFIG_BT_ISO_LOG_LEVEL                         BT_DEBUG_LOG_DBG
#define CONFIG_BT_MICP_MIC_CTLR_LOG_LEVEL               BT_DEBUG_LOG_DBG
#define CONFIG_BT_MICP_MIC_DEV_LOG_LEVEL                BT_DEBUG_LOG_DBG
#define CONFIG_BT_PACS_LOG_LEVEL                        BT_DEBUG_LOG_DBG
#define CONFIG_BT_SERVICE_LOG_LEVEL                     BT_DEBUG_LOG_DBG
#define CONFIG_BT_TMAP_LOG_LEVEL                        BT_DEBUG_LOG_DBG
#define CONFIG_BT_VOCS_LOG_LEVEL                        BT_DEBUG_LOG_DBG
#define CONFIG_BT_VOCS_CLIENT_LOG_LEVEL                 BT_DEBUG_LOG_DBG
#define CONFIG_BT_VCP_VOL_CTLR_LOG_LEVEL                BT_DEBUG_LOG_DBG
#define CONFIG_BT_VCP_VOL_REND_LOG_LEVEL                BT_DEBUG_LOG_DBG
#define CONFIG_BT_IAS_LOG_LEVEL                         BT_DEBUG_LOG_DBG
#define CONFIG_BT_IAS_CLIENT_LOG_LEVEL                  BT_DEBUG_LOG_DBG

#define CONFIG_BT_MESH_LOG_LEVEL                        BT_DEBUG_LOG_DBG
#define CONFIG_BT_MESH_ADV_LOG_LEVEL                    BT_DEBUG_LOG_INF
#define CONFIG_BT_MESH_ACCESS_LOG_LEVEL                 BT_DEBUG_LOG_DBG
#define CONFIG_BT_MESH_BEACON_LOG_LEVEL                 BT_DEBUG_LOG_DBG
#define CONFIG_BT_MESH_CDB_LOG_LEVEL                    BT_DEBUG_LOG_DBG
#define CONFIG_BT_MESH_CFG_LOG_LEVEL                    BT_DEBUG_LOG_DBG
#define CONFIG_BT_MESH_CRYPTO_LOG_LEVEL                 BT_DEBUG_LOG_DBG
#define CONFIG_BT_MESH_FRIEND_LOG_LEVEL                 BT_DEBUG_LOG_DBG
#define CONFIG_BT_MESH_KEYS_LOG_LEVEL                   BT_DEBUG_LOG_DBG
#define CONFIG_BT_MESH_MODEL_LOG_LEVEL                  BT_DEBUG_LOG_DBG
#define CONFIG_BT_MESH_NET_LOG_LEVEL                    BT_DEBUG_LOG_DBG
#define CONFIG_BT_MESH_PROXY_LOG_LEVEL                  BT_DEBUG_LOG_DBG
#define CONFIG_BT_MESH_PROV_LOG_LEVEL                   BT_DEBUG_LOG_DBG
#define CONFIG_BT_MESH_PROVISIONEE_LOG_LEVEL            BT_DEBUG_LOG_DBG
#define CONFIG_BT_MESH_PROVISIONER_LOG_LEVEL            BT_DEBUG_LOG_DBG
#define CONFIG_BT_MESH_RPL_LOG_LEVEL                    BT_DEBUG_LOG_DBG
#define CONFIG_BT_MESH_TRANS_LOG_LEVEL                  BT_DEBUG_LOG_DBG
#define CONFIG_BT_MESH_BRG_LOG_LEVEL                    BT_DEBUG_LOG_DBG
#define CONFIG_BT_MESH_DFU_LOG_LEVEL                    BT_DEBUG_LOG_DBG
#define CONFIG_BT_MESH_LOW_POWER_LOG_LEVEL              BT_DEBUG_LOG_DBG
#define CONFIG_BT_MESH_SETTINGS_LOG_LEVEL               BT_DEBUG_LOG_INF

#define CONFIG_BT_MONITOR_LOG_LEVEL                     BT_DEBUG_LOG_INF
#define CONFIG_BT_LOG_LEVEL                             BT_DEBUG_LOG_ERR
#define CONFIG_NET_BUF_LOG_LEVEL                        BT_DEBUG_LOG_ERR
#define CONFIG_NET_BUF_SIMPLE_LOG_LEVEL                 BT_DEBUG_LOG_ERR
#define CONFIG_BT_UTILS_LOG_LEVEL                       BT_DEBUG_LOG_ERR

#define CONFIG_BTTESTER_LOG_LEVEL                       BT_DEBUG_LOG_DBG

#define CONFIG_MCTL_LOG_LEVEL                           BT_DEBUG_LOG_DBG
#define CONFIG_BT_MCC_LOG_LEVEL                         BT_DEBUG_LOG_DBG
#define CONFIG_BT_MCS_LOG_LEVEL                         BT_DEBUG_LOG_DBG
#define CONFIG_BT_MPL_LOG_LEVEL                         BT_DEBUG_LOG_DBG
#define CONFIG_BT_OTS_LOG_LEVEL                         BT_DEBUG_LOG_DBG
#define CONFIG_BT_OTS_CLIENT_LOG_LEVEL                  BT_DEBUG_LOG_DBG
#define CONFIG_BT_TBS_LOG_LEVEL                         BT_DEBUG_LOG_DBG
#define CONFIG_BT_TBS_CLIENT_LOG_LEVEL                  BT_DEBUG_LOG_DBG
#define CONFIG_BT_PBP_LOG_LEVEL                         BT_DEBUG_LOG_DBG

#define DEFINE_ONE_ARG(module)                          \
    static char module_name[] = #module;                \
    static uint8_t module_log_level = LOG_LEVEL;

#define DEFINE_TWO_ARGS(module, lvl)                    \
    static char module_name[] = #module;                \
    static uint8_t module_log_level = lvl;

#define GET_MACRO(_1, _2, NAME, ...)                    NAME

#define LOG_MODULE_REGISTER(...)                        \
    GET_MACRO(__VA_ARGS__, DEFINE_TWO_ARGS, DEFINE_ONE_ARG)(__VA_ARGS__)

#define LOG_MODULE_DECLARE                              LOG_MODULE_REGISTER


#define BT_LOG_OUT(head, fmt, ...)                                      \
    do                                                                  \
    {                                                                   \
        os_out("[%s][%d][%s] ", head, os_get_tick(), module_name);      \
        os_out(fmt, ##__VA_ARGS__);                                     \
        os_out("\n");                                                   \
    } while (0);

extern uint8_t bt_log_enable;
extern uint8_t bt_log_all;

#define LOG_DBG(fmt, ...)                                               \
    {                                                                   \
        if (((bt_log_enable) && (module_log_level >= BT_DEBUG_LOG_DBG))\
            || (bt_log_all))                                            \
            BT_LOG_OUT("DBG", fmt, ##__VA_ARGS__)                       \
    }

#define LOG_INF(fmt, ...)                                               \
    {                                                                   \
        if (((bt_log_enable) && (module_log_level >= BT_DEBUG_LOG_INF))\
            || (bt_log_all))                                            \
            BT_LOG_OUT("INF", fmt, ##__VA_ARGS__)                       \
    }

#define LOG_WRN(fmt, ...)                                               \
    {                                                                   \
        if (((bt_log_enable) && (module_log_level >= BT_DEBUG_LOG_WRN))\
            || (bt_log_all))                                            \
            BT_LOG_OUT("WRN", fmt, ##__VA_ARGS__)                       \
    }

#define LOG_ERR(fmt, ...)                                               \
    {                                                                   \
        if (((bt_log_enable) && (module_log_level >= BT_DEBUG_LOG_ERR))\
            || (bt_log_all))                                            \
            BT_LOG_OUT("ERR", fmt, ##__VA_ARGS__)                       \
    }


#define printk(fmt, ...)                                                \
    do                                                                  \
    {                                                                   \
        os_out("[%s][%d][%s] ", "DBG", os_get_tick(), "bt_app");        \
        os_out(fmt, ##__VA_ARGS__);                                     \
    } while (0);

#define LOG_HEXDUMP_DBG(_data, _length, _str)       \
    {                                               \
        os_out("%s ", _str);                        \
        uint32_t log_len = _length;                 \
        char *p = (char *)(_data);                  \
        while (log_len-- != 0)                      \
        {                                           \
            os_out("%02x ", *p++);                  \
        }                                           \
        os_out("\n");                               \
    }

#endif
