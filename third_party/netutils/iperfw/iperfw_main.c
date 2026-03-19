/*----------------------------------------------------
 * iperfw testing network bandwidth rate performance tool
 *
 * Change Logs:
 *
 * Date           Author       Notes
 * 2024-11-11     bo.zhang     version1.1.0: throughput testing function development and implementation
 * 2025-01-15     bo.zhang     version1.1.1: The board V21 gmac rate test meets 100mbits bandwidth
 * 2025-05-16     bo.zhang     version1.1.2: Support running multi-threading for iperf
 * 2025-06-17     bo.zhang     version1.1.3: Support running iperf with multiple network cards
 * 2025-09-04     bo.zhang     version1.2.0: changelog as follows:
 *                            -Fix the unit parsing and overflow checking in byte_atoi()
 *                            -Fix the issue of TCP statistics not being reset to zero
 *                            -Fix the problem of repeated release
 *                            -Optimize command-line parameter validation
 *                            -Support input without units (such as -b 1000000)
 * 2025-09-19     bo.zhang     version1.2.1: Fix the issue of TCP client repeate tasks by using the same IP and port.
 * ----------------------------------------------------*/

#include "iperfw.h"

int iperfw(int argc, char **argv) {
    // Check command-line arguments are valid
    if (argc == 1 || argv == NULL) {
        iperfw_usage();
        return -RT_EINVAL;
    }

    // Initialize global mutexes and conditions
    if (g_iperfw_running_mode_mutex == RT_NULL) {
        g_iperfw_running_mode_mutex = rt_mutex_create("iperfw_mutex", RT_IPC_FLAG_FIFO);
        if (g_iperfw_running_mode_mutex == RT_NULL) {
            rt_kprintf("[iperfw] iperfw mutex create failed!\n");
            return -RT_ENOMEM;
        }
    }

    // Initialize iperfw clinet global mutexes
    if (g_iperfw_client_mutex == RT_NULL)
    {
        g_iperfw_client_mutex = rt_mutex_create("iperfw_client", RT_IPC_FLAG_FIFO);
        if (g_iperfw_client_mutex == RT_NULL)
        {
            rt_kprintf("[iperfw] client mutex create failed!\n");
            return -RT_ENOMEM;
        }
    }

    // Initialize settings to defaults
    struct thread_settings* iperfw_gSettings = rt_malloc(sizeof(struct thread_settings));
    if (iperfw_gSettings == RT_NULL) {
        rt_kprintf("[iperfw] iperfw gset allocation failed!\n");
        return -RT_ENOMEM;
    }

    // Parse command-line arguments
    iperfw_env_init(iperfw_gSettings);
    IPERFW_MODE mode = iperfw_parse_cmd(argc, argv, iperfw_gSettings);

    // Handle iperf command options
    switch (mode) {
        case CMD_VERSION:
            rt_kprintf("[iperfw] version %s\n", IPERFW_VERSION);
            break;

        case CMD_STOP:
            IPERFW_LOCK(g_iperfw_running_mode_mutex);
            g_iperfw_running_mode = (g_iperfw_thread_count > 0)? CMD_STOP : Mode_UNKNOWN;
            RT_DEBUG_LOG(IPERFW_DEBUG, ("iperfw_running_mode %d\n", g_iperfw_running_mode));
            IPERFW_UNLOCK(g_iperfw_running_mode_mutex);
            break;

        case CMD_HELP:
            iperfw_usage();
            break;

        case CMD_ERROR:
        case Mode_UNKNOWN:
            rt_kprintf("[iperfw] Please check usage with <iperfw -h>\n");
            break;

        default:
            break;
    }

    // Free memory if mode is handled and no further processing is needed
    if (mode == CMD_VERSION || mode == CMD_STOP || mode == CMD_HELP || mode == CMD_ERROR || mode == Mode_UNKNOWN) {
        iperfw_settings_free(iperfw_gSettings);
        rt_free(iperfw_gSettings);
        return -RT_ERROR;
    }

    // Allocate memory for iperfw configuration
    struct iperfw_traffic_config* iperfw_config = rt_malloc(sizeof(struct iperfw_traffic_config));
    if (iperfw_config == RT_NULL) {
        rt_kprintf("[iperfw] Configuration parameter memory allocation failed!\n");
        iperfw_settings_free(iperfw_gSettings);
        rt_free(iperfw_gSettings);
        return -RT_ERROR;
    }

    // Copy iperfw settings to configuration
    iperfw_settings_copy(&iperfw_gSettings->traff_cfg, iperfw_config);
    iperfw_settings_free(iperfw_gSettings);
    rt_free(iperfw_gSettings);

    // Create and start iperfw thread
    rt_thread_t tid = NULL;
    switch (mode) {
        case UDP_Client:
            tid = rt_thread_create("iperfw_udpc", iperfw_udp_client, iperfw_config, IPERFW_THREAD_STACK_SIZE, 20, 20);
            if (tid == RT_NULL) {
                rt_kprintf("[iperfw] Failed to create UDP client thread\n");
                rt_free(iperfw_config);
                return -RT_ERROR;
            }
            break;

        case UDP_Server:
            tid = rt_thread_create("iperfw_udps", iperfw_udp_server, iperfw_config, IPERFW_THREAD_STACK_SIZE, 20, 20);
            if (tid == RT_NULL) {
                rt_kprintf("[iperfw] Failed to create UDP server thread\n");
                rt_free(iperfw_config);
                return -RT_ERROR;
            }
            break;

        case TCP_Server:
            tid = rt_thread_create("iperfw_tcps", iperfw_tcp_server, iperfw_config, IPERFW_THREAD_STACK_SIZE, 20, 20);
            if (tid == RT_NULL) {
                rt_kprintf("[iperfw] Failed to create TCP server thread\n");
                rt_free(iperfw_config);
                return -RT_ERROR;
            }
            break;

        case TCP_Client: {
            tid = rt_thread_create("iperfw_tcpc", iperfw_tcp_client, iperfw_config, IPERFW_THREAD_STACK_SIZE, 20, 20);
            if (tid == RT_NULL) {
                rt_kprintf("[iperfw] Failed to create TCP client thread\n");
                rt_free(iperfw_config);
                return -RT_ERROR;
            }
            break;
        }

        default:
            rt_kprintf("[iperfw] Unknown operation. Please check usage with <iperfw -h>\n");
            rt_free(iperfw_config);
            return -RT_ERROR;
    }

    // Start the thread
    rt_thread_startup(tid);
    RT_DEBUG_LOG((IPERFW_DEBUG && tid), ("[iperfw] Thread name:%s Priority:%d mode:%d\n", tid->name, tid->current_priority, mode));

    return RT_EOK;
}

#ifdef RT_USING_FINSH
#include <finsh.h>
MSH_CMD_EXPORT_ALIAS(iperfw, iperfw, tcpip network performance testing tool);
#endif
