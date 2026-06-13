/*
 * Copyright (C) 2024 Intel Corporation.  All rights reserved.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */

#include "platform_internal.h"

/*
 * POSIX implementations for UEFI platform
 *
 * These functions provide POSIX-compatible API for WAMR's internal use,
 * delegating to UEFI services where possible. Operations that cannot be
 * supported in UEFI (like sockets, mmap) return ENOSYS.
 *
 * File operations are implemented using UEFI Simple File System Protocol.
 * Directory operations use UEFI directory enumeration.
 * Time operations use UEFI performance counters.
 */

/* Forward declarations for internal UEFI file operations */
static EFI_FILE_PROTOCOL *uefi_open_file_internal(const char *path, UINT64 mode);
static void uefi_close_file_internal(EFI_FILE_PROTOCOL *file);
static EFI_STATUS uefi_get_root_dir(EFI_FILE_PROTOCOL **root);

/* Forward declaration of os_lseek (used by preadv/pwritev) */
off_t os_lseek(int fd, off_t offset, int whence);

/* Simple file descriptor table for POSIX compatibility */
#define MAX_FDS 64
static EFI_FILE_PROTOCOL *g_fd_table[MAX_FDS] = {NULL};

/* Directory stream structure for UEFI */
struct uefi_dir_stream {
    EFI_FILE_PROTOCOL *dir;
    BOOLEAN need_rewind;
    CHAR16 *buffer;
    UINTN buffer_size;
};

/* Get the next available file descriptor */
static int alloc_fd(EFI_FILE_PROTOCOL *file) {
    for (int i = 3; i < MAX_FDS; i++) {
        if (g_fd_table[i] == NULL) {
            g_fd_table[i] = file;
            return i;
        }
    }
    return -1;
}

/* Free a file descriptor */
static void free_fd(int fd) {
    if (fd >= 3 && fd < MAX_FDS) {
        g_fd_table[fd] = NULL;
    }
}

/* Get file from file descriptor */
static EFI_FILE_PROTOCOL *get_file(int fd) {
    if (fd < 3 || fd >= MAX_FDS) {
        return NULL;
    }
    return g_fd_table[fd];
}

/* Helper function to get root directory */
static EFI_STATUS uefi_get_root_dir(EFI_FILE_PROTOCOL **root) {
    EFI_SIMPLE_FILE_SYSTEM_PROTOCOL *fs;
    EFI_STATUS Status;
    EFI_LOADED_IMAGE_PROTOCOL *loaded_image;

    if (!root) {
        return EFI_INVALID_PARAMETER;
    }

    /* Get the loaded image protocol */
    Status = gBS->HandleProtocol(gImageHandle, &gEfiLoadedImageProtocolGuid,
                                  (void **)&loaded_image);
    if (EFI_ERROR(Status)) {
        return Status;
    }

    /* Get the file system protocol */
    Status = gBS->HandleProtocol(loaded_image->DeviceHandle,
                                  &gEfiSimpleFileSystemProtocolGuid,
                                  (void **)&fs);
    if (EFI_ERROR(Status)) {
        return Status;
    }

    /* Open the root volume */
    return fs->OpenVolume(fs, root);
}

/* Helper function to open a file */
static EFI_FILE_PROTOCOL *uefi_open_file_internal(const char *path, UINT64 mode) {
    EFI_FILE_PROTOCOL *root, *file;
    EFI_STATUS Status;
    CHAR16 *wpath;
    UINTN path_len;

    if (!path) {
        return NULL;
    }

    /* Get root directory */
    Status = uefi_get_root_dir(&root);
    if (EFI_ERROR(Status)) {
        return NULL;
    }

    /* Convert path to wide character */
    path_len = strlen(path);
    Status = gBS->AllocatePool(EfiLoaderData, (path_len + 1) * sizeof(CHAR16), (void **)&wpath);
    if (EFI_ERROR(Status)) {
        root->Close(root);
        return NULL;
    }

    for (UINTN i = 0; i < path_len; i++) {
        wpath[i] = (CHAR16)path[i];
    }
    wpath[path_len] = 0;

    /* Open the file */
    Status = root->Open(root, &file, wpath, mode, 0);
    gBS->FreePool(wpath);
    root->Close(root);

    if (EFI_ERROR(Status)) {
        return NULL;
    }

    return file;
}

/* Helper function to close a file */
static void uefi_close_file_internal(EFI_FILE_PROTOCOL *file) {
    if (file) {
        file->Close(file);
    }
}

/* File operation implementations */
int os_open(const char *pathname, int flags, int mode) {
    EFI_FILE_PROTOCOL *file;
    UINT64 uefi_mode = 0;
    int fd;

    (void)mode; /* UEFI doesn't use POSIX mode */

    if (!pathname) {
        errno = EINVAL;
        return -1;
    }

    /* Convert flags to UEFI mode */
    if (flags & 0x03) { /* O_RDWR or write flags */
        uefi_mode = EFI_FILE_MODE_READ | EFI_FILE_MODE_WRITE;
        if (flags & 0x0200) { /* O_CREAT */
            uefi_mode |= EFI_FILE_MODE_CREATE;
        }
    } else {
        uefi_mode = EFI_FILE_MODE_READ;
    }

    file = uefi_open_file_internal(pathname, uefi_mode);
    if (!file) {
        errno = ENOENT;
        return -1;
    }

    fd = alloc_fd(file);
    if (fd < 0) {
        uefi_close_file_internal(file);
        errno = EMFILE;
        return -1;
    }

    return fd;
}

