#pragma once

#include "types.h"

#include <fcntl.h>
#include <sys/mman.h>

struct FileContent {
    void *data;
    u64 size;
};

FileContent map_file(const char *path);
void overwrite_file(const char *path, void *data, u64 size);
