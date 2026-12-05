#ifndef MEM_H
#define MEM_H

struct mem_info {
    unsigned long total_kb, free_kb, avail_kb;
    unsigned long buffers_kb, cached_kb;
    unsigned long swap_total_kb, swap_free_kb;
};

int  get_mem_info(struct mem_info *mi);
void print_mem_info(const struct mem_info *mi);

#endif