int os_openat(int dirfd, const char *pathname, int flags, int mode) {
    /* UEFI doesn't have a concept of directory fds, just use regular open */
    (void)dirfd;
    return os_open(pathname, flags, mode);
}

int os_close(int fd) {
    EFI_FILE_PROTOCOL *file;

    if (fd < 3) { /* Don't close stdin/stdout/stderr */
        return 0;
    }

    file = get_file(fd);
    if (!file) {
        errno = EBADF;
        return -1;
    }

    uefi_close_file_internal(file);
    free_fd(fd);

    return 0;
}

ssize_t os_read(int fd, void *buf, size_t count) {
    EFI_FILE_PROTOCOL *file;
    EFI_STATUS Status;
    UINTN bytes_read = count;

    if (!buf) {
        errno = EINVAL;
        return -1;
    }

    if (fd == 0) { /* stdin - not supported in UEFI */
        errno = ENOSYS;
        return -1;
    }

    file = get_file(fd);
    if (!file) {
        errno = EBADF;
        return -1;
    }

    Status = file->Read(file, &bytes_read, buf);
    if (EFI_ERROR(Status)) {
        errno = EIO;
        return -1;
    }

    return (ssize_t)bytes_read;
}

ssize_t os_readv(int fd, const struct iovec *iov, int iovcnt) {
    ssize_t total = 0;

    if (!iov || iovcnt <= 0) {
        errno = EINVAL;
        return -1;
    }

    for (int i = 0; i < iovcnt; i++) {
        ssize_t n = os_read(fd, iov[i].iov_base, iov[i].iov_len);
        if (n < 0) {
            return -1;
        }
        total += n;
        if (n < (ssize_t)iov[i].iov_len) {
            break; /* Short read, stop */
        }
    }

    return total;
}

ssize_t os_write(int fd, const void *buf, size_t count) {
    EFI_FILE_PROTOCOL *file;
    EFI_STATUS Status;
    UINTN bytes_written = count;

    if (!buf) {
        errno = EINVAL;
        return -1;
    }

    if (fd == 1 || fd == 2) { /* stdout/stderr - use console */
        /* For console output, convert to CHAR16 and use ConOut */
        CHAR16 *wbuf;
        Status = gBS->AllocatePool(EfiLoaderData, (count + 1) * sizeof(CHAR16), (void **)&wbuf);
        if (EFI_ERROR(Status)) {
            errno = ENOMEM;
            return -1;
        }

        for (size_t i = 0; i < count; i++) {
            wbuf[i] = (CHAR16)((unsigned char *)buf)[i];
        }
        wbuf[count] = 0;

        if (gST && gST->ConOut) {
            gST->ConOut->OutputString(gST->ConOut, wbuf);
        }

        gBS->FreePool(wbuf);
        return (ssize_t)count;
    }

    file = get_file(fd);
    if (!file) {
        errno = EBADF;
        return -1;
    }

    Status = file->Write(file, &bytes_written, (void *)buf);
    if (EFI_ERROR(Status)) {
        errno = EIO;
        return -1;
    }

    return (ssize_t)bytes_written;
}

ssize_t os_writev(int fd, const struct iovec *iov, int iovcnt) {
    ssize_t total = 0;

    if (!iov || iovcnt <= 0) {
        errno = EINVAL;
        return -1;
    }

    for (int i = 0; i < iovcnt; i++) {
        ssize_t n = os_write(fd, iov[i].iov_base, iov[i].iov_len);
        if (n < 0) {
            return -1;
        }
        total += n;
    }

    return total;
}

ssize_t os_preadv(int fd, const struct iovec *iov, int iovcnt, off_t offset) {
    off_t old_pos;
    ssize_t result;

    /* Save current position */
    old_pos = os_lseek(fd, 0, SEEK_CUR);
    if (old_pos < 0) {
        return -1;
    }

    /* Seek to offset */
    if (os_lseek(fd, offset, SEEK_SET) < 0) {
        return -1;
    }

    /* Perform read */
    result = os_readv(fd, iov, iovcnt);

    /* Restore position */
    os_lseek(fd, old_pos, SEEK_SET);

    return result;
}

ssize_t os_pwritev(int fd, const struct iovec *iov, int iovcnt, off_t offset) {
    off_t old_pos;
    ssize_t result;

    /* Save current position */
    old_pos = os_lseek(fd, 0, SEEK_CUR);
    if (old_pos < 0) {
        return -1;
    }

    /* Seek to offset */
    if (os_lseek(fd, offset, SEEK_SET) < 0) {
        return -1;
    }

    /* Perform write */
    result = os_writev(fd, iov, iovcnt);

    /* Restore position */
    os_lseek(fd, old_pos, SEEK_SET);

    return result;
}

