#include <syslog.h>
#include <string.h>
#include <errno.h>
#include <stdio.h>
#include "lg_error.h"
#include "cpu_info.h"

static unsigned long long prev_idle = 0, prev_total = 0;

int get_cpu_usage(double *cpu_usage){
    FILE *cpu_info = fopen("/proc/stat", "r");
    if(cpu_info == NULL){
        syslog(LOG_ERR, "fopen /proc/stat: %s", strerror(errno));
        return LG_BAD_PATH_ERROR;
    }

    unsigned long long user, nice, system, idle, iowait, irq, softirq, steal;
    if(fscanf(cpu_info, "cpu %llu %llu %llu %llu %llu %llu %llu %llu",
        &user, &nice, &system, &idle, &iowait, &irq, &softirq, &steal) != 8){
        syslog(LOG_ERR, "/proc/stat: unexpected format, can't read CPU counters");
        fclose(cpu_info);
        return LG_FREAD_ERROR;
    }
    fclose(cpu_info);

    unsigned long long idle_time  = idle + iowait;
    unsigned long long total_time = user + nice + system + idle + iowait + irq + softirq + steal;

    unsigned long long idle_diff  = idle_time  - prev_idle;
    unsigned long long total_diff = total_time - prev_total;

    prev_idle  = idle_time;
    prev_total = total_time;

    if(total_diff == 0){
        return LG_NOT_READY_ERROR;
    }

    *cpu_usage = 100.0 * (double)(total_diff - idle_diff) / (double)total_diff;

    return LG_SUCCESS;
}