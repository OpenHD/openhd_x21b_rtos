/*-------------------------------------------------------
 * iperfw testing network bandwidth rate performance tool
 * ----------------------------------------------------*/

#include "iperfw.h"

/*
 * CONSTANT DEFINES
 ------------------------------------------------------ */
// outbuf format
#define ReportSpace "%7s"
const char report_local[] =
    "[%s %1d] local %s port %d connected with ";
const char report_peer[] =
    "%s port %d\n";
const char report_bw_header[] =
    "[thd ID]   Interval" ReportSpace "Transfer" ReportSpace "Bandwidth" ReportSpace "    Pass/Fail\n";
const char report_bw_jitter_loss_header[] =
    "[thd ID]   Interval" ReportSpace "Transfer" ReportSpace "Bandwidth" ReportSpace "    Lost/Total Dgrams\n";
const char report_bw_format[] =
    "[%s %1d]   %3d sec" ReportSpace " %d %s" ReportSpace " %d %s" ReportSpace "  %d/%d\n";
const char report_bw_jitter_loss_format[] =
    "[%s %1d]   %3d sec" ReportSpace " %d %s" ReportSpace " %d %s" ReportSpace " %u/%u/(%u.%02u%%)\n";
const char report_sum_bw_format[] =
    "[%s %1d]   %1d-%d sec" ReportSpace "%u %s" ReportSpace "%u %s\n";

/*
 * VARIABLE DEFINITION
 ------------------------------------------------------ */
// multi-iperfw thread lock
IPERFW_MODE g_iperfw_running_mode = Mode_UNKNOWN;
rt_mutex_t g_iperfw_running_mode_mutex = RT_NULL;
rt_int32_t g_iperfw_thread_count = 0;
// multi-iperfw client lock
rt_mutex_t g_iperfw_client_mutex = RT_NULL;
iperfw_clients_conf_t *g_iperfw_active_client = RT_NULL;

/*
 * LOCAL FUNCTIONS DEFINITION
 ------------------------------------------------------ */

static void iperfw_print_report_header(const char *mode) {
    if(rt_strncmp(mode, "udps", 4) == 0){
        rt_kprintf(report_bw_jitter_loss_header, "", "", "");
    } else{
        rt_kprintf(report_bw_header, "", "", "");
    }
}

static void iperfw_print_report_summary(const char *mode,
                                            int sock,
                                            rt_uint32_t ivt_step,
                                            IPERFW_TRAFFIC_SUM_STAT *stat) {
    rt_kprintf(report_sum_bw_format, mode, sock, ivt_step,
               stat->cnt_ivt - ivt_step, "",
               (int)((stat->total_data * 1.0 / stat->data_unit_conversion) + 0.5),
               stat->transfer_data_unit, "",
               (int)(((stat->total_data * 8.0 / stat->rate_unit_conversion) / (stat->cnt_ivt - ivt_step)) + 0.5),
               stat->bandwidth_rate_unit, "");
}

static void iperfw_print_report_round(const char *mode, int sock, rt_uint32_t ivt_step, IPERFW_TRAFFIC_SUM_STAT *stat) {

    if(rt_strncmp(mode, "udps", 4) == 0){
        rt_uint32_t sec_expected = stat->udp_expected_id - stat->last_sec_expected;
        rt_uint32_t sec_pass     = stat->cnt_tx_rx_pass - stat->last_sec_pass;
        rt_uint32_t sec_lost = (sec_expected > sec_pass) ? (sec_expected - sec_pass) : 0;
        rt_uint32_t loss_percent_x100 = (sec_expected > 0) ? (rt_uint32_t)((rt_uint64_t)sec_lost * 10000 / sec_expected) : 0;
        stat->last_sec_expected = stat->udp_expected_id;
        stat->last_sec_pass     = stat->cnt_tx_rx_pass;
        rt_kprintf(report_bw_jitter_loss_format, mode, sock,
                   stat->cnt_ivt, "",
                   (int)((stat->tx_rx_len * 1.0 / stat->data_unit_conversion) + 0.5),
                   stat->transfer_data_unit, "",
                   (int)(((stat->tx_rx_len * 8.0 / stat->rate_unit_conversion) / ivt_step) + 0.5),
                   stat->bandwidth_rate_unit, "",
                   sec_lost, sec_expected,
                   loss_percent_x100 / 100, loss_percent_x100 % 100);
    } else{
        rt_kprintf(report_bw_format, mode, sock,
                   stat->cnt_ivt, "",
                   (int)((stat->tx_rx_len * 1.0 / stat->data_unit_conversion) + 0.5),
                   stat->transfer_data_unit, "",
                   (int)(((stat->tx_rx_len * 8.0 / stat->rate_unit_conversion) / ivt_step) + 0.5),
                   stat->bandwidth_rate_unit, "",
                   stat->cnt_tx_rx_pass,
                   stat->cnt_tx_rx_lost);
        stat->cnt_tx_rx_pass = 0;
    }
    stat->cnt_ivt += ivt_step;
    stat->total_data += stat->tx_rx_len;
    stat->tx_rx_len = 0;
    stat->cnt_tx_rx_lost = 0;
}

static void iperfw_init_data_rate_stat(IPERFW_TRAFFIC_SUM_STAT *stat) {
    stat->title_printed = RT_FALSE;
    stat->cnt_tx_rx_pass = 0;
    stat->cnt_tx_rx_lost = 0;
    stat->tx_rx_len = 0;
    stat->total_data = 0;
}


static void iperfw_cleanup_resources(int sock, struct iperfw_traffic_config *iperfw_cfg, rt_uint8_t *buffer) {
    if(sock >= 0){
        shutdown(sock, SHUT_RDWR);
        closesocket(sock);
    }
    if (iperfw_cfg) {
        rt_free(iperfw_cfg);
        iperfw_cfg = RT_NULL;
    }
    if (buffer) {
        rt_free(buffer);
        buffer = RT_NULL;
    }
}

static int iperfw_thread_end(char *t_mode, int sock, struct iperfw_traffic_config *iperfw_cfg, rt_uint8_t *buffer)
{
    IPERFW_LOCK(g_iperfw_running_mode_mutex);
    if (g_iperfw_thread_count == 0) {
        g_iperfw_running_mode = Mode_UNKNOWN;
        IPERFW_UNLOCK(g_iperfw_running_mode_mutex);
        RT_ASSERT(g_iperfw_running_mode_mutex != NULL);
        rt_mutex_delete(g_iperfw_running_mode_mutex);
        g_iperfw_running_mode_mutex = NULL;
        RT_ASSERT(g_iperfw_client_mutex != NULL);
        rt_mutex_delete(g_iperfw_client_mutex);
        g_iperfw_client_mutex = RT_NULL;
        RT_DEBUG_LOG(IPERFW_DEBUG, ("[%s]close1 socket %d md %d thdnt %d\n",t_mode, sock, g_iperfw_running_mode,g_iperfw_thread_count));
        iperfw_cleanup_resources(sock, iperfw_cfg, buffer);
        return RT_EOK;
    }
    RT_DEBUG_LOG(IPERFW_DEBUG, ("[%s]close2 socket %d md %d thdnt %d\n",t_mode, sock, g_iperfw_running_mode,g_iperfw_thread_count));
    IPERFW_UNLOCK(g_iperfw_running_mode_mutex);

    iperfw_cleanup_resources(sock, iperfw_cfg, buffer);
    return RT_EOK;
}

static void iperfw_print_connection_info(const char *mode, int sock,
                                                            struct sockaddr_in *local_addr,
                                                            struct sockaddr_in *peer_addr) {
    rt_kprintf(report_local, mode, sock, inet_ntoa(local_addr->sin_addr), ntohs(local_addr->sin_port));
    rt_kprintf(report_peer, inet_ntoa(peer_addr->sin_addr), ntohs(peer_addr->sin_port));
}