off_t os_lseek(int fd, off_t offset, int whence) {
    EFI_FILE_PROTOCOL *file;
    EFI_STATUS Status;
    UINT64 position;

    if (fd < 3) { /* stdin/stdout/stderr don't support seeking */
        errno = ESPIPE;
        return -1;
    }

    file = get_file(fd);
    if (!file) {
        errno = EBADF;
        return -1;
    }

    /* Get current position for SEEK_CUR and SEEK_END */
    if (whence == SEEK_CUR || whence == SEEK_END) {
        Status = file->GetPosition(file, &position);
        if (EFI_ERROR(Status)) {
            errno = EINVAL;
            return -1;
        }
    }

    /* Calculate new position */
    if (whence == SEEK_SET) {
        position = (UINT64)offset;
    } else if (whence == SEEK_CUR) {
        position += offset;
    } else if (whence == SEEK_END) {
        /* Get file size */
        EFI_FILE_INFO *info;
        UINTN info_size = sizeof(EFI_FILE_INFO) + 256;
        Status = gBS->AllocatePool(EfiLoaderData, info_size, (void **)&info);
        if (EFI_ERROR(Status)) {
            errno = ENOMEM;
            return -1;
        }

        Status = file->GetInfo(file, &gEfiFileInfoGuid, &info_size, info);
        if (EFI_ERROR(Status)) {
            gBS->FreePool(info);
            errno = EINVAL;
            return -1;
        }

        position = info->FileSize + offset;
        gBS->FreePool(info);
    } else {
        errno = EINVAL;
        return -1;
    }

    /* Set new position */
    Status = file->SetPosition(file, position);
    if (EFI_ERROR(Status)) {
        errno = EINVAL;
        return -1;
    }

    return (off_t)position;
}

int os_ftruncate(int fd, off_t length) {
    EFI_FILE_PROTOCOL *file;
    EFI_STATUS Status;
    EFI_FILE_INFO *info;
    UINTN info_size = sizeof(EFI_FILE_INFO) + 256;

    if (fd < 3) {
        errno = EINVAL;
        return -1;
    }

    file = get_file(fd);
    if (!file) {
        errno = EBADF;
        return -1;
    }

    /* Get current file info */
    Status = gBS->AllocatePool(EfiLoaderData, info_size, (void **)&info);
    if (EFI_ERROR(Status)) {
        errno = ENOMEM;
        return -1;
    }

    Status = file->GetInfo(file, &gEfiFileInfoGuid, &info_size, info);
    if (EFI_ERROR(Status)) {
        gBS->FreePool(info);
        errno = EINVAL;
        return -1;
    }

    /* Update file size */
    info->FileSize = (UINT64)length;

    Status = file->SetInfo(file, &gEfiFileInfoGuid, info_size, info);
    gBS->FreePool(info);

    if (EFI_ERROR(Status)) {
        errno = EIO;
        return -1;
    }

    return 0;
}

int os_fsync(int fd) {
    EFI_FILE_PROTOCOL *file;
    EFI_STATUS Status;

    if (fd < 3) {
        return 0; /* No-op for stdin/stdout/stderr */
    }

    file = get_file(fd);
    if (!file) {
        errno = EBADF;
        return -1;
    }

    /* UEFI Flush operation */
    Status = file->Flush(file);
    if (EFI_ERROR(Status)) {
        errno = EIO;
        return -1;
    }

    return 0;
}

int os_fdatasync(int fd) {
    /* UEFI doesn't distinguish between fsync and fdatasync */
    return os_fsync(fd);
}

int os_isatty(int fd) {
    /* Only stdin/stdout/stderr are terminals */
    return (fd >= 0 && fd <= 2) ? 1 : 0;
}

int os_fstat(int fd, struct stat *buf) {
    EFI_FILE_PROTOCOL *file;
    EFI_STATUS Status;
    EFI_FILE_INFO *info;
    UINTN info_size = sizeof(EFI_FILE_INFO) + 256;

    if (!buf) {
        errno = EINVAL;
        return -1;
    }

    /* Handle stdin/stdout/stderr */
    if (fd >= 0 && fd <= 2) {
        memset(buf, 0, sizeof(struct stat));
        buf->st_mode = S_IFCHR | 0666; /* Character device */
        buf->st_nlink = 1;
        return 0;
    }

    file = get_file(fd);
    if (!file) {
        errno = EBADF;
        return -1;
    }

    /* Get file info */
    Status = gBS->AllocatePool(EfiLoaderData, info_size, (void **)&info);
    if (EFI_ERROR(Status)) {
        errno = ENOMEM;
        return -1;
    }

    Status = file->GetInfo(file, &gEfiFileInfoGuid, &info_size, info);
    if (EFI_ERROR(Status)) {
        gBS->FreePool(info);
        errno = EINVAL;
        return -1;
    }

    /* Fill stat structure */
    memset(buf, 0, sizeof(struct stat));
    buf->st_size = info->FileSize;
    buf->st_nlink = 1;

    /* Set mode based on attributes */
    if (info->Attribute & EFI_FILE_DIRECTORY) {
        buf->st_mode = S_IFDIR | 0755;
    } else {
        buf->st_mode = S_IFREG | 0644;
    }

    /* Convert UEFI time to Unix timestamp (approximation) */
    /* UEFI EFI_TIME starts from year, Unix time from 1970 */
    /* This is a simplified conversion - UEFI time handling is complex */
    buf->st_mtime = 0; /* TODO: Implement proper time conversion */
    buf->st_atime = buf->st_mtime;
    buf->st_ctime = buf->st_mtime;

    gBS->FreePool(info);
    return 0;
}

