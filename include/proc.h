#ifndef PROC_H
#define PROC_H

#define NAME_LEN 64

struct proc_info {
    int           pid;
    int           ppid;
    char          name[NAME_LEN];
    char          state;          /* R S D Z T I ... */
    unsigned int  uid;
    unsigned long rss_kb;         /* physical memory in use */
    unsigned long vsz_kb;         /* virtual address space size */
    int           threads;
};

/* Fill p for one PID. Returns 0, or -1 with errno set (ENOENT = process gone). */
int  read_proc_info(int pid, struct proc_info *p);

/* Scan /proc. On success *out points to a malloc'd array (caller must free)
 * and the number of entries is returned. Returns -1 on error. */
int  list_processes(struct proc_info **out);

void print_proc_header(void);
void print_proc(const struct proc_info *p);

#endif