static int iperfw_tcp_client_connect(const char *mode, int sock, struct sockaddr_in *peer_addr, int max_retries) {
    int retries = 0;
    rt_kprintf("[%s] %d try to connect to the server...\n", mode, sock);
    while (retries < max_retries) {
        if (connect(sock, (struct sockaddr *)peer_addr, sizeof(*peer_addr)) == 0) {
            return RT_EOK;
        }
        retries++;
        RT_DEBUG_LOG(IPERFW_DEBUG, ("[%s] sid %d connection attempt %d failed, retrying...\n", mode, sock, retries));
        rt_thread_delay(RT_TICK_PER_SECOND);
    }
    RT_DEBUG_LOG(IPERFW_DEBUG, ("[%s] sid %d connection failed after %d attempts\n", mode, sock, max_retries));
    return -RT_ETIMEOUT;
}

static int iperfw_tcp_server_accept(const char *mode, int listen_sock, int max_retries) {
    int retries = 0;
    int connected = -1;
    struct sockaddr_in peer_addr;
    socklen_t peer_addr_len = sizeof(peer_addr);
    rt_kprintf("[%s] %d waiting for client connection...\n", mode, listen_sock);

    while (retries < max_retries) {
        connected = accept(listen_sock, (struct sockaddr *)&peer_addr, &peer_addr_len);
        if (connected >= 0) {
            return connected;
        }
        retries++;
        //rt_kprintf("[%s] %d accept attempt %d failed, waiting...\n", mode, listen_sock, retries);
        //rt_thread_delay(RT_TICK_PER_SECOND);
    }
    //rt_kprintf("[%s] %d accept failed after %d attempts\n", mode, listen_sock, max_retries);
    return -RT_ETIMEOUT;
}

rt_uint32_t iperfw_byte_atoi(const char *option_name, const char *inString)
{
    char   suffix = 0;
    rt_uint32_t unit = 1;
    char  *endptr = NULL;
    rt_uint32_t raw;

    if (inString == RT_NULL || *inString == '\0')
        goto err_out;

    errno = 0;
    raw = strtoul(inString, &endptr, 10);

    if (endptr == inString || errno == ERANGE)
        goto err_out;

    if (*endptr != '\0') {
        suffix = *endptr;

        if (*(endptr + 1) != '\0')
            goto err_out;

        switch (suffix) {
        case 'K': unit = IPERFW_KIBI_TO_UNIT; break;
        case 'k': unit = IPERFW_KILO_TO_UNIT; break;
        case 'M': unit = IPERFW_MEBI_TO_UNIT; break;
        case 'm': unit = IPERFW_MEGA_TO_UNIT; break;
        default:  goto err_out;
        }

        if (raw > RT_UINT32_MAX / unit)
            goto err_out;
    }

    return raw * unit;

err_out:
    rt_kprintf("[iperfw] %s invalid byte value: \"%s\"\n", option_name, inString);
    return 0;
}

static struct sockaddr_in iperfw_cr_skt_service(sa_family_t type, in_port_t port, in_addr_t in_ip) {
    struct sockaddr_in service;
    FD_ZERO(&service);
    service.sin_family = type;
    service.sin_port = htons(port);
    service.sin_addr.s_addr = in_ip;
    return service;
}

static int iperfw_bind_socket_to_address(int sock, struct iperfw_traffic_config *iperfw_cfg, char* t_mode) {
    struct sockaddr_in local_addr = iperfw_cr_skt_service(PF_INET, iperfw_cfg->port, iperfw_cfg->host_ip.addr);
    socklen_t loc_size = sizeof(local_addr);
    if (bind(sock, (struct sockaddr *)&local_addr, loc_size) < 0) {
        rt_kprintf("[%s] sock %d Failed to bind IP address!\n",t_mode, sock);
        return -RT_ERROR;
    }
    return RT_EOK;
}

/* Allocate a new iperfw client */
static iperfw_clients_conf_t* iperfw_client_conf_alloc(void)
{
  iperfw_clients_conf_t *cli = (iperfw_clients_conf_t*)rt_malloc(sizeof(iperfw_clients_conf_t));
  RT_ASSERT(cli != NULL);
  return cli;
}

/* Add a new iperfw client */
static rt_err_t iperfw_active_client_add(const iperfw_client_key_t *new_client)
{
  rt_err_t err = RT_ERROR;
  iperfw_clients_conf_t *cur = g_iperfw_active_client;
  iperfw_clients_conf_t *client_conf_new = iperfw_client_conf_alloc();
  RT_ASSERT(new_client != NULL);

  if (client_conf_new != NULL) {
    rt_memcpy(&client_conf_new->client, new_client, sizeof(iperfw_client_key_t));
    client_conf_new->next = NULL;

    IPERFW_LOCK(g_iperfw_client_mutex);
    if (g_iperfw_active_client == NULL) {
      g_iperfw_active_client = client_conf_new;
    } else {
      while (cur->next != NULL) {
        cur = cur->next;
      }
      cur->next = client_conf_new;
    }
    IPERFW_UNLOCK(g_iperfw_client_mutex);
    err = RT_EOK;
  } else {
    err = -RT_ENOMEM;
  }
  return err;
}

/* Find a iperfw client */
static rt_err_t iperfw_active_client_find(const iperfw_client_key_t *new_client)
{
    if (!g_iperfw_active_client) return RT_EOK;
    iperfw_clients_conf_t *cur = RT_NULL;
    for (cur = g_iperfw_active_client; cur != NULL; cur = cur->next)
    {
        if (ip_addr_cmp(&new_client->remote_ip, &cur->client.remote_ip) &&
            ip_addr_cmp(&new_client->host_ip, &cur->client.host_ip) &&
            new_client->port == cur->client.port &&
            new_client->mode == cur->client.mode) {
            //rt_kprintf("[iperfw] Same TCP client always is using.\n");
            return -RT_EBUSY;
        }
    }
    return RT_EOK;
}

/* Remove a iperfw client */
static rt_err_t iperfw_active_client_remove(const iperfw_client_key_t *new_client)
{
  iperfw_clients_conf_t *cur = g_iperfw_active_client;
  iperfw_clients_conf_t *next = NULL;
  iperfw_clients_conf_t *previous = NULL;

  while (cur != NULL) {
    /* Remove active client */
    if (ip_addr_cmp(&new_client->remote_ip, &cur->client.remote_ip) &&
         ip_addr_cmp(&new_client->host_ip, &cur->client.host_ip) &&
         new_client->port == cur->client.port &&
         new_client->mode == cur->client.mode)
    {
      next = cur->next;
      IPERFW_LOCK(g_iperfw_client_mutex);
      if (cur == g_iperfw_active_client) {
        g_iperfw_active_client = next;
      } else {
        RT_ASSERT(NULL != previous);
        previous->next = next;
      }
      /* free 'cur' or there will be a memory leak */
      rt_free(cur);
      IPERFW_UNLOCK(g_iperfw_client_mutex);
      return RT_EOK;
    } else {
      previous = cur;
      cur = cur->next;
    }
  }
  return RT_ERROR;
}

