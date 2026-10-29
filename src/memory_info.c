#include <sys/sysinfo.h>
#include "lg_error.h"
#include "cpu_info.h"
#include "memory_info.h"

static void add_property(cJSON *root, const char *id, double value)
{
    cJSON *prop = cJSON_AddObjectToObject(root, id);
    cJSON_AddNumberToObject(prop, "value", value);
}

int get_memory_info(struct memory_info *mem){
    struct sysinfo info;
    if(sysinfo(&info) != 0){
        return LG_SSL_ERROR_SYSCALL;
    }

    mem->total_ram = (double)info.totalram * info.mem_unit;
    mem->free_ram = (double)info.freeram  * info.mem_unit;
    mem->system_uptime = info.uptime;

    if(get_cpu_usage(&mem->cpu_usage) != LG_SUCCESS){
        return LG_FREAD_ERROR;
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
