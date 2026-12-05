#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>
#include <dirent.h>
#include "proc.h"
#include "util.h"

static int is_pid(const char *name)
{
    if (*name == '\0')
        return 0;
    for (; *name != '\0'; name++)
        if (!isdigit((unsigned char)*name))
            return 0;
    return 1;
}

/* /proc/PID/stat looks like: "1234 (bash) S 1000 ..."
 * The name can contain spaces or ')' so we use the LAST ')'. */
static int parse_stat(int pid, struct proc_info *p)
{
    char path[64], buf[1024];

    snprintf(path, sizeof(path), "/proc/%d/stat", pid);
    if (read_file(path, buf, sizeof(buf)) == -1)
        return -1;

    char *l = strchr(buf, '(');
    char *r = strrchr(buf, ')');
    if (l == NULL || r == NULL || r < l) { errno = EINVAL; return -1; }

    size_t len = (size_t)(r - l - 1);
    if (len >= NAME_LEN)
        len = NAME_LEN - 1;
    memcpy(p->name, l + 1, len);
    p->name[len] = '\0';

    if (sscanf(r + 2, "%c %d", &p->state, &p->ppid) != 2) { errno = EINVAL; return -1; }
    return 0;
}

/* /proc/PID/status has "Key:\tvalue" lines: VmRSS, VmSize, Threads, Uid */
static int parse_status(int pid, struct proc_info *p)
{
    char path[64], buf[4096];
    char *save = NULL;

    snprintf(path, sizeof(path), "/proc/%d/status", pid);
    if (read_file(path, buf, sizeof(buf)) == -1)
        return -1;

    for (char *line = strtok_r(buf, "\n", &save); line != NULL;
         line = strtok_r(NULL, "\n", &save)) {
        char key[32];
        unsigned long val;

        if (sscanf(line, "%31[^:]: %lu", key, &val) != 2)
            continue;
        if      (strcmp(key, "VmRSS")   == 0) p->rss_kb  = val;
        else if (strcmp(key, "VmSize")  == 0) p->vsz_kb  = val;
        else if (strcmp(key, "Threads") == 0) p->threads = (int)val;
        else if (strcmp(key, "Uid")     == 0) p->uid     = (unsigned int)val;
    }
    return 0;
}

int read_proc_info(int pid, struct proc_info *p)
{
    memset(p, 0, sizeof(*p));     /* kernel threads have no VmRSS: stays 0 */
    p->pid = pid;
    if (parse_stat(pid, p) == -1)
        return -1;
    if (parse_status(pid, p) == -1)
        return -1;
    return 0;
}

int list_processes(struct proc_info **out)
{
    DIR *dir = opendir("/proc");
    if (dir == NULL) {
        perror("opendir /proc");
        return -1;
    }

    int count = 0, cap = 256;
    struct proc_info *arr = malloc(cap * sizeof(*arr));
    if (arr == NULL) {
        perror("malloc");
        closedir(dir);
        return -1;
    }

    struct dirent *ent;
    while ((ent = readdir(dir)) != NULL) {
        if (!is_pid(ent->d_name))
            continue;

        if (count == cap) {                       /* array full: double it */
            cap *= 2;
            struct proc_info *tmp = realloc(arr, cap * sizeof(*arr));
            if (tmp == NULL) {                    /* keep old block to free it */
                perror("realloc");
                free(arr);
                closedir(dir);
                return -1;
            }
            arr = tmp;
        }

        int pid = atoi(ent->d_name);
        if (read_proc_info(pid, &arr[count]) == -1)
            continue;     /* ENOENT: exited during scan; EACCES: not allowed. Skip. */
        count++;
    }

    closedir(dir);
    *out = arr;
    return count;
}

void print_proc_header(void)
{
    printf("%7s %7s %-2s %6s %10s %10s %4s  %s\n",
           "PID", "PPID", "S", "UID", "RSS(KB)", "VSZ(KB)", "THR", "NAME");
}

void print_proc(const struct proc_info *p)
{
    printf("%7d %7d %-2c %6u %10lu %10lu %4d  %s\n",
           p->pid, p->ppid, p->state, p->uid, p->rss_kb, p->vsz_kb, p->threads, p->name);
}