void iperfw_udp_client(void *thread_param) {

    struct iperfw_traffic_config *iperfw_cfg = (struct iperfw_traffic_config *)thread_param;
    RT_DEBUG_LOG(IPERFW_DEBUG, ("[iperfw_udp_client] port %d tcp_w %d rem_ip %s ivt %d dura %d bw %d md %d",
                                iperfw_cfg->port,
                                iperfw_cfg->tcp_window_size,
                                inet_ntoa(iperfw_cfg->remote_ip),
                                iperfw_cfg->report_interval,
                                iperfw_cfg->thread_duration,
                                iperfw_cfg->bandwidth,
                                iperfw_cfg->iperfw_running_mode));
    RT_DEBUG_LOG(IPERFW_DEBUG, ("host_ip %s\n", inet_ntoa(iperfw_cfg->host_ip)));

    char* t_mode = "udpc";
    rt_uint8_t *buffer = RT_NULL;
    IPERFW_MODE current_mode = iperfw_cfg->iperfw_running_mode;
    rt_int32_t pending_sz = IPERFW_PENDING_BUF(iperfw_cfg->bandwidth);

    int sock = socket(PF_INET, SOCK_DGRAM, 0);
    if (sock < 0) {
        rt_kprintf("[%s] Failed to create socket!\n", t_mode);
        return;
    }

    IPERFW_LOCK(g_iperfw_running_mode_mutex);
    current_mode = g_iperfw_running_mode;
    g_iperfw_thread_count++;
    RT_DEBUG_LOG(IPERFW_DEBUG, ("[%s] run_mode %d curr_mode %d gcnt %d\n", t_mode, iperfw_cfg->iperfw_running_mode, current_mode, g_iperfw_thread_count));
    IPERFW_UNLOCK(g_iperfw_running_mode_mutex);

    if (fcntl(sock, F_SETFL, O_NONBLOCK) < 0) {
        rt_kprintf("[%s] %d Failed to set non-blocking mode!\n", t_mode, sock);
        goto end_task;
    }

    //IP layer max handle size
    rt_int32_t done_size = IPERFW_MIN(pending_sz, IPERFW_DEFAULT_BUF_LEN);
    RT_DEBUG_LOG(IPERFW_DEBUG, ("[%s] sock %d prepare pending_sz %d round_sz %d\n",t_mode, sock, pending_sz, done_size));
    buffer = (rt_uint8_t *)rt_calloc(1, done_size);
    for (int i = 0; i < done_size; ++i) buffer[i] = (rt_int8_t)(i & 0xFF);
    if (buffer == NULL) {
        rt_kprintf("[%s] %d Failed to allocate buffer!\n", t_mode, sock);
        goto end_task;
    }

    if (iperfw_bind_socket_to_address(sock, iperfw_cfg, t_mode) < 0) {
        goto end_task;
    }

    struct sockaddr_in peer_addr = iperfw_cr_skt_service(PF_INET, iperfw_cfg->port, iperfw_cfg->remote_ip.addr);
    rt_kprintf("\n--------------------------------------------------------------------------\n");
    rt_kprintf("SID %d UDP Client connecting to %s\n", sock, inet_ntoa(iperfw_cfg->remote_ip));
    rt_kprintf("Sending %d Byte datagrams\n", IPERFW_DEFAULT_BUF_LEN);
    rt_kprintf("--------------------------------------------------------------------------\n");

    rt_uint32_t ivt_step = iperfw_cfg->report_interval / IPERFW_REPORT_INTER;
    rt_tick_t round_tm = rt_tick_get() + rt_tick_from_millisecond(iperfw_cfg->report_interval);
    rt_tick_t end_tm = rt_tick_get() + rt_tick_from_millisecond(iperfw_cfg->thread_duration);
    iperfw_init_data_rate_stat(&iperfw_cfg->data_rate_stat);
    rt_uint32_t pkt_id = 0;
    while ((current_mode != CMD_STOP) && (rt_tick_get() <= end_tm)) {
        if(pending_sz > 0) {
            /* udp pkg header */
            iperfw_udp_hdr_t *hdr = (iperfw_udp_hdr_t *)buffer;
            rt_tick_t now = rt_tick_get();
            pkt_id++;
            hdr->id      = htonl(pkt_id);
            hdr->tv_sec  = htonl(now / RT_TICK_PER_SECOND);
            hdr->tv_usec = htonl((now % RT_TICK_PER_SECOND) * (1000000 / RT_TICK_PER_SECOND));
            ssize_t data_len = IPERFW_MIN(pending_sz, (IPERFW_DEFAULT_BUF_LEN - IPERFW_UDP_HEADER_LEN));
            ssize_t send_len = IPERFW_UDP_HEADER_LEN + data_len;
            ssize_t s_size = sendto(sock, buffer, send_len, 0, (struct sockaddr *)&peer_addr, sizeof(peer_addr));
            if (s_size > 0) {
                if (iperfw_cfg->data_rate_stat.title_printed == RT_FALSE) {
                    struct sockaddr_in local_addr;
                    socklen_t loc_size = sizeof(local_addr);
                    getsockname(sock, (struct sockaddr *)&local_addr, &loc_size);
                    iperfw_print_connection_info(t_mode, sock, &local_addr, &peer_addr);
                    round_tm = rt_tick_get() + rt_tick_from_millisecond(iperfw_cfg->report_interval);
                    end_tm = rt_tick_get() + rt_tick_from_millisecond(iperfw_cfg->thread_duration);
                    iperfw_cfg->data_rate_stat.title_printed = RT_TRUE;
                    iperfw_print_report_header(t_mode);
                }
                iperfw_cfg->data_rate_stat.tx_rx_len += s_size;
                iperfw_cfg->data_rate_stat.cnt_tx_rx_pass++;
                pending_sz -= s_size;
                //RT_DEBUG_LOG(IPERFW_DEBUG, ("[%s] running ped_sz %d rou_sz %d step_sz %d\n",t_mode, pending_sz, done_size, s_size));
            } else {
                int err = errno;
                if (err != ETIMEDOUT) {
                    iperfw_cfg->data_rate_stat.cnt_tx_rx_lost++;
                }
            }
        }else {
            RT_DEBUG_LOG(IPERFW_DEBUG, ("[%s] non-pending sleep tick %d\n", t_mode, rt_tick_get()));
            rt_thread_delay(round_tm - rt_tick_get());
            RT_DEBUG_LOG(IPERFW_DEBUG, ("[%s] non-pending wake tick %d\n", t_mode, rt_tick_get()));
        }

        if (iperfw_cfg->data_rate_stat.title_printed && (rt_tick_get() >= round_tm)) {
            round_tm += rt_tick_from_millisecond(iperfw_cfg->report_interval);
            pending_sz = IPERFW_PENDING_BUF(iperfw_cfg->bandwidth);
            iperfw_print_report_round(t_mode, sock, ivt_step, &iperfw_cfg->data_rate_stat);
        }
        IPERFW_LOCK(g_iperfw_running_mode_mutex);
        current_mode = g_iperfw_running_mode;
        IPERFW_UNLOCK(g_iperfw_running_mode_mutex);
    }

    iperfw_print_report_summary(t_mode, sock, ivt_step, &iperfw_cfg->data_rate_stat);
end_task:
    IPERFW_LOCK(g_iperfw_running_mode_mutex);
    RT_ASSERT(g_iperfw_thread_count >= 0);
    if (g_iperfw_thread_count > 0) g_iperfw_thread_count--;
    IPERFW_UNLOCK(g_iperfw_running_mode_mutex);
    iperfw_thread_end(t_mode, sock, iperfw_cfg, buffer);
}

