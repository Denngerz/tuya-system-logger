#include <stdlib.h>
#include <stdio.h>
#include <signal.h>
#include <sys/sysinfo.h>
#include <syslog.h>
#include <string.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <ifaddrs.h>
#include <arpa/inet.h>
#include <net/if.h>
#include <linux/if_link.h>
#include "logger_loop.h"
#include "helper_functions.h"
#include "cpu_info.h"
#include "tuya_client.h"
#include "cJSON.h"

#define DELAY_MS 1000.0

static volatile sig_atomic_t stop_requested = 0;

static void handle_stop_signal(int signo){
    (void)signo;
    stop_requested = 1;
}

static void add_property(cJSON *root, const char *id, double value)
{
    cJSON *prop = cJSON_AddObjectToObject(root, id);
    cJSON_AddNumberToObject(prop, "value", value);
}

int register_signal_handlers(void){
    struct sigaction sa = {0};
    sa.sa_handler = handle_stop_signal;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;

    if(sigaction(SIGINT, &sa, NULL) == -1 || sigaction(SIGTERM, &sa, NULL) == -1 || sigaction(SIGQUIT, &sa, NULL) == -1){
        perror("register_signal_handlers: sigaction");
        return LG_SIGACT_ERROR;
    }

    return LG_SUCCESS;
}

static struct rtnl_link_stats *find_stats(struct ifaddrs *addrs, const char *name)
{
    for(struct ifaddrs *ifa = addrs; ifa != NULL; ifa = ifa->ifa_next){
        if(ifa->ifa_addr && ifa->ifa_addr->sa_family == AF_PACKET &&
           ifa->ifa_data && strcmp(ifa->ifa_name, name) == 0)
            return ifa->ifa_data;
    }
    return NULL;
}

static int report_to_tuya(struct sysinfo *info, double cpu_usage, struct ifaddrs *addrs){
    cJSON *root = cJSON_CreateObject();
    if(root == NULL){
        return LG_MEMORY_E;
    }

    add_property(root, "total_ram",  (double)info->totalram * info->mem_unit);
    add_property(root, "free_ram",   (double)info->freeram  * info->mem_unit);
    add_property(root, "sys_uptime", info->uptime);
    add_property(root, "cpu_usage",  cpu_usage);

    cJSON *list = cJSON_CreateArray();
    if(list == NULL){
        cJSON_Delete(root);
        return LG_MEMORY_E;
    }

    for(struct ifaddrs *ifa = addrs; ifa != NULL; ifa = ifa->ifa_next){
        if(ifa->ifa_addr == NULL)                  continue;
        if(ifa->ifa_addr->sa_family != AF_INET)    continue;
        if(ifa->ifa_flags & IFF_LOOPBACK)          continue;

        char ip[INET_ADDRSTRLEN], mask[INET_ADDRSTRLEN];
        inet_ntop(AF_INET, &((struct sockaddr_in *)ifa->ifa_addr)->sin_addr,    ip,   sizeof(ip));
        inet_ntop(AF_INET, &((struct sockaddr_in *)ifa->ifa_netmask)->sin_addr, mask, sizeof(mask));

        struct rtnl_link_stats *stats = find_stats(addrs, ifa->ifa_name);

        cJSON *iface = cJSON_CreateObject();
        cJSON_AddStringToObject(iface, "name", ifa->ifa_name);
        cJSON_AddStringToObject(iface, "ip", ip);
        cJSON_AddStringToObject(iface, "netmask", mask);
        cJSON_AddNumberToObject(iface, "tx_bytes", stats ? stats->tx_bytes : 0);
        cJSON_AddNumberToObject(iface, "rx_bytes", stats ? stats->rx_bytes : 0);

        char *iface_str = cJSON_PrintUnformatted(iface);
        if(iface_str != NULL){
            cJSON_AddItemToArray(list, cJSON_CreateString(iface_str));
            cJSON_free(iface_str);
        }
        cJSON_Delete(iface);
    }

    cJSON *prop = cJSON_AddObjectToObject(root, "network_interfaces");
    cJSON_AddItemToObject(prop, "value", list);

    char *json = cJSON_PrintUnformatted(root);
    if(json == NULL){
        cJSON_Delete(root);
        return LG_MEMORY_E;
    }
    int ret = tuya_client_report(json);

    cJSON_free(json);
    cJSON_Delete(root);

    return ret;
}

int try_log_shot(double *last_shot_time) {
    if(last_shot_time == NULL){
        return LG_BAD_FUNC_ARG;
    }

    double current_time = get_current_time_ms();
    
    if (current_time - *last_shot_time >= DELAY_MS) {
        struct sysinfo *info = malloc(sizeof(struct sysinfo));
        if(info == NULL){
            return LG_MEMORY_E;
        }

        if(sysinfo(info) != 0){
            free(info);
            return LG_SSL_ERROR_SYSCALL;
        }

        double cpu_usage = 0;
        if(get_cpu_usage(&cpu_usage) != LG_SUCCESS){
            free(info);
            return LG_FREAD_ERROR;
        }

        struct ifaddrs *addrs = NULL;
        if(getifaddrs(&addrs) != 0){
            free(info);
            return LG_SSL_ERROR_SYSCALL;
        }
        int report_result = report_to_tuya(info, cpu_usage, addrs);

        free(info);
        freeifaddrs(addrs);

        *last_shot_time = current_time;
        return report_result;
    }

    return LG_NOT_READY_ERROR;
}

uint8_t get_is_stop_requested(){
    return stop_requested;
}