#include <stdio.h>
#include <string.h>
#include "mem.h"
#include "util.h"

int get_mem_info(struct mem_info *mi)
{
    char buf[8192];
    char *save = NULL;

    memset(mi, 0, sizeof(*mi));                       // start with all zeros
    if (read_file("/proc/meminfo", buf, sizeof(buf)) == -1) {
        perror("/proc/meminfo");
        return -1;
    }

    // split the text into lines, then parse "Key:   value kB"
    for (char *line = strtok_r(buf, "\n", &save); line != NULL;
         line = strtok_r(NULL, "\n", &save)) {
        char key[64];
        unsigned long val;

        if (sscanf(line, "%63[^:]: %lu", key, &val) != 2)
            continue;

        if      (strcmp(key, "MemTotal")     == 0) mi->total_kb      = val;
        else if (strcmp(key, "MemFree")      == 0) mi->free_kb       = val;
        else if (strcmp(key, "MemAvailable") == 0) mi->avail_kb      = val;
        else if (strcmp(key, "Buffers")      == 0) mi->buffers_kb    = val;
        else if (strcmp(key, "Cached")       == 0) mi->cached_kb     = val;
        else if (strcmp(key, "SwapTotal")    == 0) mi->swap_total_kb = val;
        else if (strcmp(key, "SwapFree")     == 0) mi->swap_free_kb  = val;
    }

    if (mi->total_kb == 0) {
        fprintf(stderr, "MemTotal not found in /proc/meminfo\n");
        return -1;
    }
    return 0;
}

void print_mem_info(const struct mem_info *mi)
{
    unsigned long used = mi->total_kb - mi->avail_kb;

    printf("Total        : %8lu MB\n", mi->total_kb / 1024);
    printf("Used         : %8lu MB (%.1f%%)\n", used / 1024, 100.0 * used / mi->total_kb);
    printf("Available    : %8lu MB\n", mi->avail_kb / 1024);
    printf("Free         : %8lu MB\n", mi->free_kb / 1024);
    printf("Buffers+Cache: %8lu MB\n", (mi->buffers_kb + mi->cached_kb) / 1024);
    printf("Swap used    : %8lu MB of %lu MB\n",
           (mi->swap_total_kb - mi->swap_free_kb) / 1024, mi->swap_total_kb / 1024);
}