void iperfw_udp_server(void *thread_param) {
    struct iperfw_traffic_config *iperfw_cfg = (struct iperfw_traffic_config *)thread_param;
    RT_DEBUG_LOG(IPERFW_DEBUG, ("[iperfw_udp_server] port %d tcp_w %d rem_ip %s ivt %d dura %d bw %d md %d ",
                                iperfw_cfg->port,
                                iperfw_cfg->tcp_window_size,
                                inet_ntoa(iperfw_cfg->remote_ip),
                                iperfw_cfg->report_interval,
                                iperfw_cfg->thread_duration,
                                iperfw_cfg->bandwidth,
                                iperfw_cfg->iperfw_running_mode));
    RT_DEBUG_LOG(IPERFW_DEBUG, ("host_ip %s\n", inet_ntoa(iperfw_cfg->host_ip)));

    char* t_mode = "udps";
    rt_uint8_t *buffer = RT_NULL;
    IPERFW_MODE current_mode = iperfw_cfg->iperfw_running_mode;

    int sock = socket(PF_INET, SOCK_DGRAM, 0);
    if (sock < 0) {
        rt_kprintf("[%s] Failed to create socket!\n", t_mode);
        return;
    }

    IPERFW_LOCK(g_iperfw_running_mode_mutex);
    current_mode = g_iperfw_running_mode;
    g_iperfw_thread_count++;
    RT_DEBUG_LOG(IPERFW_DEBUG, ("[%s] run_mode %d curr_mode %d gcnt %d\n", t_mode, iperfw_cfg->iperfw_running_mode, current_mode, g_iperfw_thread_count));
    IPERFW_UNLOCK(g_iperfw_running_mode_mutex);

    // Set socket timeout
    struct timeval timeout = {IPERFW_SOC_OPT_TIMEOUT, 0};
    if (setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout)) < 0) {
        rt_kprintf("[%s] %d setsockopt failed!\n", t_mode, sock);
        goto end_task;
    }

    buffer = (rt_uint8_t *)rt_calloc(1, IPERFW_BUFSZ);
    if (buffer == NULL) {
        rt_kprintf("[%s] %d malloc failed!\n", t_mode, sock);
        goto end_task;
    }

    if (iperfw_bind_socket_to_address(sock, iperfw_cfg, t_mode) < 0) {
        goto end_task;
    }

    rt_kprintf("\n-------------------------------------------------------------------------\n");
    rt_kprintf("SID %d UDP Server listening on port %d\n", sock, iperfw_cfg->port);
    rt_kprintf("UDP buffer size %d KByte\n", IPERFW_BUFSZ / IPERFW_KIBI_TO_UNIT);
    rt_kprintf("-------------------------------------------------------------------------\n");

    struct sockaddr_in peer_addr;
    socklen_t peer_addr_len = sizeof(peer_addr);
    rt_uint32_t ivt_step = iperfw_cfg->report_interval / IPERFW_REPORT_INTER;
    rt_tick_t round_tm = rt_tick_get() + rt_tick_from_millisecond(iperfw_cfg->report_interval);
    rt_tick_t end_tm = rt_tick_get() + rt_tick_from_millisecond(iperfw_cfg->thread_duration);
    iperfw_init_data_rate_stat(&iperfw_cfg->data_rate_stat);
    while ((current_mode != CMD_STOP) && (rt_tick_get() <= end_tm)) {
        ssize_t r_size = recvfrom(sock, buffer, IPERFW_BUFSZ, 0, (struct sockaddr *)&peer_addr, &peer_addr_len);
        if (r_size < IPERFW_UDP_HEADER_LEN){
            /* 0. UDP packet is too small and discarded. */
            //iperfw_cfg->data_rate_stat.cnt_tx_rx_lost++;
            goto chk_report;
        } else{
            /* 1. check udp header. */
            iperfw_udp_hdr_t *hdr = (iperfw_udp_hdr_t *)buffer;
            rt_uint32_t id   = ntohl(hdr->id);

            /* 2. count udp pkg */
            if (id > iperfw_cfg->data_rate_stat.udp_expected_id ||
                iperfw_cfg->data_rate_stat.udp_expected_id == 0) {
                iperfw_cfg->data_rate_stat.udp_expected_id = id;
            }

            /* 3. Calculate the size of the data after removing the header. */
            ssize_t payload_len = r_size - IPERFW_UDP_HEADER_LEN;
            iperfw_cfg->data_rate_stat.tx_rx_len += payload_len;
            iperfw_cfg->data_rate_stat.cnt_tx_rx_pass++;

            if (iperfw_cfg->data_rate_stat.title_printed == RT_FALSE) {
                struct sockaddr_in local_addr;
                socklen_t loc_size = sizeof(local_addr);
                getsockname(sock, (struct sockaddr *)&local_addr, &loc_size);
                iperfw_print_connection_info(t_mode, sock, &local_addr, &peer_addr);
                round_tm = rt_tick_get() + rt_tick_from_millisecond(iperfw_cfg->report_interval);
                end_tm = rt_tick_get() + rt_tick_from_millisecond(iperfw_cfg->thread_duration);
                iperfw_cfg->data_rate_stat.title_printed = RT_TRUE;
                iperfw_print_report_header(t_mode);
            }
        }

        chk_report:
        if (iperfw_cfg->data_rate_stat.title_printed && (rt_tick_get() >= round_tm)) {
            round_tm += rt_tick_from_millisecond(iperfw_cfg->report_interval);
            iperfw_print_report_round(t_mode, sock, ivt_step, &iperfw_cfg->data_rate_stat);
        }
        IPERFW_LOCK(g_iperfw_running_mode_mutex);
        current_mode = g_iperfw_running_mode;
        IPERFW_UNLOCK(g_iperfw_running_mode_mutex);
    }

    iperfw_print_report_summary(t_mode, sock, ivt_step, &iperfw_cfg->data_rate_stat);
end_task:
    IPERFW_LOCK(g_iperfw_running_mode_mutex);
    RT_ASSERT(g_iperfw_thread_count >= 0);
    if (g_iperfw_thread_count > 0) g_iperfw_thread_count--;
    IPERFW_UNLOCK(g_iperfw_running_mode_mutex);
    iperfw_thread_end(t_mode, sock, iperfw_cfg, buffer);
}

