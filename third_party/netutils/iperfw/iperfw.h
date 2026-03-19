/*-------------------------------------------------------
 * iperfw testing network bandwidth rate performance tool.
 * ----------------------------------------------------*/

#ifndef IPERFW_H
#define IPERFW_H

#include "iperfw_headers.h"

/*
 * CONSTANT DEFINES
 ------------------------------------------------------ */
// Iperfw thread size
#define IPERFW_THREAD_STACK_SIZE 4096

// Socket opt
#define IPERFW_SOC_OPT_TIMEOUT                  2      //unit second
#define IPERFW_SOC_OPT_ACC_CNT                  10     //accept cnt

// Bandwidth conversion units
#define IPERFW_KILO_TO_UNIT               1000           // 1000-based kilo
#define IPERFW_KIBI_TO_UNIT               1024           // 1024-based kibi
#define IPERFW_MEGA_TO_UNIT               (1000 * 1000)  // 1000-based mega
#define IPERFW_MEBI_TO_UNIT               (1024 * 1024)  // 1024-based mebi

// Default buffer length (1470 bytes UDP payload for IPv4)
#define IPERFW_UDP_HEADER_LEN             12            // reserve udp pkg header
#define IPERFW_DEFAULT_BUF_LEN            1470
// Default port for iperf
#define IPERFW_PORT                       5001
// Default buffer size
#define IPERFW_BUFSZ                      (4*IPERFW_KIBI_TO_UNIT)
// Default report interval in milliseconds
#define IPERFW_REPORT_INTER               1000
// Default program running time in milliseconds
#define IPERFW_DURATION                   10000
// Convert bytes to bits
#define IPERFW_PENDING_BUF(x)             (((x) < 8) ? 1 : (x) / 8)
// Check if parameter is valid
#define IPERFW_RIGHT_PARA(x)              ((x) < argc && argv[x][0] != '-' && *argv[x] != '\0')
// Return the maximum of two values
#define IPERFW_MAX(x, y)                  (((x) > (y)) ? (x) : (y))
// Return the minimum of two values
#define IPERFW_MIN(x, y)                  (((x) < (y)) ? (x) : (y))
// iperf lock
#define IPERFW_LOCK(mtx)   rt_mutex_take(mtx, RT_WAITING_FOREVER)
#define IPERFW_UNLOCK(mtx) rt_mutex_release(mtx)

/*
 * VARIABLE DEFINITION
 ------------------------------------------------------ */

/*
 * ENUMERATION DEFINITIONS
 ------------------------------------------------------ */

/*
 * STRUCTURE DEFINITIONS
 ------------------------------------------------------ */
typedef struct __attribute__((packed))
{
    uint32_t id;
    uint32_t tv_sec;
    uint32_t tv_usec;
} iperfw_udp_hdr_t;

// multi-iperfw active client repeated startup protection
typedef struct iperfw_client_key {
    ip_addr_t remote_ip;
    ip_addr_t host_ip;
    rt_uint16_t port;
    IPERFW_MODE mode;
} iperfw_client_key_t;

typedef struct iperfw_clients_conf {
  struct iperfw_clients_conf *next;
  iperfw_client_key_t client;
} iperfw_clients_conf_t;

/*
 * VARIABLE DECLARATION
 ------------------------------------------------------ */
 // multi-iperfw client lock
extern rt_mutex_t g_iperfw_client_mutex;
 // multi-thread iperfw running mode
 extern IPERFW_MODE g_iperfw_running_mode;         /**< Global running mode for iperf */
 extern rt_mutex_t g_iperfw_running_mode_mutex;   /**< Mutex for protecting access to g_running_mode */
 extern rt_int32_t g_iperfw_thread_count;        /**< Global thread count for managing active threads */

 /*
 * FUNCTIONS DECLARATION
 ------------------------------------------------------ */
/**
 * Initialize iperf environment settings.
 *
 * @param mSettings Pointer to Thread_Settings structure.
 */
void iperfw_env_init(struct thread_settings *mSettings);

/**
 * Copy iperf traffic configuration from one structure to another.
 *
 * @param from Source iperf_traffic_config structure.
 * @param to Destination iperf_traffic_config structure.
 */
void iperfw_settings_copy(struct iperfw_traffic_config *from, struct iperfw_traffic_config *to);

/**
 * Free dynamically allocated memory in Thread_Settings structure.
 *
 * @param settings Pointer to Thread_Settings structure.
 */
void iperfw_settings_free(struct thread_settings *mSettings);

/**
 * Parse iperf command-line parameters.
 *
 * @param argc Number of command-line arguments.
 * @param argv Array of command-line arguments.
 * @param mSettings Pointer to Thread_Settings structure.
 * @return IPERFW_MODE indicating the parsed command mode.
 */
IPERFW_MODE iperfw_parse_cmd(int argc, char **argv, struct thread_settings *mSettings);

/**
 * Iperf UDP client thread function.
 *
 * @param thread_param Thread parameter (iperf configuration).
 */
void iperfw_udp_client(void *thread_param);

/**
 * Iperf UDP server thread function.
 *
 * @param thread_param Thread parameter (iperf configuration).
 */
void iperfw_udp_server(void *thread_param);

/**
 * Iperf TCP client thread function.
 *
 * @param thread_param Thread parameter (iperf configuration).
 */
void iperfw_tcp_client(void *thread_param);

/**
 * Iperf TCP server thread function.
 *
 * @param thread_param Thread parameter (iperf configuration).
 */
void iperfw_tcp_server(void *thread_param);

/**
 * Display iperf usage information.
 */
void iperfw_usage(void);

/**
 * Convert bandwidth input and output numbers.
 *
 * @param inString Input string to convert.
 * @return Converted number.
 */
rt_uint32_t iperfw_byte_atoi(const char *option_name, const char *inString);

#endif // IPERFW_H

