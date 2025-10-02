// ashmem_stub.h
// Header-only replacement for ashmem using memfd.
// Include this in your stub build instead of linking libashmem.so.

#pragma once

#include <cstddef>
#include <cerrno>
#include <cstring>
#include <unistd.h>
#include <sys/mman.h>
#include <sys/syscall.h>
#include <fcntl.h>

#ifndef MFD_CLOEXEC
#define MFD_CLOEXEC 0x0001U
#endif

// Some libc versions don’t expose memfd_create directly
inline int ashmem_memfd_create(const char* name, unsigned int flags) {
#ifdef SYS_memfd_create
    return static_cast<int>(::syscall(SYS_memfd_create, name, flags));
#else
    errno = ENOSYS;
    return -1;
#endif
}

extern "C" {

// Create an anonymous shared memory region backed by memfd
__attribute__((used,visibility("default")))
inline int ashmem_create_region(const char* name, size_t size) {
    if (size == 0) {
        errno = EINVAL;
        return -1;
    }
    int fd = ashmem_memfd_create(name ? name : "ashmem", MFD_CLOEXEC);
    if (fd < 0) return -1;
    if (::ftruncate(fd, static_cast<off_t>(size)) < 0) {
        int saved = errno;
        ::close(fd);
        errno = saved;
        return -1;
    }
    return fd;
}

// Set protection flags on the region (stubbed: always succeed)
__attribute__((used,visibility("default")))
inline int ashmem_set_prot_region(int /*fd*/, int /*prot*/) {
    // Real ashmem would restrict mmap protections via ioctl.
    // With memfd there’s no equivalent, so just return success.
    return 0;
}

} // extern "C"
