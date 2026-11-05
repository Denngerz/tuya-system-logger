#include <libubox/blobmsg.h>
#include <libubus.h>
#include <string.h>
#include <syslog.h>
#include "lg_error.h"
#include "cpu_info.h"
#include "memory_info.h"
#include "ubus_connection.h"

enum { INFO_UPTIME, INFO_MEMORY, __INFO_MAX };
static const struct blobmsg_policy info_policy[] = {
    [INFO_UPTIME] = { .name = "uptime", .type = BLOBMSG_TYPE_INT32 },
    [INFO_MEMORY] = { .name = "memory", .type = BLOBMSG_TYPE_TABLE },
};

enum { MEM_TOTAL, MEM_FREE, __MEM_MAX };
static const struct blobmsg_policy mem_policy[] = {
    [MEM_TOTAL] = { .name = "total", .type = BLOBMSG_TYPE_INT64 },
    [MEM_FREE]  = { .name = "free",  .type = BLOBMSG_TYPE_INT64 },
};

static void info_cb(struct ubus_request *req, int type, struct blob_attr *msg)
{
    (void)type;
    struct blob_attr *tb[__INFO_MAX], *mem[__MEM_MAX];

    blobmsg_parse(info_policy, __INFO_MAX, tb, blob_data(msg), blob_len(msg));
    if (!tb[INFO_UPTIME] || !tb[INFO_MEMORY]){
        return;
    }

    blobmsg_parse(mem_policy, __MEM_MAX, mem, blobmsg_data(tb[INFO_MEMORY]), blobmsg_data_len(tb[INFO_MEMORY]));

    if (!mem[MEM_TOTAL] || !mem[MEM_FREE]){
        return;
    }

    struct memory_info *out = req->priv;
    
    out->total_ram = (double)blobmsg_get_u64(mem[MEM_TOTAL]);
    out->free_ram = (double)blobmsg_get_u64(mem[MEM_FREE]);
    out->system_uptime = blobmsg_get_u32(tb[INFO_UPTIME]);
}

static void add_property(cJSON *root, const char *id, double value)
{
    cJSON *prop = cJSON_AddObjectToObject(root, id);
    cJSON_AddNumberToObject(prop, "value", value);
}

int get_memory_info(struct memory_info *mem){
    if(mem == NULL){
        syslog(LOG_ERR, "get_memory_info: mem is NULL");
        return LG_BAD_FUNC_ARG;
    }

    struct ubus_context *ctx = ubus_conn_get();
    uint32_t id;

    memset(mem, 0, sizeof(*mem));
    if (ctx == NULL){
        syslog(LOG_ERR, "ubus: not connected");
        return LG_UBUS_CONNECT_ERROR;
    }

    int rc = ubus_lookup_id(ctx, "system", &id);
    if (rc != 0){
        syslog(LOG_ERR, "ubus: object 'system' not found: %s", ubus_strerror(rc));
        return LG_UBUS_LOOKUP_ERROR;
    }

    rc = ubus_invoke(ctx, id, "info", NULL, info_cb, mem, 3000);
    if (rc != 0){
        syslog(LOG_ERR, "ubus: 'system info' call failed: %s", ubus_strerror(rc));
        return LG_UBUS_INVOKE_ERROR;
    }

    if (mem->total_ram == 0){
        syslog(LOG_ERR, "ubus: 'system info' reply has no uptime/memory fields");
        return LG_UBUS_PARSE_ERROR;
    }

    rc = get_cpu_usage(&mem->cpu_usage);
    if(rc != LG_SUCCESS){
        return rc;
    }

    return LG_SUCCESS;
}

cJSON *memory_to_json(const struct memory_info *mem){
    cJSON *root = cJSON_CreateObject();
    if(root == NULL){
        return NULL;
    }

    add_property(root, "total_ram",  mem->total_ram);
    add_property(root, "free_ram",   mem->free_ram);
    add_property(root, "sys_uptime", mem->system_uptime);
    add_property(root, "cpu_usage",  mem->cpu_usage);

    return root;
}
