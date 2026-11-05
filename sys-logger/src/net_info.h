#ifndef NET_INFO_H
#define NET_INFO_H

#include <net/if.h>
#include <arpa/inet.h>
#include <stdint.h>
#include <libtuya-include/cJSON.h>

#define MAX_IFACES 16

struct iface_info {
    char name[IFNAMSIZ];
    char device[IFNAMSIZ];
    char ip[INET_ADDRSTRLEN];
    char netmask[INET_ADDRSTRLEN];
    uint64_t tx_bytes, rx_bytes;
};

int get_interfaces_info(struct iface_info *out, int max, int *count);
cJSON *iface_to_json(const struct iface_info *iface);
cJSON *interfaces_to_json(const struct iface_info *ifaces, int count);

#endif