void iperfw_tcp_client(void *thread_param) {

    struct iperfw_traffic_config *iperfw_cfg = (struct iperfw_traffic_config *)thread_param;
    RT_DEBUG_LOG(IPERFW_DEBUG, ("[iperfw_tcp_client] port %d tcp_w %d rem_ip %s ivt %d dura %d bw %d md %d ",
                                iperfw_cfg->port,
                                iperfw_cfg->tcp_window_size,
                                inet_ntoa(iperfw_cfg->remote_ip),
                                iperfw_cfg->report_interval,
                                iperfw_cfg->thread_duration,
                                iperfw_cfg->bandwidth,
                                iperfw_cfg->iperfw_running_mode));
    RT_DEBUG_LOG(IPERFW_DEBUG, ("host_ip %s\n", inet_ntoa(iperfw_cfg->host_ip)));

    char* t_mode = "tcpc";
    rt_uint8_t *buffer = RT_NULL;
    IPERFW_MODE current_mode = iperfw_cfg->iperfw_running_mode;
    rt_uint32_t pending_sz = IPERFW_PENDING_BUF(iperfw_cfg->tcp_window_size);

    iperfw_client_key_t cli = {
        .remote_ip = iperfw_cfg->remote_ip,
        .host_ip   = iperfw_cfg->host_ip,
        .port      = iperfw_cfg->port,
        .mode      = iperfw_cfg->iperfw_running_mode,
    };

    int sock = socket(PF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (sock < 0) {
        rt_kprintf("[%s] create socket fail!\n", t_mode);
        return;
    }

    if(iperfw_active_client_find(&cli) != RT_EOK){
        rt_kprintf("[%s] same client already using!\n", t_mode);
        goto cleanup;
    }

    if(iperfw_active_client_add(&cli) != RT_EOK){
        rt_kprintf("[%s] add new client fail!\n", t_mode);
        goto cleanup;
    }

    IPERFW_LOCK(g_iperfw_running_mode_mutex);
    current_mode = g_iperfw_running_mode;
    g_iperfw_thread_count++;
    RT_DEBUG_LOG(IPERFW_DEBUG, ("[%s] run_mode %d curr_mode %d gcnt %d\n", t_mode, iperfw_cfg->iperfw_running_mode, current_mode, g_iperfw_thread_count));
    IPERFW_UNLOCK(g_iperfw_running_mode_mutex);

    int socket_opt_flag = 1;
    if (setsockopt(sock, IPPROTO_TCP, TCP_NODELAY, &socket_opt_flag, sizeof(int)) < 0) {
        rt_kprintf("[%s] %d setsockopt1 failed!\n", t_mode, sock);
        goto end_task;
    }

    int reuse = 1;
    if (setsockopt(sock, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse)) < 0) {
        rt_kprintf("[%s] %d setsockopt2 failed!\n", t_mode, sock);
        goto end_task;
    }

    //IP layer max handle size
    rt_int32_t done_size = IPERFW_MIN(pending_sz, IPERFW_BUFSZ);
    RT_DEBUG_LOG(IPERFW_DEBUG, ("[%s] sock %d prepare pending_sz %d round_sz %d\n",t_mode, sock, pending_sz, done_size));
    buffer = (rt_uint8_t *)rt_calloc(1, done_size);
    for (int i = 0; i < done_size; ++i) buffer[i] = (rt_int8_t)(i & 0xFF);
    if (buffer == NULL) {
        rt_kprintf("[%s] Failed to allocate buffer!\n", t_mode);
        goto end_task;
    }

    // Set socket timeout
    struct timeval timeout = {IPERFW_SOC_OPT_TIMEOUT, 0};
    if (setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout)) < 0) {
        rt_kprintf("[%s] %d setsockopt3 failed!!!\n", t_mode, sock);
        goto end_task;
    }

    if (iperfw_bind_socket_to_address(sock, iperfw_cfg, t_mode) < 0) {
        goto end_task;
    }

    rt_kprintf("\n------------------------------------------------------------\n");
    rt_kprintf("SID %d TCP Client connecting to %s\n", sock, inet_ntoa(iperfw_cfg->remote_ip));
    rt_kprintf("TCP window size %d KByte\n", (pending_sz/IPERFW_KIBI_TO_UNIT));
    rt_kprintf("------------------------------------------------------------\n");

    struct sockaddr_in peer_addr = iperfw_cr_skt_service(PF_INET, iperfw_cfg->port, iperfw_cfg->remote_ip.addr);
    if(iperfw_tcp_client_connect(t_mode, sock, &peer_addr, IPERFW_SOC_OPT_ACC_CNT) != RT_EOK){
        rt_kprintf("[%s] %d connect to server timeout!\n", t_mode, sock);
        goto end_task;
    }

    rt_uint32_t ivt_step = iperfw_cfg->report_interval / IPERFW_REPORT_INTER;
    rt_tick_t round_tm = rt_tick_get() + rt_tick_from_millisecond(iperfw_cfg->report_interval);
    rt_tick_t end_tm = rt_tick_get() + rt_tick_from_millisecond(iperfw_cfg->thread_duration);
    iperfw_init_data_rate_stat(&iperfw_cfg->data_rate_stat);
    while ((current_mode != CMD_STOP) && (rt_tick_get() <= end_tm)) {
        if(pending_sz > 0) {
            ssize_t s_size = send(sock, buffer, IPERFW_MIN(pending_sz, done_size), 0);
            if (s_size > 0) {
                 if (iperfw_cfg->data_rate_stat.title_printed == RT_FALSE) {
                    struct sockaddr_in local_addr;
                    socklen_t loc_size = sizeof(local_addr);
                    getsockname(sock, (struct sockaddr *)&local_addr, &loc_size);
                    iperfw_print_connection_info(t_mode, sock, &local_addr, &peer_addr);
                    round_tm = rt_tick_get() + rt_tick_from_millisecond(iperfw_cfg->report_interval);
                    end_tm = rt_tick_get() + rt_tick_from_millisecond(iperfw_cfg->thread_duration);
                    iperfw_cfg->data_rate_stat.title_printed = RT_TRUE;
                    iperfw_print_report_header(t_mode);
                }
                iperfw_cfg->data_rate_stat.tx_rx_len += s_size;
                iperfw_cfg->data_rate_stat.cnt_tx_rx_pass++;
                pending_sz -= s_size;
            } else {
                iperfw_cfg->data_rate_stat.cnt_tx_rx_lost++;
            }
        }else{
            RT_DEBUG_LOG(IPERFW_DEBUG, ("[%s] non-pending sleep tick %d\n", t_mode, rt_tick_get()));
            rt_thread_delay(round_tm - rt_tick_get());
            RT_DEBUG_LOG(IPERFW_DEBUG, ("[%s] non-pending wake tick %d\n", t_mode, rt_tick_get()));
        }

        if (iperfw_cfg->data_rate_stat.title_printed && (rt_tick_get() >= round_tm)) {
            pending_sz = IPERFW_PENDING_BUF(iperfw_cfg->tcp_window_size);
            round_tm += rt_tick_from_millisecond(iperfw_cfg->report_interval);
            iperfw_print_report_round(t_mode, sock, ivt_step, &iperfw_cfg->data_rate_stat);
        }
        IPERFW_LOCK(g_iperfw_running_mode_mutex);
        current_mode = g_iperfw_running_mode;
        IPERFW_UNLOCK(g_iperfw_running_mode_mutex);
    }

    iperfw_print_report_summary(t_mode, sock, ivt_step, &iperfw_cfg->data_rate_stat);
end_task:
    iperfw_active_client_remove(&cli);
    IPERFW_LOCK(g_iperfw_running_mode_mutex);
    RT_ASSERT(g_iperfw_thread_count >= 0);
    if (g_iperfw_thread_count > 0) g_iperfw_thread_count--;
    IPERFW_UNLOCK(g_iperfw_running_mode_mutex);
cleanup:
    iperfw_thread_end(t_mode, sock, iperfw_cfg, buffer);
}