int os_fstatat(int dirfd, const char *pathname, struct stat *buf, int flags) {
    EFI_FILE_PROTOCOL *file;
    EFI_STATUS Status;
    EFI_FILE_INFO *info;
    UINTN info_size = sizeof(EFI_FILE_INFO) + 256;

    (void)dirfd; (void)flags; /* UEFI doesn't have directory fds */

    if (!pathname || !buf) {
        errno = EINVAL;
        return -1;
    }

    /* Open file to get stats */
    file = uefi_open_file_internal(pathname, EFI_FILE_MODE_READ);
    if (!file) {
        errno = ENOENT;
        return -1;
    }

    /* Get file info */
    Status = gBS->AllocatePool(EfiLoaderData, info_size, (void **)&info);
    if (EFI_ERROR(Status)) {
        uefi_close_file_internal(file);
        errno = ENOMEM;
        return -1;
    }

    Status = file->GetInfo(file, &gEfiFileInfoGuid, &info_size, info);
    if (EFI_ERROR(Status)) {
        gBS->FreePool(info);
        uefi_close_file_internal(file);
        errno = EINVAL;
        return -1;
    }

    /* Fill stat structure */
    memset(buf, 0, sizeof(struct stat));
    buf->st_size = info->FileSize;
    buf->st_nlink = 1;

    if (info->Attribute & EFI_FILE_DIRECTORY) {
        buf->st_mode = S_IFDIR | 0755;
    } else {
        buf->st_mode = S_IFREG | 0644;
    }

    buf->st_mtime = 0;
    buf->st_atime = 0;
    buf->st_ctime = 0;

    gBS->FreePool(info);
    uefi_close_file_internal(file);
    return 0;
}

int os_mkdirat(int dirfd, const char *pathname, mode_t mode) {
    EFI_FILE_PROTOCOL *file;

    (void)dirfd; (void)mode; /* UEFI doesn't have directory fds or POSIX mode */

    if (!pathname) {
        errno = EINVAL;
        return -1;
    }

    /* Create directory using CREATE flag */
    file = uefi_open_file_internal(pathname, EFI_FILE_MODE_READ | EFI_FILE_MODE_WRITE | EFI_FILE_MODE_CREATE);
    if (!file) {
        errno = EIO;
        return -1;
    }

    /* Set directory attribute */
    EFI_FILE_INFO *info;
    UINTN info_size = sizeof(EFI_FILE_INFO) + 256;
    EFI_STATUS Status = gBS->AllocatePool(EfiLoaderData, info_size, (void **)&info);
    if (EFI_ERROR(Status)) {
        uefi_close_file_internal(file);
        errno = ENOMEM;
        return -1;
    }

    Status = file->GetInfo(file, &gEfiFileInfoGuid, &info_size, info);
    if (!EFI_ERROR(Status)) {
        info->Attribute |= EFI_FILE_DIRECTORY;
        file->SetInfo(file, &gEfiFileInfoGuid, info_size, info);
    }

    gBS->FreePool(info);
    uefi_close_file_internal(file);
    return 0;
}

int os_linkat(int olddirfd, const char *oldpath, int newdirfd, const char *newpath, int flags) {
    (void)olddirfd; (void)oldpath; (void)newdirfd; (void)newpath; (void)flags;
    errno = ENOSYS;
    return -1;
}

int os_symlinkat(const char *target, int newdirfd, const char *linkpath) {
    (void)target; (void)newdirfd; (void)linkpath;
    errno = ENOSYS;
    return -1;
}

int os_unlinkat(int dirfd, const char *pathname, int flags) {
    EFI_FILE_PROTOCOL *file;
    EFI_STATUS Status;

    (void)dirfd; (void)flags; /* UEFI doesn't have directory fds */

    if (!pathname) {
        errno = EINVAL;
        return -1;
    }

    /* Open file to delete */
    file = uefi_open_file_internal(pathname, EFI_FILE_MODE_READ | EFI_FILE_MODE_WRITE);
    if (!file) {
        errno = ENOENT;
        return -1;
    }

    /* Delete the file */
    Status = file->Delete(file);
    if (EFI_ERROR(Status)) {
        errno = EIO;
        return -1;
    }

    return 0;
}

