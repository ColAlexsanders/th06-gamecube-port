#ifndef PLATFORM_UTILS_H
#define PLATFORM_UTILS_H

#ifdef __cplusplus
extern "C" {
#endif

void platform_debugPrint(const char *message);
int platform_initFilesystem(void);
int platform_setWorkingDirectory(const char *path);

#ifdef __cplusplus
}
#endif

#endif
