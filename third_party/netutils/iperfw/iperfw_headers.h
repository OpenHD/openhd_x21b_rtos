/*-------------------------------------------------------
 * iperfw testing network bandwidth rate performance tool
 * ----------------------------------------------------*/

#ifndef IPERFW_HEADERS_H
#define IPERFW_HEADERS_H

/* RTT headers */
#include <string.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <rtthread.h>
#include <rtdevice.h>
#include <fcntl.h>
#include <sys/socket.h>
#include <sys/select.h>
#include <netdev.h>
#include <errno.h>

///////////////
#define IPERFW_VERSION "1.2.0"  // Version of the iperfw
#define IPERFW_DEBUG           0  // Debug mode (1 for enabled, 0 for disabled)

//////////////
typedef struct
{
    char *name;  /**< Name of the command */
    char *val;   /**< Value of the command */
} IPERFW_CMD;

typedef enum
{
    Mode_UNKNOWN = 0,          /**< Unknown mode */
    CMD_WAIT_S_C,              /**< Switch between server and client modes */
    CMD_HELP,                  /**< Display help information (-h) */
    CMD_VERSION,               /**< Display version information (-v) */
    CMD_STOP,                  /**< Stop the current operation (-stop) */
    CMD_ERROR,                 /**< Command error (missing option) */
    UDP_Server,                /**< UDP server mode (-u -s) */
    UDP_Client,                /**< UDP client mode (-u -c) */
    TCP_Server,                /**< TCP server mode (-s) */
    TCP_Client,                /**< TCP client mode (-c) */
} IPERFW_MODE;

typedef struct
{
    rt_bool_t title_printed;               /**< Indicates if the title has been printed */
    char transfer_data_unit[3];             /**< Unit for transfer data reports */
    char bandwidth_rate_unit[8];            /**< Unit for bandwidth rate reports */
    rt_uint32_t data_unit_conversion;     /**< Factor for converting data units */
    rt_uint32_t rate_unit_conversion;     /**< Factor for converting rate units */
    rt_uint32_t cnt_ivt;                   /**< Count of intervals */
    rt_uint32_t cnt_tx_rx_pass;            /**< Count of send/recv data from txrx queue*/
    rt_uint32_t cnt_tx_rx_lost;            /**< Count of send/recv fail from txrx queue */
    rt_uint32_t tx_rx_len;                 /**< Length of each data send/recv */
    rt_uint64_t total_data;                /**< Total amount of data send/recv */
    rt_uint32_t udp_last_id;               /**< global udp server recv current pkg id*/
    rt_uint32_t udp_expected_id;           /**< global udp server expexted next pkg id*/
    rt_uint32_t last_sec_expected;         /**< last sec udp server expexted pkg cnt*/
    rt_uint32_t last_sec_pass;             /**< last sec udp server pass pkg cnt*/
} IPERFW_TRAFFIC_SUM_STAT;

/////////////////////////////////////
/* Iperfw Traffic Configuration */
/////////////////////////////////////
struct iperfw_traffic_config
{
    rt_uint16_t report_interval;          /**< Interval for reporting (in milliseconds) */
    rt_uint16_t port;                     /**< Port number (5001-65534) */
    rt_uint32_t bandwidth;                /**< Bandwidth limit (in bits) */
    rt_uint32_t thread_duration;          /**< Duration of the thread (in milliseconds) */
    rt_uint32_t tcp_window_size;          /**< TCP window size */
    ip_addr_t remote_ip;                  /**< Remote IP address (IPv4) */
    ip_addr_t host_ip;                    /**< Local Host IP address (IPv4) */
    IPERFW_MODE iperfw_running_mode;        /**< Current running mode of iperf */
    IPERFW_TRAFFIC_SUM_STAT data_rate_stat; /**< Statistics for data rates */
};

/////////////////////////////////////
/* Thread Settings */
/////////////////////////////////////
struct thread_settings
{
    IPERFW_MODE cmd_mode;                  /**< Command mode */
    IPERFW_CMD cmd_thread_duration;        /**< Thread duration (-t) */
    IPERFW_CMD cmd_report_interval;        /**< Report interval (-i) */
    IPERFW_CMD cmd_bandwidth;              /**< Bandwidth limit (-b) */
    IPERFW_CMD cmd_remote_ip;              /**< Remote IP address (-c) */
    IPERFW_CMD cmd_tcp_window_size;        /**< TCP window size (-w) */
    IPERFW_CMD cmd_port;                   /**< Port number (-p) */
    IPERFW_CMD cmd_bind_host_ip;           /**< Specify bind dev address (-B) */
    struct iperfw_traffic_config traff_cfg;/**< Iperfw traffic configuration */
};

#endif // HEADERS_H