void iperfw_tcp_server(void *thread_param) {

    struct iperfw_traffic_config *iperfw_cfg = (struct iperfw_traffic_config *)thread_param;
    RT_DEBUG_LOG(IPERFW_DEBUG, ("[iperfw_tcp_server] port %d tcp_w %d rem_ip %s ivt %d dura %d bw %d md %d ",
                                iperfw_cfg->port,
                                iperfw_cfg->tcp_window_size,
                                inet_ntoa(iperfw_cfg->remote_ip),
                                iperfw_cfg->report_interval,
                                iperfw_cfg->thread_duration,
                                iperfw_cfg->bandwidth,
                                iperfw_cfg->iperfw_running_mode));
    RT_DEBUG_LOG(IPERFW_DEBUG, ("host_ip %s\n", inet_ntoa(iperfw_cfg->host_ip)));

    char* t_mode = "tcps";
    rt_uint8_t *buffer = RT_NULL;
    IPERFW_MODE current_mode = iperfw_cfg->iperfw_running_mode;

    int sock = socket(PF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (sock < 0) {
        rt_kprintf("[%s] Failed to create socket!\n", t_mode);
        return;
    }

    IPERFW_LOCK(g_iperfw_running_mode_mutex);
    current_mode = g_iperfw_running_mode;
    g_iperfw_thread_count++;
    RT_DEBUG_LOG(IPERFW_DEBUG, ("[%s] run_mode %d curr_mode %d gcnt %d\n", t_mode, iperfw_cfg->iperfw_running_mode, current_mode, g_iperfw_thread_count));
    IPERFW_UNLOCK(g_iperfw_running_mode_mutex);

    buffer = (rt_uint8_t *)rt_calloc(1, IPERFW_BUFSZ);
    if (buffer == NULL) {
        rt_kprintf("[%s] %d malloc failed!\n", t_mode, sock);
        goto end_task;
    }

    if (iperfw_bind_socket_to_address(sock, iperfw_cfg, t_mode) < 0) {
        goto end_task;
    }

    if (listen(sock, 5) < 0) {
        rt_kprintf("[%s] %d listen timeout!\n", t_mode, sock);
        goto end_task;
    }

    // Set socket timeout
    struct timeval timeout = {IPERFW_SOC_OPT_TIMEOUT, 0};
    if (setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout)) < 0) {
        rt_kprintf("[%s] %d locsockopt failed!\n", t_mode, sock);
        goto end_task;
    }

    rt_kprintf("\n------------------------------------------------------------\n");
    rt_kprintf("SID %d TCP Server listening on port %d\n", sock, iperfw_cfg->port);
    rt_kprintf("TCP buffer size %d KByte\n", (IPERFW_BUFSZ / IPERFW_KIBI_TO_UNIT));
    rt_kprintf("------------------------------------------------------------\n");
    int connected_sock = iperfw_tcp_server_accept(t_mode, sock, IPERFW_SOC_OPT_ACC_CNT);
    if (connected_sock < 0) {
        rt_kprintf("[%s] %d listening for client connection timeout!\n", t_mode, sock);
        goto end_task;
    }

    if (setsockopt(connected_sock, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout)) < 0) {
        rt_kprintf("[%s] %d newsockopt failed %s!\n", t_mode, sock, connected_sock);
        closesocket(connected_sock);
        goto end_task;
    }

    rt_uint32_t ivt_step = iperfw_cfg->report_interval / IPERFW_REPORT_INTER;
    rt_tick_t round_tm = rt_tick_get() + rt_tick_from_millisecond(iperfw_cfg->report_interval);
    rt_tick_t end_tm = rt_tick_get() + rt_tick_from_millisecond(iperfw_cfg->thread_duration);
    iperfw_init_data_rate_stat(&iperfw_cfg->data_rate_stat);
    while ((current_mode != CMD_STOP) && (rt_tick_get() <= end_tm)) {
        ssize_t r_size = recv(connected_sock, buffer, IPERFW_BUFSZ, 0);
        if (r_size > 0) {
            if (iperfw_cfg->data_rate_stat.title_printed == RT_FALSE) {
                struct sockaddr_in peer_addr;
                socklen_t peer_addr_len = sizeof(peer_addr);
                struct sockaddr_in local_addr;
                socklen_t loc_size = sizeof(local_addr);
                getpeername(connected_sock, (struct sockaddr *)&peer_addr, &peer_addr_len);
                getsockname(connected_sock, (struct sockaddr *)&local_addr, &loc_size);
                iperfw_print_connection_info(t_mode, connected_sock, &local_addr, &peer_addr);
                round_tm = rt_tick_get() + rt_tick_from_millisecond(iperfw_cfg->report_interval);
                end_tm = rt_tick_get() + rt_tick_from_millisecond(iperfw_cfg->thread_duration);
                iperfw_cfg->data_rate_stat.title_printed = RT_TRUE;
                iperfw_print_report_header(t_mode);
            }
            iperfw_cfg->data_rate_stat.cnt_tx_rx_pass++;
            iperfw_cfg->data_rate_stat.tx_rx_len += r_size;
        } else {
            iperfw_cfg->data_rate_stat.cnt_tx_rx_lost++;
        }

        if (iperfw_cfg->data_rate_stat.title_printed && (rt_tick_get() >= round_tm)) {
            round_tm += rt_tick_from_millisecond(iperfw_cfg->report_interval);
            iperfw_print_report_round(t_mode, connected_sock, ivt_step, &iperfw_cfg->data_rate_stat);
        }
        IPERFW_LOCK(g_iperfw_running_mode_mutex);
        current_mode = g_iperfw_running_mode;
        IPERFW_UNLOCK(g_iperfw_running_mode_mutex);
    }

    iperfw_print_report_summary(t_mode, connected_sock, ivt_step, &iperfw_cfg->data_rate_stat);
    shutdown(connected_sock, SHUT_RDWR);
    closesocket(connected_sock);
end_task:
    IPERFW_LOCK(g_iperfw_running_mode_mutex);
    RT_ASSERT(g_iperfw_thread_count >= 0);
    if (g_iperfw_thread_count > 0) g_iperfw_thread_count--;
    IPERFW_UNLOCK(g_iperfw_running_mode_mutex);
    iperfw_thread_end(t_mode, sock, iperfw_cfg, buffer);
}

void iperfw_usage(void) {
    rt_kprintf("Usage:\n");
    rt_kprintf(" -iperfw [-s| -c host] [options]\n");
    rt_kprintf(" -iperfw [-h| -v| -stop]\n");
    rt_kprintf("\n");

    rt_kprintf("Client/Server:\n");
    rt_kprintf(" -b, bandwidth to send at in k|K|m|M (e.g. 100, 1M, 512K)\n");
    rt_kprintf(" -i, <unit 1s> seconds between periodic bandwidth reports\n");
    rt_kprintf(" -p, <5001 - 65535> server port to listen on/connect to\n");
    rt_kprintf(" -w, TCP window size in bytes, or with k/K/m/M suffix\n");
    rt_kprintf(" -u, use UDP instead of default TCP\n");
    rt_kprintf(" -B, bind to <host>, specify bind IP address(ifconfig)\n");
    rt_kprintf("\n");

    rt_kprintf("Server specific:\n");
    rt_kprintf(" -s, use Server mode instead of default Client\n");
    rt_kprintf("\n");

    rt_kprintf("Client specific:\n");
    rt_kprintf(" -c, <remote ip>, run on client mode\n");
    rt_kprintf(" -t, <unit 1s> iperfw running duration(default 10 secs)\n");
    rt_kprintf("\n");

    rt_kprintf("Others:\n");
    rt_kprintf(" -v, print version information and quit\n");
    rt_kprintf(" -h, print this message and quit\n");
    rt_kprintf(" -stop, stop iperfw thread\n");
    rt_kprintf("\n");
}

void iperfw_env_init(struct thread_settings *mSettings) {
    rt_memset(mSettings, 0, sizeof(struct thread_settings));
}

static int iperfw_check_option(int argc, char **argv, int i, const char *option_name) {
    if (i + 1 >= argc || argv[i + 1][0] == '-') {
        rt_kprintf("[iperfw] cmd %s missing option!!!\n", option_name);
        return -RT_ERROR;
    }
    return RT_EOK;
}