int os_renameat(int olddirfd, const char *oldpath, int newdirfd, const char *newpath) {
    EFI_FILE_PROTOCOL *file;
    EFI_STATUS Status;
    EFI_FILE_INFO *info;
    UINTN info_size, name_len;
    CHAR16 *new_wpath;

    (void)olddirfd; (void)newdirfd; /* UEFI doesn't have directory fds */

    if (!oldpath || !newpath) {
        errno = EINVAL;
        return -1;
    }

    /* Open the old file */
    file = uefi_open_file_internal(oldpath, EFI_FILE_MODE_READ | EFI_FILE_MODE_WRITE);
    if (!file) {
        errno = ENOENT;
        return -1;
    }

    /* Allocate space for new filename */
    name_len = strlen(newpath);
    info_size = sizeof(EFI_FILE_INFO) + (name_len + 1) * sizeof(CHAR16);

    Status = gBS->AllocatePool(EfiLoaderData, info_size, (void **)&info);
    if (EFI_ERROR(Status)) {
        uefi_close_file_internal(file);
        errno = ENOMEM;
        return -1;
    }

    /* Convert new path to wide character */
    new_wpath = info->FileName;
    for (UINTN i = 0; i < name_len; i++) {
        new_wpath[i] = (CHAR16)newpath[i];
    }
    new_wpath[name_len] = 0;

    /* Get current file info first */
    Status = file->GetInfo(file, &gEfiFileInfoGuid, &info_size, info);
    if (EFI_ERROR(Status)) {
        gBS->FreePool(info);
        uefi_close_file_internal(file);
        errno = EIO;
        return -1;
    }

    /* Update the filename in the info structure */
    for (UINTN i = 0; i < name_len; i++) {
        info->FileName[i] = (CHAR16)newpath[i];
    }
    info->FileName[name_len] = 0;

    /* Rename the file */
    Status = file->SetInfo(file, &gEfiFileInfoGuid, info_size, info);
    gBS->FreePool(info);
    uefi_close_file_internal(file);

    if (EFI_ERROR(Status)) {
        errno = EIO;
        return -1;
    }

    return 0;
}

ssize_t os_readlinkat(int dirfd, const char *pathname, char *buf, size_t bufsiz) {
    (void)dirfd; (void)pathname; (void)buf; (void)bufsiz;
    errno = ENOSYS;
    return -1;
}

int os_futimens(int fd, const struct timespec times[2]) {
    (void)fd; (void)times;
    errno = ENOSYS;
    return -1;
}

int os_utimensat(int dirfd, const char *pathname, const struct timespec times[2], int flags) {
    (void)dirfd; (void)pathname; (void)times; (void)flags;
    errno = ENOSYS;
    return -1;
}

int os_fadvise(int fd, off_t offset, off_t len, int advice) {
    (void)fd; (void)offset; (void)len; (void)advice;
    errno = ENOSYS;
    return -1;
}

int os_fallocate(int fd, int mode, off_t offset, off_t len) {
    (void)fd; (void)mode; (void)offset; (void)len;
    errno = ENOSYS;
    return -1;
}

/* Directory operation implementations */
os_dir_stream os_opendir(const char *name) {
    struct uefi_dir_stream *stream;
    EFI_FILE_PROTOCOL *dir;
    EFI_STATUS Status;

    if (!name) {
        errno = EINVAL;
        return (os_dir_stream)-1;
    }

    /* Open directory */
    dir = uefi_open_file_internal(name, EFI_FILE_MODE_READ);
    if (!dir) {
        errno = ENOENT;
        return (os_dir_stream)-1;
    }

    /* Allocate directory stream */
    Status = gBS->AllocatePool(EfiLoaderData, sizeof(struct uefi_dir_stream), (void **)&stream);
    if (EFI_ERROR(Status)) {
        uefi_close_file_internal(dir);
        errno = ENOMEM;
        return (os_dir_stream)-1;
    }

    stream->dir = dir;
    stream->need_rewind = FALSE;
    stream->buffer = NULL;
    stream->buffer_size = 0;

    return (os_dir_stream)stream;
}

os_dir_stream os_fdopendir(int fd) {
    /* UEFI doesn't support creating directory stream from fd */
    (void)fd;
    errno = ENOSYS;
    return (os_dir_stream)-1;
}

int os_closedir(os_dir_stream dirp) {
    struct uefi_dir_stream *stream = (struct uefi_dir_stream *)dirp;

    if (!stream) {
        errno = EBADF;
        return -1;
    }

    if (stream->dir) {
        uefi_close_file_internal(stream->dir);
    }

    if (stream->buffer) {
        gBS->FreePool(stream->buffer);
    }

    gBS->FreePool(stream);
    return 0;
}

int os_readdir(os_dir_stream dirp, struct dirent *entry) {
    struct uefi_dir_stream *stream = (struct uefi_dir_stream *)dirp;
    EFI_FILE_INFO *file_info;
    UINTN buffer_size = sizeof(EFI_FILE_INFO) + 256;
    EFI_STATUS Status;

    if (!stream || !entry) {
        errno = EINVAL;
        return -1;
    }

    /* Allocate buffer if not already allocated */
    if (!stream->buffer) {
        Status = gBS->AllocatePool(EfiLoaderData, buffer_size, (void **)&stream->buffer);
        if (EFI_ERROR(Status)) {
            errno = ENOMEM;
            return -1;
        }
        stream->buffer_size = buffer_size;
    }

    file_info = (EFI_FILE_INFO *)stream->buffer;
    buffer_size = stream->buffer_size;

    /* Read next directory entry */
    Status = stream->dir->Read(stream->dir, &buffer_size, file_info);
    if (EFI_ERROR(Status) || buffer_size == 0) {
        /* End of directory or error */
        return -1;
    }

    /* Convert to dirent structure */
    memset(entry, 0, sizeof(struct dirent));

    /* Convert filename from CHAR16 to char */
    UINTN i;
    for (i = 0; i < 255 && file_info->FileName[i] != 0; i++) {
        entry->d_name[i] = (char)file_info->FileName[i];
    }
    entry->d_name[i] = '\0';

    /* Set type */
    if (file_info->Attribute & EFI_FILE_DIRECTORY) {
        entry->d_type = DT_DIR;
    } else {
        entry->d_type = DT_REG;
    }

    return 0;
}

