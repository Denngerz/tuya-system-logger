#include <string.h>
#include <stdio.h>
#include <ifaddrs.h>
#include <linux/if_link.h>
#include <arpa/inet.h>
#include <net/if.h>
#include "lg_error.h"
#include "net_info.h"

static struct rtnl_link_stats *find_stats(struct ifaddrs *addrs, const char *name)
{
    for(struct ifaddrs *ifa = addrs; ifa != NULL; ifa = ifa->ifa_next){
        if(ifa->ifa_addr && ifa->ifa_addr->sa_family == AF_PACKET &&
           ifa->ifa_data && strcmp(ifa->ifa_name, name) == 0)
            return ifa->ifa_data;
    }
    return NULL;
}

int get_interfaces_info(struct iface_info *out, int max, int *count){
    if(out == NULL || count == NULL){
        return LG_BAD_FUNC_ARG;
    }

    struct ifaddrs *addrs = NULL;
    if(getifaddrs(&addrs) != 0){
        return LG_SSL_ERROR_SYSCALL;
    }

    int n = 0;
    for(struct ifaddrs *ifa = addrs; ifa != NULL && n < max; ifa = ifa->ifa_next){
        if(ifa->ifa_addr == NULL)                  continue;
        if(ifa->ifa_addr->sa_family != AF_INET)    continue;
        if(ifa->ifa_flags & IFF_LOOPBACK)          continue;

        struct iface_info *info = &out[n];
        memset(info, 0, sizeof(*info));
        snprintf(info->name, sizeof(info->name), "%s", ifa->ifa_name);
        inet_ntop(AF_INET, &((struct sockaddr_in *)ifa->ifa_addr)->sin_addr,    info->ip,      sizeof(info->ip));
        inet_ntop(AF_INET, &((struct sockaddr_in *)ifa->ifa_netmask)->sin_addr, info->netmask, sizeof(info->netmask));

        struct rtnl_link_stats *stats = find_stats(addrs, ifa->ifa_name);
        info->tx_bytes = stats ? stats->tx_bytes : 0;
        info->rx_bytes = stats ? stats->rx_bytes : 0;

        n++;
    }

    freeifaddrs(addrs);
    *count = n;
    return LG_SUCCESS;
}

cJSON *iface_to_json(const struct iface_info *info_struct){
    cJSON *iface = cJSON_CreateObject();
    if(iface == NULL){
        return NULL;
    }
    cJSON_AddStringToObject(iface, "name", info_struct->name);
    cJSON_AddStringToObject(iface, "ip", info_struct->ip);
    cJSON_AddStringToObject(iface, "netmask", info_struct->netmask);
    cJSON_AddNumberToObject(iface, "tx_bytes", info_struct->tx_bytes);
    cJSON_AddNumberToObject(iface, "rx_bytes", info_struct->rx_bytes);
    return iface;
}

cJSON *interfaces_to_json(const struct iface_info *ifaces, int count){
    cJSON *list = cJSON_CreateArray();
    if(list == NULL){
        return NULL;
    }

    for(int i = 0; i < count; i++){
        cJSON *iface = iface_to_json(&ifaces[i]);
        if(iface == NULL){
            continue;
        }

        char *iface_str = cJSON_PrintUnformatted(iface);
        if(iface_str != NULL){
            cJSON_AddItemToArray(list, cJSON_CreateString(iface_str));
            cJSON_free(iface_str);
        }
        cJSON_Delete(iface);
    }

    return list;
}
