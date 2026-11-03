#ifndef MEMORY_INFO_H
#define MEMORY_INFO_H

#include <libtuya-include/cJSON.h>

struct memory_info {
    double total_ram;
    double free_ram;
    long system_uptime;
    double cpu_usage;
};

int get_memory_info(struct memory_info *mem);
cJSON *memory_to_json(const struct memory_info *mem);

#endif