void iperfw_settings_free(struct thread_settings *mSettings) {
    if (mSettings == RT_NULL) {
        RT_DEBUG_LOG(IPERFW_DEBUG, ("iperfw_settings_free null\n"));
        return;
    }

    // free rt_strdup allo mem
    if (mSettings->cmd_remote_ip.name) {
        rt_free(mSettings->cmd_remote_ip.name);
        mSettings->cmd_remote_ip.name = RT_NULL;
    }
    if (mSettings->cmd_remote_ip.val) {
        rt_free(mSettings->cmd_remote_ip.val);
        mSettings->cmd_remote_ip.val = RT_NULL;
    }

    if (mSettings->cmd_bind_host_ip.name) {
        rt_free(mSettings->cmd_bind_host_ip.name);
        mSettings->cmd_bind_host_ip.name = RT_NULL;
    }
    if (mSettings->cmd_bind_host_ip.val) {
        rt_free(mSettings->cmd_bind_host_ip.val);
        mSettings->cmd_bind_host_ip.val = RT_NULL;
    }

    if (mSettings->cmd_report_interval.name) {
        rt_free(mSettings->cmd_report_interval.name);
        mSettings->cmd_report_interval.name = RT_NULL;
    }
    if (mSettings->cmd_report_interval.val) {
        rt_free(mSettings->cmd_report_interval.val);
        mSettings->cmd_report_interval.val = RT_NULL;
    }

    if (mSettings->cmd_port.name) {
        rt_free(mSettings->cmd_port.name);
        mSettings->cmd_port.name = RT_NULL;
    }
    if (mSettings->cmd_port.val) {
        rt_free(mSettings->cmd_port.val);
        mSettings->cmd_port.val = RT_NULL;
    }

    if (mSettings->cmd_bandwidth.name) {
        rt_free(mSettings->cmd_bandwidth.name);
        mSettings->cmd_bandwidth.name = RT_NULL;
    }
    if (mSettings->cmd_bandwidth.val) {
        rt_free(mSettings->cmd_bandwidth.val);
        mSettings->cmd_bandwidth.val = RT_NULL;
    }

    if (mSettings->cmd_tcp_window_size.name) {
        rt_free(mSettings->cmd_tcp_window_size.name);
        mSettings->cmd_tcp_window_size.name = RT_NULL;
    }
    if (mSettings->cmd_tcp_window_size.val) {
        rt_free(mSettings->cmd_tcp_window_size.val);
        mSettings->cmd_tcp_window_size.val = RT_NULL;
    }

    if (mSettings->cmd_thread_duration.name) {
        rt_free(mSettings->cmd_thread_duration.name);
        mSettings->cmd_thread_duration.name = RT_NULL;
    }
    if (mSettings->cmd_thread_duration.val) {
        rt_free(mSettings->cmd_thread_duration.val);
        mSettings->cmd_thread_duration.val = RT_NULL;
    }
}

void iperfw_settings_copy(struct iperfw_traffic_config *from, struct iperfw_traffic_config *to) {
    rt_memset(to, 0, sizeof(struct iperfw_traffic_config));
    rt_memcpy(to, from, sizeof(struct iperfw_traffic_config));

    if (to->port == 0) to->port = IPERFW_PORT;
    if (to->thread_duration == 0) to->thread_duration = IPERFW_DURATION;
    if (to->report_interval == 0) to->report_interval = IPERFW_REPORT_INTER;
    if (to->bandwidth < IPERFW_KILO_TO_UNIT) to->bandwidth = IPERFW_KILO_TO_UNIT; // 1000 bit/s

    to->data_rate_stat.title_printed = RT_FALSE;
    rt_strcpy(to->data_rate_stat.transfer_data_unit, "KB");
    rt_strcpy(to->data_rate_stat.bandwidth_rate_unit, "kbits/s");
    to->data_rate_stat.data_unit_conversion = IPERFW_KIBI_TO_UNIT;
    to->data_rate_stat.rate_unit_conversion = IPERFW_KILO_TO_UNIT;
    to->data_rate_stat.cnt_ivt = (to->report_interval / IPERFW_REPORT_INTER);
}

