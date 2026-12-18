/* No host files or console are provided by this bare-metal application.
 * Observe variables through SWD/MCUViewer instead of calling printf(). */
#include <errno.h>

int _close(int fd)
{
    (void)fd;
    errno = ENOSYS;
    return -1;
}

int _lseek(int fd, int offset, int whence)
{
    (void)fd; (void)offset; (void)whence;
    errno = ENOSYS;
    return -1;
}

int _read(int fd, char *buffer, int length)
{
    (void)fd; (void)buffer; (void)length;
    errno = ENOSYS;
    return -1;
}

int _write(int fd, const char *buffer, int length)
{
    (void)fd; (void)buffer; (void)length;
    errno = ENOSYS;
    return -1;
}
