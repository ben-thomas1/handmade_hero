#include "file.h"

#include <cstdlib>
#include <cstring>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/mman.h>


FileContent
map_file(const char *path)
{
    i32 fd = open(path, O_RDONLY);
    if (fd == -1) exit(EXIT_FAILURE);
    struct stat st;
    fstat(fd, &st);
    u64 size = (u64)st.st_size;
    if (size == 0) exit(EXIT_FAILURE);
    void *data = mmap(nullptr, size, PROT_READ, MAP_PRIVATE, fd, 0);
    close(fd);
    return (FileContent){data, size};
}

FileContent
read_file(const char *path)
{
    FileContent fc = map_file(path);
    void *data = malloc(fc.size);
    memcpy(data, fc.data, fc.size);
    munmap(fc.data, fc.size);
    fc.data = data;
    return fc;
}

void
overwrite_file(const char *path, void *bytes, u64 size)
{
    i32 fd = open(path, O_RDWR | O_CREAT | O_TRUNC, 0644);
    ftruncate(fd, (i64)size);
    void *data = mmap(nullptr, size, PROT_WRITE, MAP_SHARED, fd, 0);
    close(fd);
    memcpy(data, bytes, size);
    munmap(data, size);
}