IPERFW_MODE iperfw_parse_cmd(int argc, char **argv, struct thread_settings *mSettings) {

    for (int i = 1; i < argc; i++) {
        RT_DEBUG_LOG(IPERFW_DEBUG, ("iperfw_parse_cmd %s\n", argv[i]));
        if (rt_strcmp(argv[i], "-stop") == 0) {
            RT_DEBUG_LOG(IPERFW_DEBUG, ("iperfw stop mode\n"));
            return CMD_STOP;
        }

        if (rt_strcmp(argv[i], "-h") == 0) {
            return CMD_HELP;
        }

        if (rt_strcmp(argv[i], "-v") == 0) {
            return CMD_VERSION;
        }

        if (argv[i][0] == '-') {
            if (rt_strlen(argv[i]) != 2) {
                rt_kprintf("[iperfw] cmd %s error!\n", argv[i]);
                return CMD_ERROR;
            }

            switch (argv[i][1]) {
                case 'c':
                    if (iperfw_check_option(argc, argv, i, "-c") != 0) {
                        return CMD_ERROR;
                    }
                    mSettings->cmd_remote_ip.name = rt_strdup(argv[i]);
                    mSettings->cmd_remote_ip.val = rt_strdup(argv[i + 1]);
                    if (inet_aton(argv[i + 1], &mSettings->traff_cfg.remote_ip) == 0) {
                        rt_kprintf("[iperfw] cmd %s unknown remote ip!\n", argv[i]);
                        return CMD_ERROR;
                    }

                    if ((mSettings->cmd_mode == UDP_Server) || (mSettings->cmd_mode == TCP_Server)) {
                        rt_kprintf("[iperfw] cmd %s conflict with -s!\n", argv[i]);
                        return CMD_ERROR;
                    }

                    if (mSettings->cmd_mode == Mode_UNKNOWN) {
                        mSettings->cmd_mode = TCP_Client;
                        mSettings->traff_cfg.iperfw_running_mode = TCP_Client;
                    }

                    if (mSettings->cmd_mode == CMD_WAIT_S_C) {
                        mSettings->cmd_mode = UDP_Client;
                        mSettings->traff_cfg.iperfw_running_mode = UDP_Client;
                    }
                    i++;
                    RT_DEBUG_LOG(IPERFW_DEBUG, ("[iperfw_parse_cmd] cmd %s val %s\n",
                                                mSettings->cmd_remote_ip.name,
                                                mSettings->cmd_remote_ip.val));
                    break;
                case 'B':
                    if (iperfw_check_option(argc, argv, i, "-B") != 0) {
                        return CMD_ERROR;
                    }
                    mSettings->cmd_bind_host_ip.name = rt_strdup(argv[i]);
                    mSettings->cmd_bind_host_ip.val = rt_strdup(argv[i + 1]);
                    if (inet_aton(argv[i + 1], &mSettings->traff_cfg.host_ip) == 0) {
                        rt_kprintf("[iperfw] cmd %s unknown host ip!\n", argv[i]);
                        return CMD_ERROR;
                    }

                    struct netdev *netdev = netdev_get_by_ipaddr(&mSettings->traff_cfg.host_ip);
                    if (!netdev) {
                        rt_kprintf("[iperfw] %s not find local address: %s\n", mSettings->cmd_bind_host_ip.name, mSettings->cmd_bind_host_ip.val);
                        return CMD_ERROR;
                    }
                    i++;
                    RT_DEBUG_LOG(IPERFW_DEBUG, ("[iperfw_parse_cmd] cmd %s val %s\n",
                                                mSettings->cmd_bind_host_ip.name,
                                                mSettings->cmd_bind_host_ip.val));
                    break;
                case 'i':
                    if (iperfw_check_option(argc, argv, i, "-i") != 0) {
                        return CMD_ERROR;
                    }
                    mSettings->cmd_report_interval.name = rt_strdup(argv[i]);
                    mSettings->cmd_report_interval.val = rt_strdup(argv[i + 1]);
                    mSettings->traff_cfg.report_interval = (atoi(argv[i + 1]) * IPERFW_REPORT_INTER);
                    i++;
                    RT_DEBUG_LOG(IPERFW_DEBUG, ("[iperfw_parse_cmd] cmd %s val %s\n",
                                                mSettings->cmd_report_interval.name,
                                                mSettings->cmd_report_interval.val));
                    break;
                case 'p':
                    if (iperfw_check_option(argc, argv, i, "-p") != 0) {
                        return CMD_ERROR;
                    }
                    mSettings->cmd_port.name = rt_strdup(argv[i]);
                    mSettings->cmd_port.val = rt_strdup(argv[i + 1]);
                    if (atoi(argv[i + 1]) < 5000 || atoi(argv[i + 1]) > 65535) {
                        rt_kprintf("[iperfw] cmd %s wrong value!\n", argv[i]);
                        return CMD_ERROR;
                    } else {
                        mSettings->traff_cfg.port = atoi(argv[i + 1]);
                    }
                    i++;
                    RT_DEBUG_LOG(IPERFW_DEBUG, ("[iperfw_parse_cmd] cmd %s val %s\n",
                                                mSettings->cmd_port.name,
                                                mSettings->cmd_port.val));
                    break;
                case 's':
                    if (mSettings->cmd_mode == Mode_UNKNOWN) {
                        mSettings->cmd_mode = TCP_Server;
                        mSettings->traff_cfg.iperfw_running_mode = TCP_Server;
                    }

                    if (mSettings->cmd_mode == CMD_WAIT_S_C) {
                        mSettings->cmd_mode = UDP_Server;
                        mSettings->traff_cfg.iperfw_running_mode = UDP_Server;
                    }

                    if ((mSettings->cmd_mode == TCP_Client) || (mSettings->cmd_mode == UDP_Client)) {
                        rt_kprintf("[iperfw] cmd %s conflict with -c!\n", argv[i]);
                        return CMD_ERROR;
                    }
                    RT_DEBUG_LOG(IPERFW_DEBUG, ("[iperfw_parse_cmd] -s cmd_mode %d run_mode %d\n",
                                                mSettings->cmd_mode,
                                                mSettings->traff_cfg.iperfw_running_mode));
                    break;
                case 'u':
                    if (mSettings->cmd_mode == Mode_UNKNOWN) {
                        mSettings->cmd_mode = CMD_WAIT_S_C;
                        mSettings->traff_cfg.iperfw_running_mode = UDP_Client;
                    }

                    if (mSettings->cmd_mode == TCP_Client) {
                        mSettings->cmd_mode = UDP_Client;
                        mSettings->traff_cfg.iperfw_running_mode = UDP_Client;
                    }

                    if (mSettings->cmd_mode == TCP_Server) {
                        mSettings->cmd_mode = UDP_Server;
                        mSettings->traff_cfg.iperfw_running_mode = UDP_Server;
                    }

                    if (mSettings->cmd_tcp_window_size.name != NULL) {
                        rt_kprintf("[iperfw] cmd %s conflict with %s!\n", argv[i], mSettings->cmd_tcp_window_size.name);
                        return CMD_ERROR;
                    }
                    RT_DEBUG_LOG(IPERFW_DEBUG, ("[iperfw_parse_cmd] -u cmd_mode %d run_mode %d\n",
                                                mSettings->cmd_mode,
                                                mSettings->traff_cfg.iperfw_running_mode));
                    break;
                case 'b':
                    if (mSettings->cmd_tcp_window_size.name != NULL) {
                        rt_kprintf("[iperfw] cmd %s conflict with %s!\n", argv[i], mSettings->cmd_tcp_window_size.name);
                        return CMD_ERROR;
                    }

                    if (iperfw_check_option(argc, argv, i, "-b") != 0) {
                        return CMD_ERROR;
                    }
                    mSettings->cmd_bandwidth.name = rt_strdup(argv[i]);
                    mSettings->cmd_bandwidth.val = rt_strdup(argv[i + 1]);
                    mSettings->traff_cfg.bandwidth = iperfw_byte_atoi(mSettings->cmd_bandwidth.name, argv[i + 1]);
                    if (mSettings->traff_cfg.bandwidth == 0 && argv[i + 1][0] != '0') {
                        //rt_kprintf("[iperfw] cmd %s val %s error!\n", mSettings->cmd_bandwidth.name, mSettings->cmd_bandwidth.val);
                        return CMD_ERROR;
                    }
                    RT_DEBUG_LOG(IPERFW_DEBUG, ("[iperfw_parse_cmd] cmd %s val %s\n",
                                                mSettings->cmd_bandwidth.name,
                                                mSettings->cmd_bandwidth.val));
                    i++;
                    break;
                case 'w':
                    if (mSettings->cmd_bandwidth.name != NULL) {
                        rt_kprintf("[iperfw] cmd %s conflict with %s!\n", argv[i], mSettings->cmd_bandwidth.name);
                        return CMD_ERROR;
                    }

                    if ((mSettings->cmd_mode == UDP_Client) || (mSettings->cmd_mode == UDP_Server)) {
                        rt_kprintf("[iperfw] cmd %s conflict with -u!\n", argv[i]);
                        return CMD_ERROR;
                    }

                    if (iperfw_check_option(argc, argv, i, "-w") != 0) {
                        return CMD_ERROR;
                    }
                    mSettings->cmd_tcp_window_size.name = rt_strdup(argv[i]);
                    mSettings->cmd_tcp_window_size.val = rt_strdup(argv[i + 1]);
                    mSettings->traff_cfg.tcp_window_size = iperfw_byte_atoi(mSettings->cmd_tcp_window_size.name, argv[i + 1]);
                     if (mSettings->traff_cfg.tcp_window_size == 0 && argv[i + 1][0] != '0') {
                         //rt_kprintf("[iperfw] cmd %s val %s error!\n", mSettings->cmd_tcp_window_size.name, mSettings->cmd_tcp_window_size.val);
                         return CMD_ERROR;
                     }
                    RT_DEBUG_LOG(IPERFW_DEBUG, ("[iperfw_parse_cmd] cmd %s val %s\n",
                                                mSettings->cmd_tcp_window_size.name,
                                                mSettings->cmd_tcp_window_size.val));
                    i++;
                    break;
                case 't':
                    if (iperfw_check_option(argc, argv, i, "-t") != 0) {
                        return CMD_ERROR;
                    }
                    mSettings->cmd_thread_duration.name = rt_strdup(argv[i]);
                    mSettings->cmd_thread_duration.val = rt_strdup(argv[i + 1]);
                    mSettings->traff_cfg.thread_duration = (atoi(argv[i + 1]) * IPERFW_REPORT_INTER);
                    RT_DEBUG_LOG(IPERFW_DEBUG, ("[iperfw_parse_cmd] cmd %s val %s\n",
                                                mSettings->cmd_thread_duration.name,
                                                mSettings->cmd_thread_duration.val));
                    i++;
                    break;
                default:
                    rt_kprintf("[iperfw] cmd %s unknown!\n", argv[i]);
                    return CMD_ERROR;
            }
        }
    }

    if ((mSettings->cmd_report_interval.name != RT_NULL) && (mSettings->cmd_thread_duration.name != RT_NULL)) {
        if (mSettings->traff_cfg.report_interval > mSettings->traff_cfg.thread_duration) {
            rt_kprintf("[iperfw] cmd %s mismatch with %s!\n", mSettings->cmd_report_interval.name, mSettings->cmd_thread_duration.name);
            return CMD_ERROR;
        }
    }

    if (ip_addr_isany_val(mSettings->traff_cfg.remote_ip) && ((mSettings->cmd_mode == TCP_Client) || (mSettings->cmd_mode == UDP_Client))) {
        rt_kprintf("[iperfw] missing cmd -c or -s!\n");
        return CMD_ERROR;
    }

    if (ip_addr_isany_val(mSettings->traff_cfg.host_ip)) {
        rt_kprintf("[iperfw] multi-interface detected, please bind one with -B <local_ip>\n");
        return CMD_ERROR;
    }

    return mSettings->cmd_mode;
}

