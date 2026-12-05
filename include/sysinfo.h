#ifndef SYSINFO_H
#define SYSINFO_H

struct sys_info {
    char   hostname[65];
    char   kernel[65];
    char   machine[65];
    long   uptime_sec;
    double load1, load5, load15;
    int    procs_running, procs_total;
};

int  get_sys_info(struct sys_info *si);          // fills the struct, 0 or -1
void print_sys_info(const struct sys_info *si);  // only prints

#endif