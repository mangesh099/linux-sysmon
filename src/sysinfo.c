#include <stdio.h>
#include <sys/utsname.h>     // uname()
#include "sysinfo.h"
#include "util.h"

int get_sys_info(struct sys_info *si)
{
    struct utsname u;
    char buf[256];
    double up;

    if (uname(&u) == -1) { perror("uname"); return -1; }       // a real syscall
    snprintf(si->hostname, sizeof(si->hostname), "%s", u.nodename);
    snprintf(si->kernel,   sizeof(si->kernel),   "%s", u.release);
    snprintf(si->machine,  sizeof(si->machine),  "%s", u.machine);

    if (read_file("/proc/uptime", buf, sizeof(buf)) == -1) { perror("/proc/uptime"); return -1; }
    if (sscanf(buf, "%lf", &up) != 1) { fprintf(stderr, "bad /proc/uptime\n"); return -1; }
    si->uptime_sec = (long)up;

    if (read_file("/proc/loadavg", buf, sizeof(buf)) == -1) { perror("/proc/loadavg"); return -1; }
    if (sscanf(buf, "%lf %lf %lf %d/%d", &si->load1, &si->load5, &si->load15,
               &si->procs_running, &si->procs_total) != 5) {
        fprintf(stderr, "bad /proc/loadavg\n");
        return -1;
    }
    return 0;
}

void print_sys_info(const struct sys_info *si)
{
    long d = si->uptime_sec / 86400;
    long h = (si->uptime_sec % 86400) / 3600;
    long m = (si->uptime_sec % 3600) / 60;

    printf("Hostname     : %s\n", si->hostname);
    printf("Kernel       : %s (%s)\n", si->kernel, si->machine);
    printf("Uptime       : %ld days %ld h %ld min\n", d, h, m);
    printf("Load average : %.2f %.2f %.2f (1, 5, 15 min)\n", si->load1, si->load5, si->load15);
    printf("Tasks        : %d running / %d total\n", si->procs_running, si->procs_total);
}