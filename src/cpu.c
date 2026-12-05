#include <stdio.h>
#include "cpu.h"
#include "util.h"

int read_cpu_times(struct cpu_times *t)
{
    char buf[8192];

    if (read_file("/proc/stat", buf, sizeof(buf)) == -1) {
        perror("/proc/stat");
        return -1;
    }
    /* first line: "cpu  user nice system idle iowait irq softirq steal ..." */
    if (sscanf(buf, "cpu %llu %llu %llu %llu %llu %llu %llu %llu",
               &t->user, &t->nice, &t->system, &t->idle,
               &t->iowait, &t->irq, &t->softirq, &t->steal) != 8) {
        fprintf(stderr, "bad /proc/stat format\n");
        return -1;
    }
    return 0;
}

static unsigned long long busy_of(const struct cpu_times *t)
{
    return t->user + t->nice + t->system + t->irq + t->softirq + t->steal;
}

static unsigned long long idle_of(const struct cpu_times *t)
{
    return t->idle + t->iowait;
}

double cpu_usage_percent(const struct cpu_times *a, const struct cpu_times *b)
{
    unsigned long long busy  = busy_of(b) - busy_of(a);
    unsigned long long total = busy + (idle_of(b) - idle_of(a));

    if (total == 0)
        return 0.0;               /* no ticks passed: avoid divide by zero */
    return 100.0 * (double)busy / (double)total;
}