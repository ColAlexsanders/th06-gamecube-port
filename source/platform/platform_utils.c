#include "platform_utils.h"

#include <fat.h>
#include <ogc/system.h>
#include <unistd.h>

void platform_debugPrint(const char *message)
{
    SYS_Report(message);
}

int platform_initFilesystem(void)
{
    return fatInitDefault() ? 1 : 0;
}

int platform_setWorkingDirectory(const char *path)
{
    if (path == NULL)
    {
        return 0;
    }

    return chdir(path) == 0 ? 1 : 0;
}
