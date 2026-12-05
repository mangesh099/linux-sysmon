#include <string.h>
#include "filter.h"

void filter_init(struct filter *f)
{
    f->name = NULL;
    f->state = 0;
    f->uid = -1;
    f->min_rss_kb = 0;
}

/* returns 1 if the process passes EVERY rule, else 0 */
int filter_match(const struct filter *f, const struct proc_info *p)
{
    if (f->name != NULL && strstr(p->name, f->name) == NULL) return 0;
    if (f->state != 0 && p->state != f->state)               return 0;
    if (f->uid >= 0 && (long)p->uid != f->uid)               return 0;
    if (p->rss_kb < f->min_rss_kb)                           return 0;
    return 1;
}