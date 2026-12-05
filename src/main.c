#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>
#include "sysinfo.h"
#include "mem.h"
#include "cpu.h"
#include "proc.h"
#include "filter.h"

static void usage(const char *prog)
{
    fprintf(stderr,
        "Usage:\n"
        "  %s info                      system information\n"
        "  %s mem                       memory usage\n"
        "  %s cpu                       CPU usage (1 second sample)\n"
        "  %s ps [options]              list processes\n"
        "       --name TEXT   --state C   --user UID   --min-rss KB   --sort-mem\n"
        "  %s pid PID                   details of one process\n",
        prog, prog, prog, prog, prog);
}

/* safe string -> long; returns 0 on success */
static int parse_long(const char *s, long *out)
{
    char *end;
    errno = 0;
    long v = strtol(s, &end, 10);
    if (errno != 0 || end == s || *end != '\0' || v < 0)
        return -1;
    *out = v;
    return 0;
}

static int cmd_cpu(void)
{
    struct cpu_times a, b;

    if (read_cpu_times(&a) == -1) return 1;
    sleep(1);                                   /* let the counters move */
    if (read_cpu_times(&b) == -1) return 1;

    printf("CPUs online  : %ld\n", sysconf(_SC_NPROCESSORS_ONLN));
    printf("CPU usage    : %.1f%% (over the last 1 s)\n", cpu_usage_percent(&a, &b));
    return 0;
}

static int by_rss_desc(const void *x, const void *y)
{
    const struct proc_info *a = x, *b = y;
    if (a->rss_kb < b->rss_kb) return 1;
    if (a->rss_kb > b->rss_kb) return -1;
    return 0;
}

static int cmd_ps(int argc, char *argv[])
{
    struct filter f;
    int sort_mem = 0;
    long v;

    filter_init(&f);
    for (int i = 2; i < argc; i++) {
        if (strcmp(argv[i], "--name") == 0 && i + 1 < argc) {
            f.name = argv[++i];
        } else if (strcmp(argv[i], "--state") == 0 && i + 1 < argc && strlen(argv[i + 1]) == 1) {
            f.state = argv[++i][0];
        } else if (strcmp(argv[i], "--user") == 0 && i + 1 < argc && parse_long(argv[i + 1], &v) == 0) {
            f.uid = v; i++;
        } else if (strcmp(argv[i], "--min-rss") == 0 && i + 1 < argc && parse_long(argv[i + 1], &v) == 0) {
            f.min_rss_kb = (unsigned long)v; i++;
        } else if (strcmp(argv[i], "--sort-mem") == 0) {
            sort_mem = 1;
        } else {
            fprintf(stderr, "Unknown or incomplete option: %s\n", argv[i]);
            usage(argv[0]);
            return 1;
        }
    }

    struct proc_info *list = NULL;
    int n = list_processes(&list);
    if (n == -1)
        return 1;

    if (sort_mem)
        qsort(list, (size_t)n, sizeof(*list), by_rss_desc);

    int shown = 0;
    print_proc_header();
    for (int i = 0; i < n; i++) {
        if (filter_match(&f, &list[i])) {
            print_proc(&list[i]);
            shown++;
        }
    }
    printf("\n%d of %d processes shown\n", shown, n);

    free(list);                                 /* every malloc needs a free */
    return 0;
}

static int cmd_pid(int argc, char *argv[])
{
    long pid;
    struct proc_info p;

    if (argc < 3 || parse_long(argv[2], &pid) == -1 || pid == 0) {
        fprintf(stderr, "pid: give a positive number\n");
        return 1;
    }
    if (read_proc_info((int)pid, &p) == -1) {
        if (errno == ENOENT)
            fprintf(stderr, "No process with PID %ld\n", pid);
        else
            perror("read_proc_info");
        return 1;
    }
    printf("PID          : %d\n", p.pid);
    printf("Name         : %s\n", p.name);
    printf("State        : %c\n", p.state);
    printf("Parent PID   : %d\n", p.ppid);
    printf("UID          : %u\n", p.uid);
    printf("Threads      : %d\n", p.threads);
    printf("RSS          : %lu KB (physical memory in use)\n", p.rss_kb);
    printf("VSZ          : %lu KB (virtual address space)\n", p.vsz_kb);
    return 0;
}

int main(int argc, char *argv[])
{
    if (argc < 2) { usage(argv[0]); return 1; }

    if (strcmp(argv[1], "info") == 0) {
        struct sys_info si;
        if (get_sys_info(&si) == -1) return 1;
        print_sys_info(&si);
        return 0;
    }
    if (strcmp(argv[1], "mem") == 0) {
        struct mem_info mi;
        if (get_mem_info(&mi) == -1) return 1;
        print_mem_info(&mi);
        return 0;
    }
    if (strcmp(argv[1], "cpu") == 0) return cmd_cpu();
    if (strcmp(argv[1], "ps")  == 0) return cmd_ps(argc, argv);
    if (strcmp(argv[1], "pid") == 0) return cmd_pid(argc, argv);

    usage(argv[0]);
    return 1;
}