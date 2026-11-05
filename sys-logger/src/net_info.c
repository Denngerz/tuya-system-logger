#include <string.h>
#include <stdio.h>
#include <syslog.h>
#include <arpa/inet.h>
#include <net/if.h>
#include <libubox/blobmsg.h>
#include <libubus.h>
#include "lg_error.h"
#include "net_info.h"
#include "ubus_connection.h"

struct iface_list { struct iface_info *items; int max; int count; };

// NAME & IP ADDR & IP MASK
enum { DUMP_IFACES, __DUMP_MAX };
static const struct blobmsg_policy dump_policy[] = {
    [DUMP_IFACES] = { .name = "interface",  .type = BLOBMSG_TYPE_ARRAY  },
};

enum { IF_NAME, IF_DEV, IF_UP, IF_IPV4, __IF_MAX };
static const struct blobmsg_policy if_policy[] = {
    [IF_NAME] = { .name = "interface",     .type = BLOBMSG_TYPE_STRING },
    [IF_DEV]  = { .name = "l3_device",     .type = BLOBMSG_TYPE_STRING },
    [IF_UP]   = { .name = "up",            .type = BLOBMSG_TYPE_BOOL   },
    [IF_IPV4] = { .name = "ipv4-address",  .type = BLOBMSG_TYPE_ARRAY  },
};

enum { IP_ADDR, IP_MASK, __IP_MAX };
static const struct blobmsg_policy ip_policy[] = {
    [IP_ADDR] = { .name = "address",  .type = BLOBMSG_TYPE_STRING },
    [IP_MASK] = { .name = "mask",     .type = BLOBMSG_TYPE_INT32  },
};

// TX & RX
enum { DVC_STAT, __DVC_MAX };
static const struct blobmsg_policy dvc_policy[] = {
    [DVC_STAT] = { .name = "statistics",  .type = BLOBMSG_TYPE_TABLE },
};

enum { STAT_TX, STAT_RX, __STAT_MAX };
static const struct blobmsg_policy stat_policy[] = {
    [STAT_TX] = { .name = "tx_bytes",  .type = BLOBMSG_TYPE_INT64  },
    [STAT_RX] = { .name = "rx_bytes",  .type = BLOBMSG_TYPE_INT64  },
};

static void status_cb(struct ubus_request *req, int type, struct blob_attr *msg){
    (void)type;
    struct blob_attr *dvc[__DVC_MAX], *stat[__STAT_MAX];

    blobmsg_parse(dvc_policy, __DVC_MAX, dvc, blob_data(msg), blob_len(msg));
    if(!dvc[DVC_STAT]){
        return;
    }

    blobmsg_parse(stat_policy, __STAT_MAX, stat, blobmsg_data(dvc[DVC_STAT]), blobmsg_data_len(dvc[DVC_STAT]));
    if(!stat[STAT_TX] || !stat[STAT_RX]){
        return;
    }

    struct iface_info *info = req->priv;

    info->tx_bytes = blobmsg_get_u64(stat[STAT_TX]);
    info->rx_bytes = blobmsg_get_u64(stat[STAT_RX]);
}

static void dump_cb(struct ubus_request *req, int type, struct blob_attr *msg)
{
    (void)type;
    struct blob_attr *dump[__DUMP_MAX], *infc[__IF_MAX], *ipv4[__IP_MAX];

    struct blob_attr *cur, *ipcur;
    size_t rem, iprem;

    struct iface_list *list = req->priv;

    blobmsg_parse(dump_policy, __DUMP_MAX, dump, blob_data(msg), blob_len(msg));

    blobmsg_for_each_attr(cur, dump[DUMP_IFACES], rem) {
        blobmsg_parse(if_policy, __IF_MAX, infc, blobmsg_data(cur), blobmsg_data_len(cur));
        if (!infc[IF_NAME] || !infc[IF_DEV] || !infc[IF_IPV4]){
            continue;
        }

        if (strcmp(blobmsg_get_string(infc[IF_DEV]), "lo") == 0){
            continue;
        }

        blobmsg_for_each_attr(ipcur, infc[IF_IPV4], iprem){
            blobmsg_parse(ip_policy, __IP_MAX, ipv4, blobmsg_data(ipcur), blobmsg_data_len(ipcur));
            if(!ipv4[IP_ADDR] || !ipv4[IP_MASK]){
                continue;
            }

            if (list->count >= list->max){
                continue;
            }

            struct iface_info *info = &list->items[list->count];
            memset(info, 0, sizeof(*info));

            // NAME & IP ADDR & AP MASK
            snprintf(info->name, sizeof(info->name), "%s", blobmsg_get_string(infc[IF_NAME]));
            snprintf(info->ip, sizeof(info->ip), "%s", blobmsg_get_string(ipv4[IP_ADDR]));
            snprintf(info->device, sizeof(info->device), "%s", blobmsg_get_string(infc[IF_DEV]));
            
            uint32_t prefix = blobmsg_get_u32(ipv4[IP_MASK]);
            if (prefix > 32){
                continue;
            }

            uint32_t mask = htonl(prefix ? (~0u << (32 - prefix)) : 0);
            inet_ntop(AF_INET, &mask, info->netmask, sizeof(info->netmask));

            list->count++;
        }
    }
}

int get_interfaces_info(struct iface_info *out, int max, int *count){
    if(out == NULL || count == NULL){
        syslog(LOG_ERR, "get_interfaces_info: out or count is NULL");
        return LG_BAD_FUNC_ARG;
    }

    struct ubus_context *ctx = ubus_conn_get();
    uint32_t id;

    struct iface_list list = { .items = out, .max = max, .count = 0 };

    memset(out, 0, sizeof(*out));
    if (ctx == NULL){
        syslog(LOG_ERR, "ubus: not connected");
        return LG_UBUS_CONNECT_ERROR;
    }

    int rc = ubus_lookup_id(ctx, "network.interface", &id);
    if (rc != 0){
        syslog(LOG_ERR, "ubus: object 'network.interface' not found: %s", ubus_strerror(rc));
        return LG_UBUS_LOOKUP_ERROR;
    }

    rc = ubus_invoke(ctx, id, "dump", NULL, dump_cb, &list, 3000);
    if (rc != 0){
        syslog(LOG_ERR, "ubus: 'network.interface dump' call failed: %s", ubus_strerror(rc));
        return LG_UBUS_INVOKE_ERROR;
    }

    // TX & RX 
    rc = ubus_lookup_id(ctx, "network.device", &id);
    if (rc != 0){
        syslog(LOG_ERR, "ubus: object 'network.device' not found: %s", ubus_strerror(rc));
        return LG_UBUS_LOOKUP_ERROR;
    }

    struct blob_buf b = {0};
    for(int i = 0; i < list.count; i++){
        blob_buf_init(&b, 0);
        blobmsg_add_string(&b, "name", out[i].device);

        rc = ubus_invoke(ctx, id, "status", b.head, status_cb, &out[i], 3000);
        if (rc != 0){
            syslog(LOG_WARNING, "ubus: 'network.device status' for %s failed: %s, rx/tx set to 0",
                   out[i].device, ubus_strerror(rc));
        }
    }

    blob_buf_free(&b);

    *count = list.count;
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
