#include<fcntl.h>
#include<unistd.h>
#include<errno.h>
#include "util.h"

long read_file(const char *path,char * buff, size_t size){
    if(size==0){
        errno = EINVAL;
        return -1;
    }
    int fd = open(path,O_RDONLY);
    if(fd==-1){
        return -1;          // caller will perror
    }
    size_t total=0;
    while(total<size-1){    // keep 1 byte for \0
        ssize_t n= read(fd,buff + total,size - 1 - total);
        if(n==-1){
            if(errno == EINTR) continue;  // as when an interrupt may occur by a signal: retry
            int saved = errno;            // after close(fd) it migh change errno
            close(fd);
            errno = saved;
            return -1;
        }    
        if(n==0){
            break;          // 0 means end of file
        }

        total += (size_t)n;
    }

    buff[total]='\0';
    close(fd);
    return (long)total;         // as IN the end it should return no. of bytes it reads 
}