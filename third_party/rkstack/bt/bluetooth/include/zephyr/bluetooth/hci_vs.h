/* hci_vs.h - Bluetooth Host Control Interface Vendor Specific definitions */

/*
 * Copyright (c) Rockchip
 *
 * SPDX-License-Identifier: Apache-2.0
 */
#ifndef ZEPHYR_INCLUDE_BLUETOOTH_HCI_VS_H_
#define ZEPHYR_INCLUDE_BLUETOOTH_HCI_VS_H_

#include <stdint.h>

#include <zephyr/bluetooth/hci.h>

#ifdef __cplusplus
extern "C" {
#endif



#define BT_HCI_OP_VS_WRITE_BD_ADDR              0xFC80
struct bt_hci_cp_vs_write_bd_addr {
	bt_addr_t bdaddr;
} __packed;

struct bt_hci_vs_static_addr {
	bt_addr_t bdaddr;
	uint8_t      ir[16];
} __packed;



struct bt_hci_vs_cmd {
	uint16_t vendor_id;
	uint16_t opcode_base;
} __packed;


//This command is used for scenarios related to A2dp, add by zx in 20240826
#define BT_HCI_OP_VS_SET_LINK_PRIO               0xFC57
struct bt_hci_vs_set_link_prio {
    //Connection handle of the link
    uint16_t handle;
    // link Priority
    uint8_t link_prio;
} __packed;


//This command is used for enable LPM mode in controller, add by zx in 20250514
#define BT_HCI_OP_VS_WRITE_LPM_MODE               0xFC83
struct bt_hci_vs_write_lpm_mode {
    ///0(disable),1(UART, enable)
    uint8_t sleep_mode;
    /** Host Stack Idle Threshold in 300ms or 25ms
     *
     * In sleep mode 1, this is the number of firmware loops executed with no
     * activity before the Host wake line is deasserted. Activity includes HCI
     * traffic excluding certain sleep mode commands and the presence of SCO
     * connections if the "Allow Host Sleep During SCO" flag is not set to 1.
     * Each count of this parameter is roughly equivalent to 300ms or 25ms.*/
    uint8_t host_stack_idle_threshold;
    /** Host Controller Idle Threshold in 300ms or 25ms
     *
     * This is the number of firmware loops executed with no activity before the
     * HC is considered idle. Depending on the mode, HC may then attempt to sleep.
     * Activity includes HCI traffic excluding certain sleep mode commands and
     * the presence of ACL/SCO connections.*/
    uint8_t host_controller_idle_threshold;
    /// BT_WAKE_HOST Polarity - 0=Active Low, 1= Active High
    uint8_t bt_wake_host_polarity;
    /// HOST_WAKE_BT Polarity - 0=Active Low, 1= Active High
    uint8_t host_wake_bt_polarity;
    /* When this flag is set to 0, the host is not allowed to sleep while
     * an SCO is active. In sleep mode 1, the device will keep the host
     * wake line asserted while an SCO is active.
     * When this flag is set to 1, the host can sleep while an SCO is active.
     * This flag should only be set to 1 if SCO traffic is directed to the PCM
     * interface.*/
    uint8_t allow_host_sleep_during_sco;
    /**In Mode 0, always set byte 7 to 0. In sleep mode 1, device always
     * requires permission to sleep between scans / periodic inquiries regardless
     * of the setting of this byte. In sleep mode 1, if byte is set, device must
     * have "permission" to sleep during the low power modes of sniff, hold, and
     * park. If byte is not set, device can sleep without permission during these
     * modes. Permission to sleep in Mode 1 is obtained if the BT_WAKE signal is
     * not asserted. */
    uint8_t combine_sleep_mode_and_lpm;
    /**When set to 0, the device will not tristate its UART TX line before going to sleep.
     * When set to 1, the device will tristate its UART TX line before going to sleep.*/
    uint8_t enable_uart_txd_tri_state;
    ///reserved
    uint8_t sleep_guard_time;
    ///reserved
    uint8_t wakeup_guard_time;
    ///reserved
    uint8_t txd_config;
    ///pulsed_bt_wake_host
    uint8_t pulsed_bt_wake_host;
} __packed;


//The following definition of HCI commands are used for BT RF test, added by lihui, on 20250624

/* OpCode Group Fields */
#define BT_OGF_LINK_POLICY                      0x02
#define BT_OGF_TEST                             0x06

#define BT_HCI_OP_SET_EVENT_FILTER              BT_OP(BT_OGF_BASEBAND, 0x0005) /* 0x0c05 */
struct bt_hci_cp_set_event_filter {
	uint8_t filter_type;
    uint8_t filter_condition_type;
    uint8_t condition;
} __packed;

struct bt_hci_rp_set_event_filter {
	uint8_t  status;
} __packed;

//#define BT_HCI_OP_WRITE_SCAN_ENABLE             BT_OP(BT_OGF_BASEBAND, 0x001a) /* 0x0c1a */
//#define BT_BREDR_SCAN_DISABLED                  0x00
//#define BT_BREDR_SCAN_INQUIRY                   0x01
//#define BT_BREDR_SCAN_PAGE                      0x02
#define BT_BREDR_SCAN_INQUIRY_AND_PAGE          0x03


/* Bluetooth Testing Commands */
#define BT_HCI_OP_ENABLE_DUT_MODE               BT_OP(BT_OGF_TEST, 0x0003) /* 0x1803 */


//Added definition of HCI commands is end here, added by lihui, on 20250624



/* Events */

struct bt_hci_evt_vs {
	uint8_t  subevent;
} __packed;

#define BT_HCI_EVT_VS_FATAL_ERROR              0x02

#ifdef __cplusplus
}
#endif

#endif /* ZEPHYR_INCLUDE_BLUETOOTH_HCI_VS_H_ */
