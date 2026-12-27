/*
 * The size of the memory in kilobytes, or 64 MB if Mach will not say.  Compiled
 * by itself with the system compiler, for the Mach headers.  Public domain.
 */
#ifdef OSTEP_TEST_ON_LINUX
long openstep_memory_kb() { return 256L * 1024; }
#else
#include <mach/mach.h>

long
openstep_memory_kb()
{
    struct host_basic_info host;
    unsigned int count = HOST_BASIC_INFO_COUNT;

    if (host_info(host_self(), HOST_BASIC_INFO, (host_info_t) &host, &count)
        == KERN_SUCCESS && host.memory_size > 0)
        return (long) ((unsigned long) host.memory_size / 1024);
    return 64L * 1024;
}
#endif
