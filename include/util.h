#ifndef UTIL_H      // include guard stops this file using twice 
#define UTIL_H
#include<stddef.h>  // for size_t

//read a small file like (proc/...) into buf,always terminated at '\0'
long read_file(const char *path,char* buff,size_t size);

#endif