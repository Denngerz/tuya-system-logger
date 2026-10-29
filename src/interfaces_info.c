#include "interfaces_info.h"

int get_interfaces(struct iface_info *out, int max, int *count){
    for(struct ifaddrs *ifa = addrs; ifa != NULL; ifa = ifa->ifa_next){
        if(ifa->ifa_addr == NULL)                  continue;
        if(ifa->ifa_addr->sa_family != AF_INET)    continue;
        if(ifa->ifa_flags & IFF_LOOPBACK)          continue;

        struct iface_info info = {0};
        snprintf(info.name, sizeof(info.name), "%s", ifa->ifa_name);
        inet_ntop(AF_INET, &((struct sockaddr_in *)ifa->ifa_addr)->sin_addr,    info.ip,      sizeof(info.ip));
        inet_ntop(AF_INET, &((struct sockaddr_in *)ifa->ifa_netmask)->sin_addr, info.netmask, sizeof(info.netmask));

        struct rtnl_link_stats *stats = find_stats(addrs, ifa->ifa_name);
        info.tx_bytes = stats ? stats->tx_bytes : 0;
        info.rx_bytes = stats ? stats->rx_bytes : 0;

        cJSON *iface = iface_to_json(&info);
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
}