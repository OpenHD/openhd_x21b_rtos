/*
 * Copyright (c) 2015-2016 Intel Corporation
 *
 * SPDX-License-Identifier: Apache-2.0
 */
#ifndef BLUETOOTH_HCI_DRIVER_H_
#define BLUETOOTH_HCI_DRIVER_H_

/**
 * @brief HCI drivers
 * @defgroup bt_hci_driver HCI drivers
 * @ingroup bluetooth
 * @{
 */

#include <stdbool.h>
#include <zephyr/net_buf.h>
#include <zephyr/bluetooth/buf.h>
#include <zephyr/bluetooth/hci_vs.h>

#define DT_HAS_CHOSEN(X)                1
#define DT_CHOSEN(a)
#define DEVICE_DT_GET(a)                NULL
#define BT_DT_HCI_BUS_GET(a)
#define BT_DT_HCI_NAME_GET(a)
#define BT_DT_HCI_QUIRKS_GET(a)         0

enum {
	/* The host should never send HCI_Reset */
	BT_HCI_QUIRK_NO_RESET = BIT(0),
	/* The controller does not auto-initiate a DLE procedure when the
	 * initial connection data length parameters are not equal to the
	 * default data length parameters. Therefore the host should initiate
	 * the DLE procedure after connection establishment. */
	BT_HCI_QUIRK_NO_AUTO_DLE = BIT(1),
};

struct bt_hci_setup_params {
	/** The public identity address to give to the controller. This field is used when the
	 *  driver selects @kconfig{CONFIG_BT_HCI_SET_PUBLIC_ADDR} to indicate that it supports
	 *  setting the controller's public address.
	 */
	bt_addr_t public_addr;
};

bool device_is_ready(const struct bt_device *dev);
int bt_hci_open(const struct bt_device *dev, int (*rx_hci_proc)(const struct bt_device *dev, struct net_buf *buf));
int bt_hci_setup(const struct bt_device *dev, const struct bt_hci_setup_params *params);
int bt_hci_send(const struct bt_device *dev, struct net_buf *buf);
int bt_hci_close(const struct bt_device *dev);

#endif /* BLUETOOTH_HCI_DRIVER_H_ */