void os_rewinddir(os_dir_stream dirp) {
    struct uefi_dir_stream *stream = (struct uefi_dir_stream *)dirp;

    if (stream && stream->dir) {
        /* SetPosition to 0 to rewind */
        stream->dir->SetPosition(stream->dir, 0);
    }
}

void os_seekdir(os_dir_stream dirp, long loc) {
    struct uefi_dir_stream *stream = (struct uefi_dir_stream *)dirp;

    if (stream && stream->dir) {
        /* UEFI supports SetPosition but not arbitrary seeking in directories */
        stream->dir->SetPosition(stream->dir, (UINT64)loc);
    }
}

os_dir_stream os_open_preopendir(const char *path) {
    /* For WASI preopened directories - just use regular opendir */
    return os_opendir(path);
}

os_dir_stream os_get_invalid_dir_stream(void) {
    return NULL;
}

int os_is_dir_stream_valid(os_dir_stream *dirp) {
    if (!dirp || !*dirp) {
        return 0;
    }
    return 1;
}

/* File handle conversion stubs */
os_file_handle os_convert_stdin_handle(void) {
    return (os_file_handle)-1;
}

os_file_handle os_convert_stdout_handle(void) {
    return (os_file_handle)-1;
}

os_file_handle os_convert_stderr_handle(void) {
    return (os_file_handle)-1;
}

int os_is_stdin_handle(os_file_handle handle) {
    (void)handle;
    return 0;
}

int os_is_stdout_handle(os_file_handle handle) {
    (void)handle;
    return 0;
}

int os_is_stderr_handle(os_file_handle handle) {
    (void)handle;
    return 0;
}

int os_is_handle_valid(os_file_handle *handle) {
    return handle && *handle != (os_file_handle)-1;
}

os_raw_file_handle os_invalid_raw_handle(void) {
    return (os_raw_file_handle)-1;
}

int os_file_get_access_mode(int flags) {
    (void)flags;
    return 0;
}

int os_file_get_fdflags(int fd) {
    (void)fd;
    return 0;
}

int os_file_set_fdflags(int fd, int flags) {
    (void)fd; (void)flags;
    errno = ENOSYS;
    return -1;
}

char *os_realpath(const char *path, char *resolved_path) {
    (void)path; (void)resolved_path;
    errno = ENOSYS;
    return NULL;
}

/* Clock/time operation stubs */
int os_clock_res_get(clockid_t clk_id, uint64_t *resolution) {
    (void)clk_id;
    if (resolution) {
        *resolution = 1000000; /* 1ms resolution */
    }
    return 0;
}

int os_clock_time_get(clockid_t clk_id, uint64_t *time) {
    (void)clk_id;
    if (time) {
        *time = uefi_get_time_us() * 1000; /* Convert to nanoseconds */
    }
    return 0;
}

int clock_nanosleep(clockid_t clk_id, int flags, const struct timespec *request,
                    struct timespec *remain) {
    (void)clk_id;
    (void)flags;
    (void)remain;

    if (!request) {
        errno = EINVAL;
        return -1;
    }

    /* Convert timespec to microseconds and sleep using UEFI Stall */
    uint64_t sleep_us = request->tv_sec * 1000000ULL + request->tv_nsec / 1000;
    if (sleep_us > 0 && gBS) {
        /* gBS->Stall takes microseconds, max is ~1 second per call */
        while (sleep_us > 1000000) {
            gBS->Stall(1000000);  /* Sleep 1 second */
            sleep_us -= 1000000;
        }
        if (sleep_us > 0) {
            gBS->Stall((UINTN)sleep_us);
        }
    }

    return 0;
}

/* Memory operation stubs */
void *os_mmap(void *addr, size_t length, int prot, int flags, int fd, off_t offset) {
    (void)addr; (void)length; (void)prot; (void)flags; (void)fd; (void)offset;
    errno = ENOSYS;
    return NULL;
}

int os_munmap(void *addr, size_t length) {
    (void)addr; (void)length;
    errno = ENOSYS;
    return -1;
}

int os_mprotect(void *addr, size_t len, int prot) {
    (void)addr; (void)len; (void)prot;
    errno = ENOSYS;
    return -1;
}

void *os_mremap(void *old_addr, size_t old_size, size_t new_size, int flags) {
    (void)old_addr; (void)old_size; (void)new_size; (void)flags;
    errno = ENOSYS;
    return NULL;
}

/* Socket operation stubs - UEFI has no native socket support */
int os_socket_create(int domain, int type, int protocol) {
    (void)domain; (void)type; (void)protocol;
    errno = ENOSYS;
    return -1;
}

int os_socket_bind(int sockfd, const struct sockaddr *addr, socklen_t addrlen) {
    (void)sockfd; (void)addr; (void)addrlen;
    errno = ENOSYS;
    return -1;
}

