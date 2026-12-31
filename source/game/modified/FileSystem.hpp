#pragma once

#include "ZunResult.hpp"
#include <stdint.h>
#include <cstdio>

namespace FileSystem
{
FILE *FopenUTF8(const char *filepath, const char *mode);
void CreateDir(const char *path);
uint8_t *OpenPath(const char *filepath, int isExternalResource);
int WriteDataToFile(const char *path, const void *data, std::size_t size);
} 
extern uint32_t g_LastFileSize;
extern bool g_FilesystemAvailable;
