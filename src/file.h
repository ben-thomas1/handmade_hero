#pragma once

#include "types.h"


struct FileContent {
    void *data;
    u64 size;
};

/// Release with munmap(fc.data, fc.size)
FileContent map_file(const char *path);

/// Release with free(fc.data)
FileContent read_file(const char *path);

void overwrite_file(const char *path, void *data, u64 size);