int os_socket_listen(int sockfd, int backlog) {
    (void)sockfd; (void)backlog;
    errno = ENOSYS;
    return -1;
}

int os_socket_accept(int sockfd, struct sockaddr *addr, socklen_t *addrlen) {
    (void)sockfd; (void)addr; (void)addrlen;
    errno = ENOSYS;
    return -1;
}

int os_socket_connect(int sockfd, const struct sockaddr *addr, socklen_t addrlen) {
    (void)sockfd; (void)addr; (void)addrlen;
    errno = ENOSYS;
    return -1;
}

ssize_t os_socket_send(int sockfd, const void *buf, size_t len, int flags) {
    (void)sockfd; (void)buf; (void)len; (void)flags;
    errno = ENOSYS;
    return -1;
}

ssize_t os_socket_recv(int sockfd, void *buf, size_t len, int flags) {
    (void)sockfd; (void)buf; (void)len; (void)flags;
    errno = ENOSYS;
    return -1;
}

ssize_t os_socket_send_to(int sockfd, const void *buf, size_t len, int flags,
                          const struct sockaddr *dest_addr, socklen_t addrlen) {
    (void)sockfd; (void)buf; (void)len; (void)flags; (void)dest_addr; (void)addrlen;
    errno = ENOSYS;
    return -1;
}

ssize_t os_socket_recv_from(int sockfd, void *buf, size_t len, int flags,
                            struct sockaddr *src_addr, socklen_t *addrlen) {
    (void)sockfd; (void)buf; (void)len; (void)flags; (void)src_addr; (void)addrlen;
    errno = ENOSYS;
    return -1;
}

int os_socket_shutdown(int sockfd, int how) {
    (void)sockfd; (void)how;
    errno = ENOSYS;
    return -1;
}

int os_socket_close(int sockfd) {
    (void)sockfd;
    errno = ENOSYS;
    return -1;
}

int os_socket_addr_resolve(const char *host, const char *service, uint8_t *hint_buf,
                           uint32_t hint_buf_size, uint8_t *addr_buf, uint32_t addr_buf_size,
                           uint32_t *max_addr_num) {
    (void)host; (void)service; (void)hint_buf; (void)hint_buf_size;
    (void)addr_buf; (void)addr_buf_size; (void)max_addr_num;
    errno = ENOSYS;
    return -1;
}

int os_socket_addr_local(int sockfd, struct sockaddr *addr, socklen_t *addrlen) {
    (void)sockfd; (void)addr; (void)addrlen;
    errno = ENOSYS;
    return -1;
}

int os_socket_addr_remote(int sockfd, struct sockaddr *addr, socklen_t *addrlen) {
    (void)sockfd; (void)addr; (void)addrlen;
    errno = ENOSYS;
    return -1;
}

uint32_t os_socket_inet_network(const char *cp) {
    (void)cp;
    return 0;
}

/* Socket option getters */
int os_socket_get_broadcast(int sockfd, int *enabled) {
    (void)sockfd; (void)enabled;
    errno = ENOSYS;
    return -1;
}

int os_socket_get_keep_alive(int sockfd, int *enabled) {
    (void)sockfd; (void)enabled;
    errno = ENOSYS;
    return -1;
}

int os_socket_get_linger(int sockfd, int *enabled, int *linger_s) {
    (void)sockfd; (void)enabled; (void)linger_s;
    errno = ENOSYS;
    return -1;
}

int os_socket_get_recv_buf_size(int sockfd, size_t *size) {
    (void)sockfd; (void)size;
    errno = ENOSYS;
    return -1;
}

int os_socket_get_recv_timeout(int sockfd, uint64_t *timeout_us) {
    (void)sockfd; (void)timeout_us;
    errno = ENOSYS;
    return -1;
}

int os_socket_get_reuse_addr(int sockfd, int *enabled) {
    (void)sockfd; (void)enabled;
    errno = ENOSYS;
    return -1;
}

int os_socket_get_reuse_port(int sockfd, int *enabled) {
    (void)sockfd; (void)enabled;
    errno = ENOSYS;
    return -1;
}

int os_socket_get_send_buf_size(int sockfd, size_t *size) {
    (void)sockfd; (void)size;
    errno = ENOSYS;
    return -1;
}

int os_socket_get_send_timeout(int sockfd, uint64_t *timeout_us) {
    (void)sockfd; (void)timeout_us;
    errno = ENOSYS;
    return -1;
}

int os_socket_get_tcp_no_delay(int sockfd, int *enabled) {
    (void)sockfd; (void)enabled;
    errno = ENOSYS;
    return -1;
}

int os_socket_get_tcp_quick_ack(int sockfd, int *enabled) {
    (void)sockfd; (void)enabled;
    errno = ENOSYS;
    return -1;
}

int os_socket_get_tcp_keep_idle(int sockfd, uint32_t *time_s) {
    (void)sockfd; (void)time_s;
    errno = ENOSYS;
    return -1;
}

int os_socket_get_tcp_keep_intvl(int sockfd, uint32_t *time_s) {
    (void)sockfd; (void)time_s;
    errno = ENOSYS;
    return -1;
}

int os_socket_get_tcp_fastopen_connect(int sockfd, int *enabled) {
    (void)sockfd; (void)enabled;
    errno = ENOSYS;
    return -1;
}

