#ifndef CPU_H
#define CPU_H

struct cpu_times {
    unsigned long long user, nice, system, idle, iowait, irq, softirq, steal;
};

int    read_cpu_times(struct cpu_times *t);
double cpu_usage_percent(const struct cpu_times *before, const struct cpu_times *after);

#endif