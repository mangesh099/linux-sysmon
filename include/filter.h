#ifndef FILTER_H
#define FILTER_H

#include "proc.h"

struct filter {
    const char   *name;         /* substring to match, NULL = any */
    char          state;        /* 'R', 'S' ... or 0 = any */
    long          uid;          /* -1 = any */
    unsigned long min_rss_kb;   /* 0 = any */
};

void filter_init(struct filter *f);
int  filter_match(const struct filter *f, const struct proc_info *p);

#endif