int os_socket_get_ip_multicast_loop(int sockfd, int ipv6, int *enabled) {
    (void)sockfd; (void)ipv6; (void)enabled;
    errno = ENOSYS;
    return -1;
}

int os_socket_get_ip_multicast_ttl(int sockfd, uint8_t *ttl_s) {
    (void)sockfd; (void)ttl_s;
    errno = ENOSYS;
    return -1;
}

int os_socket_get_ip_ttl(int sockfd, uint8_t *ttl_s) {
    (void)sockfd; (void)ttl_s;
    errno = ENOSYS;
    return -1;
}

int os_socket_get_ipv6_only(int sockfd, int *enabled) {
    (void)sockfd; (void)enabled;
    errno = ENOSYS;
    return -1;
}

/* Socket option setters */
int os_socket_set_broadcast(int sockfd, int enabled) {
    (void)sockfd; (void)enabled;
    errno = ENOSYS;
    return -1;
}

int os_socket_set_keep_alive(int sockfd, int enabled) {
    (void)sockfd; (void)enabled;
    errno = ENOSYS;
    return -1;
}

int os_socket_set_linger(int sockfd, int enabled, int linger_s) {
    (void)sockfd; (void)enabled; (void)linger_s;
    errno = ENOSYS;
    return -1;
}

int os_socket_set_recv_buf_size(int sockfd, size_t size) {
    (void)sockfd; (void)size;
    errno = ENOSYS;
    return -1;
}

int os_socket_set_recv_timeout(int sockfd, uint64_t timeout_us) {
    (void)sockfd; (void)timeout_us;
    errno = ENOSYS;
    return -1;
}

int os_socket_set_reuse_addr(int sockfd, int enabled) {
    (void)sockfd; (void)enabled;
    errno = ENOSYS;
    return -1;
}

int os_socket_set_reuse_port(int sockfd, int enabled) {
    (void)sockfd; (void)enabled;
    errno = ENOSYS;
    return -1;
}

int os_socket_set_send_buf_size(int sockfd, size_t size) {
    (void)sockfd; (void)size;
    errno = ENOSYS;
    return -1;
}

int os_socket_set_send_timeout(int sockfd, uint64_t timeout_us) {
    (void)sockfd; (void)timeout_us;
    errno = ENOSYS;
    return -1;
}

int os_socket_set_tcp_no_delay(int sockfd, int enabled) {
    (void)sockfd; (void)enabled;
    errno = ENOSYS;
    return -1;
}

int os_socket_set_tcp_quick_ack(int sockfd, int enabled) {
    (void)sockfd; (void)enabled;
    errno = ENOSYS;
    return -1;
}

int os_socket_set_tcp_keep_idle(int sockfd, uint32_t time_s) {
    (void)sockfd; (void)time_s;
    errno = ENOSYS;
    return -1;
}

int os_socket_set_tcp_keep_intvl(int sockfd, uint32_t time_s) {
    (void)sockfd; (void)time_s;
    errno = ENOSYS;
    return -1;
}

int os_socket_set_tcp_fastopen_connect(int sockfd, int enabled) {
    (void)sockfd; (void)enabled;
    errno = ENOSYS;
    return -1;
}

int os_socket_set_ip_add_membership(int sockfd, const void *imr_multiaddr,
                                    uint32_t imr_interface, int is_ipv6) {
    (void)sockfd; (void)imr_multiaddr; (void)imr_interface; (void)is_ipv6;
    errno = ENOSYS;
    return -1;
}

int os_socket_set_ip_drop_membership(int sockfd, const void *imr_multiaddr,
                                     uint32_t imr_interface, int is_ipv6) {
    (void)sockfd; (void)imr_multiaddr; (void)imr_interface; (void)is_ipv6;
    errno = ENOSYS;
    return -1;
}

int os_socket_set_ip_multicast_loop(int sockfd, int ipv6, int enabled) {
    (void)sockfd; (void)ipv6; (void)enabled;
    errno = ENOSYS;
    return -1;
}

int os_socket_set_ip_multicast_ttl(int sockfd, uint8_t ttl_s) {
    (void)sockfd; (void)ttl_s;
    errno = ENOSYS;
    return -1;
}

int os_socket_set_ip_ttl(int sockfd, uint8_t ttl_s) {
    (void)sockfd; (void)ttl_s;
    errno = ENOSYS;
    return -1;
}

int os_socket_set_ipv6_only(int sockfd, int enabled) {
    (void)sockfd; (void)enabled;
    errno = ENOSYS;
    return -1;
}

/* Debug/utility stubs */
void os_dumps_proc_mem_info(void) {
    /* No-op in UEFI */
}

int convert_errno(int error) {
    /* Simple pass-through for now */
    return error;
}

/* Network byte order functions */
uint32_t htonl(uint32_t hostlong) {
    return ((hostlong & 0xFF000000) >> 24) |
           ((hostlong & 0x00FF0000) >> 8) |
           ((hostlong & 0x0000FF00) << 8) |
           ((hostlong & 0x000000FF) << 24);
}

uint32_t ntohl(uint32_t netlong) {
    return htonl(netlong);  /* Same operation */
}
