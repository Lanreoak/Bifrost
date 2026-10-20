//+=============================================================================================================+
//| Copyright (C) 2025-2026 Kolade Ayomide                                                                      |
//+=============================================================================================================+
//| This file is part of Bifrost: <https://codeberg.org/Lanre/Bifrost/>.                                        |
//+=============================================================================================================+
//| This program is free software: you can redistribute it and / or modify it under the terms of the GNU        |
//| General Public License as published by the Free Software Foundation, either version 3 of the License,       |
//| or (at your option) any later version.                                                                      |
//|                                                                                                             |
//| This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even      |
//| the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public     |
//| License for more details.                                                                                   |
//|                                                                                                             |
//| You should have received a copy of the GNU General Public License along with this program. If not, see      |
//| <https://www.gnu.org/licenses/>.                                                                            |
//+=============================================================================================================+

#if !defined(_POSIX_C_SOURCE)
	#define _POSIX_C_SOURCE (200809L)
#endif

#if !defined(_GNU_SOURCE)
	#define _GNU_SOURCE (1)
#endif

#include <Bifrost.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/syscall.h>

#define GETDENTS64__(DirFd__, DirPtr__, DirLen__) (syscall(SYS_getdents64, DirFd__, DirPtr__, DirLen__))

//+=============================================================================================================+
//| Closes all opened file descriptors and returns the provided error code.                                     |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| - OldFd, NewFd:                                                                                             |
//|   The file descriptors to close. OldFd and NewFd must either contain AT_FDCWD or valid open descriptors.    |
//|                                                                                                             |
//| - Error:                                                                                                    |
//|   The error code to return from this function.                                                              |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return whatever value was provided for Error.                                            |
//+=============================================================================================================+
static int BifrostCloseFile__(int OldFd, int NewFd, int Error) {
	if (OldFd != AT_FDCWD) {
		(void)close(OldFd);
	}

	if (NewFd != AT_FDCWD) {
		(void)close(NewFd);
	}

	return Error;
}

//+=============================================================================================================+
//| Recursively deletes the contents of the specified directory.                                                |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| - Heap:                                                                                                     |
//|   The memory to use in this function. Heap must be passed in as a non-NULL pointer and Heap->Cap must be    |
//|   0 or < PTRDIFF_MAX. Additionally, Heap->Ptr is (re)allocated by this function and must be freed by the    |
//|   caller.                                                                                                   |
//|                                                                                                             |
//| - DirFd:                                                                                                    |
//|   The file descriptor of the directory to delete.                                                           |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and on errors, this function will return a negative number that     |
//| corresponds to the detected error.                                                                          |
//+=============================================================================================================+
static int BifrostRemoveChildren__(void *DirPtr, size_t DirLen, int *DirFd) {
	long long int Error = 0; size_t Cursor = 0; size_t Len = 0; struct dirent64 *Dirent = NULL;

	while (1) {
		Error = GETDENTS64__(*DirFd, DirPtr, DirLen);

		if (Error < 0) {
			return -errno;
		}

		if (Error == 0) {
			return 0;
		}

		for (Cursor = 0, Len = (size_t)Error; Cursor < Len; Cursor += Dirent->d_reclen) {
			Dirent = (void *)&((char *)DirPtr)[Cursor];

			if (Dirent->d_name[0] == '\0' || (Dirent->d_name[0] == '.' && (Dirent->d_name[1] == '\0' || (Dirent->d_name[1] == '.' && Dirent->d_name[2] == '\0')))) {
				continue;
			}

			if (unlinkat(*DirFd, Dirent->d_name, (Dirent->d_type != DT_DIR) ? 0 : AT_REMOVEDIR) < 0) {
				if (errno != ENOTEMPTY || (Error = openat(*DirFd, Dirent->d_name, O_RDONLY | O_DIRECTORY | O_NONBLOCK | O_NOFOLLOW)) < 0) {
					return -errno;
				}

				(void)close(*DirFd), *DirFd = (int)Error, Error = BifrostRemoveChildren__(DirPtr, DirLen, DirFd);

				if (Error < 0) {
					return (int)Error;
				}

				if ((Error = openat(*DirFd, "..", O_RDONLY | O_DIRECTORY | O_NONBLOCK | O_NOFOLLOW)) < 0) {
					return -errno;
				}

				(void)close(*DirFd), *DirFd = (int)Error; break;
			}
		}
	}
}

//+=============================================================================================================+
//| Returns the basename of the provided filepath without accessing the filesystem.                             |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| - Heap:                                                                                                     |
//|   The memory to store the filepath into. Heap must be passed in as a non-NULL pointer and Heap->Cap must    |
//|   be 0 or < PTRDIFF_MAX. Additionally, Heap->Ptr is (re)allocated by this function and must be freed by     |
//|   the caller. Heap is NUL terminated on success.                                                            |
//|                                                                                                             |
//| - Path:                                                                                                     |
//|   The filepath to process. Path must be passed in as a non-NULL pointer to a non-empty, NUL terminated      |
//|   string.                                                                                                   |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and on errors, this function will return a negative number that     |
//| corresponds to the detected error, i.e., -errno.                                                            |
//+=============================================================================================================+
int BifrostBasename(struct BifrostHeap *Heap, const char *Path) {
	if (Heap == NULL || (Heap->Cap != 0 && Heap->Ptr == NULL) || Heap->Cap >= PTRDIFF_MAX || Path == NULL || Path[0] == '\0') {
		return -EINVAL;
	}

	size_t Len = strlen(Path); size_t Prefix = (Path[0] != BIFROST_PATHSEP[0]) ? 0 : ((Path[0] == Path[1] && Path[0] != Path[2]) ? 2 : 1);

	while (Len > Prefix && Path[Len - 1] == BIFROST_PATHSEP[0]) {
		Len -= 1;
	}

	struct BifrostToken Token = { 0 };

	if (BifrostRsplit(&Token, (char *)&Path[Prefix], Len - Prefix, BIFROST_PATHSEP) == -1) {
		// Unreachable.
		return -EFAULT;
	}

	struct BifrostSlice Slice = { .Ptr = (char *)Path, .Len = Len };

	if (Token.Len > 0) {
		Slice.Ptr = Token.Ptr, Slice.Len = Token.Len + ((Path[Len] == BIFROST_PATHSEP[0]) ? 1 : 0);
	}

	return BifrostHeapAppend((Heap->Len = 0, Heap), "%.*s", (int)Slice.Len, Slice.Ptr);
}

//+=============================================================================================================+
//| Creates a new directory in the specified filepath.                                                          |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| - Heap:                                                                                                     |
//|   The memory to use in this function. Heap must be passed in as a non-NULL pointer and Heap->Cap must be    |
//|   0 or < PTRDIFF_MAX. Additionally, Heap->Ptr is (re)allocated by this function and must be freed by the    |
//|   caller.                                                                                                   |
//|                                                                                                             |
//| - Path:                                                                                                     |
//|   The filepath of the directory to create. Path must be passed in as a non-NULL pointer to a non-empty,     |
//|   NUL terminated string.                                                                                    |
//|                                                                                                             |
//| - Mode:                                                                                                     |
//|   The file permission bits to set when creating the directory. The specified bits are either applied to     |
//|   the last dirname component or to the basename depending on the specified Flag, and the bits are only      |
//|   applied, if the directory was created by this function.                                                   |
//|                                                                                                             |
//| - Flag:                                                                                                     |
//|   BIFROST_PATH_CREATEALL                                                                                    |
//|   Create all the missing dirname components of the specified filepath.                                      |
//|                                                                                                             |
//|   BIFROST_PATH_SKIPBNAME                                                                                    |
//|   Stop the directory creation at the last dirname component of the specified filepath.                      |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and on errors, this function will return a negative number that     |
//| corresponds to the detected error, i.e., -errno.                                                            |
//+=============================================================================================================+
int BifrostCreateDir(struct BifrostHeap *Heap, const char *Path, unsigned int Mode, unsigned int Flag) {
	if (Heap == NULL || (Heap->Cap != 0 && Heap->Ptr == NULL) || Heap->Cap >= PTRDIFF_MAX || Path == NULL || Path[0] == '\0') {
		return -EINVAL;
	}

	int Error = ((Flag & BIFROST_PATH_SKIPBNAME) == BIFROST_PATH_SKIPBNAME) ? BifrostDirname(Heap, Path) : BifrostHeapAppend((Heap->Len = 0, Heap), "%s", Path);

	if (Error < 0) {
		return Error;
	}

	size_t Prefix = (Path[0] != BIFROST_PATHSEP[0]) ? 0 : ((Path[0] == Path[1] && Path[0] != Path[2]) ? 2 : 1);

	while (Heap->Len > Prefix && Heap->Ptr[Heap->Len - 1] == BIFROST_PATHSEP[0]) {
		Heap->Len -= 1;
	}

	int OldFd = AT_FDCWD;
	int NewFd = AT_FDCWD;

	Heap->Ptr[Heap->Len] = '\0';

	for (struct BifrostToken Token = { 0 }; BifrostSplit(&Token, Heap->Ptr, Heap->Len, BIFROST_PATHSEP) == 0; /* ( * .*) */) {
		if (NewFd != AT_FDCWD && (Token.Len == 0 || (Token.Len == 1 && Token.Ptr[0] == '.'))) {
			continue;
		}

		if (Token.Len == 2 && Token.Ptr[0] == '.' && Token.Ptr[1] == '.') {
			if (OldFd != AT_FDCWD) {
				(void)close(NewFd), NewFd = OldFd, OldFd = AT_FDCWD;
				continue;
			}

			Error = openat(NewFd, "..", O_RDONLY | O_DIRECTORY | O_NONBLOCK);

			if (Error < 0) {
				return BifrostCloseFile__(OldFd, NewFd, -errno);
			}

			NewFd = (NewFd != AT_FDCWD) ? ((void)close(NewFd), Error) : Error;
			continue;
		}

		Token.Ptr[Token.Len] = '\0', Error = openat(NewFd, Token.Ptr = (Token.Len == 0) ? BIFROST_PATHSEP : Token.Ptr, O_RDONLY | O_DIRECTORY | O_NONBLOCK);

		if (Error < 0) {
			if ((Error = -errno) == -ENOENT) {
				if (Token.Ind >= Heap->Len) {
					return BifrostCloseFile__(OldFd, NewFd, (mkdirat(NewFd, Token.Ptr, S_IRWXU | S_IRGRP | S_IXGRP | S_IROTH | S_IXOTH) < 0 || fchmodat(NewFd, Token.Ptr, Mode, AT_SYMLINK_NOFOLLOW) < 0) ? -errno : 0);
				}

				if ((Flag & BIFROST_PATH_CREATEALL) == BIFROST_PATH_CREATEALL) {
					if (mkdirat(NewFd, Token.Ptr, S_IRWXU | S_IRGRP | S_IXGRP | S_IROTH | S_IXOTH) < 0 || (Error = openat(NewFd, Token.Ptr, O_RDONLY | O_DIRECTORY | O_NONBLOCK)) < 0) {
						Error = -errno;
					}
				}
			}

			if (Error < 0) {
				return BifrostCloseFile__(OldFd, NewFd, Error);
			}
		}

		OldFd = (OldFd != AT_FDCWD) ? ((void)close(OldFd), NewFd) : NewFd, NewFd = Error;
	}

	return BifrostCloseFile__(OldFd, NewFd, -EEXIST);
}

//+=============================================================================================================+
//| Returns the dirname of the provided filepath without accessing the filesystem.                              |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| - Heap:                                                                                                     |
//|   The memory to store the filepath into. Heap must be passed in as a non-NULL pointer and Heap->Cap must    |
//|   be 0 or < PTRDIFF_MAX. Additionally, Heap->Ptr is (re)allocated by this function and must be freed by     |
//|   the caller. Heap is NUL terminated on success.                                                            |
//|                                                                                                             |
//| - Path:                                                                                                     |
//|   The filepath to process. Path must be passed in as a non-NULL pointer to a non-empty, NUL terminated      |
//|   string.                                                                                                   |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and on errors, this function will return a negative number that     |
//| corresponds to the detected error, i.e., -errno.                                                            |
//+=============================================================================================================+
int BifrostDirname(struct BifrostHeap *Heap, const char *Path) {
	if (Heap == NULL || (Heap->Cap != 0 && Heap->Ptr == NULL) || Heap->Cap >= PTRDIFF_MAX || Path == NULL || Path[0] == '\0') {
		return -EINVAL;
	}

	size_t Len = strlen(Path); size_t Prefix = (Path[0] != BIFROST_PATHSEP[0]) ? 0 : ((Path[0] == Path[1] && Path[0] != Path[2]) ? 2 : 1);

	while (Len > Prefix && Path[Len - 1] == BIFROST_PATHSEP[0]) {
		Len -= 1;
	}

	struct BifrostToken Token = { 0 };

	if (BifrostRsplit(&Token, (char *)&Path[Prefix], Len - Prefix, BIFROST_PATHSEP) == -1) {
		// Unreachable.
		return -EFAULT;
	}

	struct BifrostSlice Slice = { .Ptr = (Prefix == 0) ? "." : BIFROST_PATHSEP, .Len = 1 };

	if (Token.Ind < Len) {
		Slice.Ptr = (char *)Path, Slice.Len = Len - (Token.Ind - 1);

		while (Slice.Len > Prefix && Slice.Ptr[Slice.Len - 1] == BIFROST_PATHSEP[0]) {
			Slice.Len -= 1;
		}
	}

	return BifrostHeapAppend((Heap->Len = 0, Heap), "%.*s", (int)Slice.Len, Slice.Ptr);
}

//+=============================================================================================================+
//| Returns the absolute filepath to the current executable.                                                    |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| - Heap:                                                                                                     |
//|   The memory to store the filepath into. Heap must be passed in as a non-NULL pointer and Heap->Cap must    |
//|   be 0 or < PTRDIFF_MAX. Additionally, Heap->Ptr is (re)allocated by this function and must be freed by     |
//|   the caller. Heap is NUL terminated on success.                                                            |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and on errors, this function will return a negative number that     |
//| corresponds to the detected error, i.e., -errno.                                                            |
//+=============================================================================================================+
int BifrostExecPath(struct BifrostHeap *Heap) {
	if (Heap == NULL || (Heap->Cap != 0 && Heap->Ptr == NULL) || Heap->Cap >= PTRDIFF_MAX) {
		return -EINVAL;
	}

	for (long long int Error = 0; /* (* ~ *) */; /* ( * .*) */) {
		if (Heap->Cap < (size_t)Error + 1) {
			Error = (Error * 2) + 1, Error = BifrostMemAlloc(&Heap->Ptr, &Heap->Cap, 1, (BIFROST_BUFSIZE > Error) ? BIFROST_BUFSIZE : (size_t)Error, BIFROST_MEM_RALLOC);

			if (Error < 0) {
				return (int)Error;
			}
		}

		Error = readlink("/proc/self/exe", Heap->Ptr, Heap->Cap);

		if (Error != (long long int)Heap->Cap) {
			return (Error < 0) ? -errno : (Heap->Ptr[Heap->Len = (size_t)Error] = '\0');
		}
	}
}

//+=============================================================================================================+
//| Normalizes a filepath, removing current directory components (.) and multiple path seperators, while        |
//| being aware of filepath prefixes and their conventions. Note that this function does not perform any        |
//| resolution or removal of parent directory components (..).                                                  |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Heap:                                                                                                     |
//|   The memory to store the filepath into. Heap must be passed in as a non-NULL pointer and Heap->Cap must    |
//|   be 0 or < PTRDIFF_MAX. Additionally, Heap->Ptr is (re)allocated by this function and must be freed by     |
//|   the caller. Heap is NUL terminated on success.                                                            |
//|                                                                                                             |
//| * Path:                                                                                                     |
//|   The filepath to process. Path must be passed in as a non-NULL pointer to a non-empty, NUL terminated      |
//|   string.                                                                                                   |
//|                                                                                                             |
//| * Prefix:                                                                                                   |
//|   The variable to store the length of the filepath prefix into. Prefix can be passed in as NULL.            |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and on errors, this function will return a negative number that     |
//| corresponds to the detected error, i.e., -errno.                                                            |
//+=============================================================================================================+
int BifrostFlatten(struct BifrostHeap *Heap, const char *Path, size_t *Prefix__) {
	if (Heap == NULL || (Heap->Cap != 0 && Heap->Ptr == NULL) || Heap->Cap >= PTRDIFF_MAX || Path == NULL || Path[0] == '\0') {
		return -EINVAL;
	}

	size_t Len = strlen(Path);

	if (Heap->Cap < Len + 1) {
		int Error = BifrostMemAlloc(&Heap->Ptr, &Heap->Cap, 1, (BIFROST_BUFSIZE > Len + 1) ? BIFROST_BUFSIZE : Len + 1, BIFROST_MEM_RALLOC);

		if (Error < 0) {
			return Error;
		}
	}

	Heap->Len = 0; size_t Prefix = (Path[0] != BIFROST_PATHSEP[0]) ? 0 : ((Path[0] == Path[1] && Path[0] != Path[2]) ? 2 : 1);

	if (Prefix != 0) {
		(void)memcpy(Heap->Ptr, Path, Heap->Len = Prefix);

		if (Prefix == Len) {
			goto ExitFunction;
		}
	}

	for (struct BifrostToken Token = { 0 }; BifrostSplit(&Token, (char *)&Path[Prefix], Len - Prefix, BIFROST_PATHSEP) == 0; /* ( * .*) */) {
		if (Token.Len != 0 && (Token.Len != 1 || Token.Ptr[0] != '.')) {
			memcpy(&Heap->Ptr[Heap->Len], Token.Ptr, Token.Len += ((Token.Ind > Len - Prefix) ? 0 : 1)), Heap->Len += Token.Len;
		}
	}

ExitFunction:
	if (Prefix__ != NULL) {
		*Prefix__ = Prefix;
	}

	return (Heap->Ptr[(Heap->Len == 0) ? (Heap->Ptr[0] = '.', Heap->Len += 1) : Heap->Len] = '\0');
}

//+=============================================================================================================+
//| Returns the filepath that corresponds to the specified file descriptor.                                     |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| - Heap:                                                                                                     |
//|   The memory to store the filepath into. Heap must be passed in as a non-NULL pointer and Heap->Cap must    |
//|   be 0 or < PTRDIFF_MAX. Additionally, Heap->Ptr is (re)allocated by this function and must be freed by     |
//|   the caller. Heap is NUL terminated on success.                                                            |
//|                                                                                                             |
//| - File:                                                                                                     |
//|   The file descriptor to search for. File must refer to a valid open file descriptor.                       |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and on errors, this function will return a negative number that     |
//| corresponds to the detected error, i.e., -errno.                                                            |
//+=============================================================================================================+
int BifrostGetPath(struct BifrostHeap *Heap, int File) {
	if (Heap == NULL || (Heap->Cap != 0 && Heap->Ptr == NULL) || Heap->Cap >= PTRDIFF_MAX || File < 0) {
		return -EINVAL;
	}

	long long int Error = BifrostHeapAppend((Heap->Len = 0, Heap), "/proc/self/fd/%d", File);

	if (Error < 0) {
		return (int)Error;
	}

	for (size_t OldLen = Heap->Len + 1; /* (* ~ *) */; /* ( * .*) */) {
		if (Heap->Cap - OldLen < (size_t)Error + 1) {
			Error = (Error * 2) + 1, Error = BifrostMemAlloc(&Heap->Ptr, &Heap->Cap, 1, (BIFROST_BUFSIZE > Error) ? BIFROST_BUFSIZE : (size_t)Error, BIFROST_MEM_RALLOC);

			if (Error < 0) {
				return (int)Error;
			}
		}

		Error = readlink(Heap->Ptr, &Heap->Ptr[OldLen], Heap->Cap - OldLen);

		if (Error != (long long int)(Heap->Cap - OldLen)) {
			return (Error < 0) ? -errno : (memmove(Heap->Ptr, &Heap->Ptr[OldLen], Heap->Len = (size_t)Error), Heap->Ptr[Heap->Len] = '\0');
		}
	}
}

//+=============================================================================================================+
//| Opens and returns the file descriptor of the specified file / directory.                                    |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| - Heap:                                                                                                     |
//|   The memory to use in this function. Heap must be passed in as a non-NULL pointer and Heap->Cap must be    |
//|   0 or < PTRDIFF_MAX. Additionally, Heap->Ptr is (re)allocated by this function and must be freed by the    |
//|   caller.                                                                                                   |
//|                                                                                                             |
//| - Path:                                                                                                     |
//|   The filepath of the directory to open. Path must be passed in as a non-NULL pointer to a non-empty,       |
//|   NUL terminated string.                                                                                    |
//|                                                                                                             |
//| - OpenFlag:                                                                                                 |
//|   The flags to pass to the underlying openat(2) system call. The specified OpenFlags are either applied     |
//|   to the last dirname component or to the basename, depending on the specified Flag.                        |
//|                                                                                                             |
//| - OpenMode:                                                                                                 |
//|   The file permission bits to pass to the underlying openat(2) system call. The specified bits are either   |
//|   applied to the last dirname component or to the basename depending on the specified Flag.                 |
//|                                                                                                             |
//| - Flag:                                                                                                     |
//|   BIFROST_PATH_SKIPBNAME                                                                                    |
//|   Stop the directory traversal at the last dirname component of the specified filepath.                     |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return the open file descriptor on success, and on errors, this function will return a   |
//| negative number that corresponds to the detected error, i.e., -errno.                                       |
//+=============================================================================================================+
int BifrostOpen(struct BifrostHeap *Heap, const char *Path, int OpenFlag, int OpenMode, unsigned int Flag) {
	if (Heap == NULL || (Heap->Cap != 0 && Heap->Ptr == NULL) || Heap->Cap >= PTRDIFF_MAX || Path == NULL || Path[0] == '\0') {
		return -EINVAL;
	}

	int Error = ((Flag & BIFROST_PATH_SKIPBNAME) == BIFROST_PATH_SKIPBNAME) ? BifrostDirname(Heap, Path) : BifrostHeapAppend((Heap->Len = 0, Heap), "%s", Path);

	if (Error < 0) {
		return Error;
	}

	size_t Prefix = (Path[0] != BIFROST_PATHSEP[0]) ? 0 : ((Path[0] == Path[1] && Path[0] != Path[2]) ? 2 : 1);

	while (Heap->Len > Prefix && Heap->Ptr[Heap->Len - 1] == BIFROST_PATHSEP[0]) {
		Heap->Len -= 1;
	}

	int OldFd = AT_FDCWD;
	int NewFd = AT_FDCWD;

	Heap->Ptr[Heap->Len] = '\0';

	for (struct BifrostToken Token = { 0 }; BifrostSplit(&Token, Heap->Ptr, Heap->Len, BIFROST_PATHSEP) == 0; /* ( * .*) */) {
		if (NewFd != AT_FDCWD && (Token.Len == 0 || (Token.Len == 1 && Token.Ptr[0] == '.'))) {
			continue;
		}

		Token.Ptr[Token.Len] = '\0';

		if (Token.Ind >= Heap->Len) {
			return BifrostCloseFile__(OldFd, NewFd, ((Error = openat(NewFd, (Token.Len == 0) ? BIFROST_PATHSEP : Token.Ptr, OpenFlag, OpenMode)) < 0) ? -errno : Error);
		}

		if (Token.Len == 2 && Token.Ptr[0] == '.' && Token.Ptr[1] == '.') {
			if (OldFd != AT_FDCWD) {
				(void)close(NewFd), NewFd = OldFd, OldFd = AT_FDCWD;
				continue;
			}

			Error = openat(NewFd, "..", O_RDONLY | O_DIRECTORY | O_NONBLOCK);

			if (Error < 0) {
				return BifrostCloseFile__(OldFd, NewFd, -errno);
			}

			NewFd = (NewFd != AT_FDCWD) ? ((void)close(NewFd), Error) : Error;
			continue;
		}

		Error = openat(NewFd, Token.Ptr = (Token.Len == 0) ? BIFROST_PATHSEP : Token.Ptr, O_RDONLY | O_DIRECTORY | O_NONBLOCK);

		if (Error < 0) {
			return BifrostCloseFile__(OldFd, NewFd, -errno);
		}

		OldFd = (OldFd != AT_FDCWD) ? ((void)close(OldFd), NewFd) : NewFd, NewFd = Error;
	}

	return BifrostCloseFile__(OldFd, AT_FDCWD, NewFd);
}

//+=============================================================================================================+
//| Opens and returns the file descriptor of the specified file / directory relative to DirFd.                  |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| - Heap:                                                                                                     |
//|   The memory to use in this function. Heap must be passed in as a non-NULL pointer and Heap->Cap must be    |
//|   0 or < PTRDIFF_MAX. Additionally, Heap->Ptr is (re)allocated by this function and must be freed by the    |
//|   caller.                                                                                                   |
//|                                                                                                             |
//| - DirFd:                                                                                                    |
//|   The file descriptor of the directory to search for the specified file / directory. DirFd must refer to    |
//|   a valid file descriptor opened with the relevant open(2) flags.                                           |
//|                                                                                                             |
//| - Path:                                                                                                     |
//|   The filepath of the file to open. Path must be passed in as a non-NULL pointer to a non-empty, NUL        |
//|   terminated string containing a relative filepath.                                                         |
//|                                                                                                             |
//| - OpenFlag:                                                                                                 |
//|   The flags to pass to the underlying openat(2) system call. The specified OpenFlags are either applied     |
//|   to the last dirname component or to the basename, depending on the specified Flag.                        |
//|                                                                                                             |
//| - OpenMode:                                                                                                 |
//|   The file permission bits to pass to the underlying openat(2) system call. The specified bits are either   |
//|   applied to the last dirname component or to the basename depending on the specified Flag.                 |
//|                                                                                                             |
//| - Flag:                                                                                                     |
//|   BIFROST_PATH_SKIPBNAME                                                                                    |
//|   Stop the directory traversal at the last dirname component of the specified filepath.                     |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return the open file descriptor on success, and on errors, this function will return a   |
//| negative number that corresponds to the detected error, i.e., -errno.                                       |
//+=============================================================================================================+
int BifrostOpenat(struct BifrostHeap *Heap, int DirFd, const char *Path, int OpenFlag, int OpenMode, unsigned int Flag) {
	if (Heap == NULL || (Heap->Cap != 0 && Heap->Ptr == NULL) || Heap->Cap >= PTRDIFF_MAX || DirFd == AT_FDCWD || DirFd < 0 || Path == NULL || Path[0] == '\0' || Path[0] == BIFROST_PATHSEP[0]) {
		return -EINVAL;
	}

	int Error = ((Flag & BIFROST_PATH_SKIPBNAME) == BIFROST_PATH_SKIPBNAME) ? BifrostDirname(Heap, Path) : BifrostHeapAppend((Heap->Len = 0, Heap), "%s", Path);

	if (Error < 0) {
		return Error;
	}

	while (Heap->Ptr[Heap->Len - 1] == BIFROST_PATHSEP[0]) {
		Heap->Len -= 1;
	}

	int OldFd = AT_FDCWD;
	int NewFd = AT_FDCWD;

	Heap->Ptr[Heap->Len] = '\0';

	for (struct BifrostToken Token = { 0 }; BifrostSplit(&Token, Heap->Ptr, Heap->Len, BIFROST_PATHSEP) == 0; /* ( * .*) */) {
		if (NewFd != AT_FDCWD && (Token.Len == 0 || (Token.Len == 1 && Token.Ptr[0] == '.'))) {
			continue;
		}

		Token.Ptr[Token.Len] = '\0';

		if (Token.Ind >= Heap->Len) {
			return BifrostCloseFile__(OldFd, NewFd, ((Error = openat((NewFd == AT_FDCWD) ? DirFd : NewFd, (Token.Len == 0) ? BIFROST_PATHSEP : Token.Ptr, OpenFlag, OpenMode)) < 0) ? -errno : Error);
		}

		if (Token.Len == 2 && Token.Ptr[0] == '.' && Token.Ptr[1] == '.') {
			if (OldFd != AT_FDCWD) {
				(void)close(NewFd), NewFd = OldFd, OldFd = AT_FDCWD;
				continue;
			}

			Error = openat((NewFd == AT_FDCWD) ? DirFd : NewFd, "..", O_RDONLY | O_DIRECTORY | O_NONBLOCK);

			if (Error < 0) {
				return BifrostCloseFile__(OldFd, NewFd, -errno);
			}

			NewFd = (NewFd != AT_FDCWD) ? ((void)close(NewFd), Error) : Error;
			continue;
		}

		Error = openat((NewFd == AT_FDCWD) ? DirFd : NewFd, Token.Ptr = (Token.Len == 0) ? BIFROST_PATHSEP : Token.Ptr, O_RDONLY | O_DIRECTORY | O_NONBLOCK);

		if (Error < 0) {
			return BifrostCloseFile__(OldFd, NewFd, -errno);
		}

		OldFd = (OldFd != AT_FDCWD) ? ((void)close(OldFd), NewFd) : NewFd, NewFd = Error;
	}

	return BifrostCloseFile__(OldFd, AT_FDCWD, NewFd);
}

//+=============================================================================================================+
//| Deletes the specified file / directory.                                                                     |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| - Heap:                                                                                                     |
//|   The memory to use in this function. Heap must be passed in as a non-NULL pointer and Heap->Cap must be    |
//|   0 or < PTRDIFF_MAX. Additionally, Heap->Ptr is (re)allocated by this function and must be freed by the    |
//|   caller.                                                                                                   |
//|                                                                                                             |
//| - Path:                                                                                                     |
//|   The filepath of the file / directory to delete. Path must be passed in as a non-NULL pointer to a         |
//|   non-empty, NUL terminated string.                                                                         |
//|                                                                                                             |
//| - Flag:                                                                                                     |
//|   BIFROST_PATH_REMOVEALL                                                                                    |
//|   Delete the specified directory and all its contents (files, sub-directories...).                          |
//+=============================================================================================================+
//| This function will return 0 on success, and on errors, this function will return a negative number that     |
//| corresponds to the detected error, i.e., -errno.                                                            |
//+=============================================================================================================+
int BifrostRemove(struct BifrostHeap *Heap, const char *Path, unsigned int Flag) {
	if (Heap == NULL || (Heap->Cap != 0 && Heap->Ptr == NULL) || Heap->Cap >= PTRDIFF_MAX || Path == NULL || Path[0] == '\0') {
		return -EINVAL;
	}

	int OldFd = BifrostOpen(Heap, Path, O_DIRECTORY | O_RDONLY | O_NONBLOCK, 0, BIFROST_PATH_SKIPBNAME);

	if (OldFd < 0) {
		return OldFd;
	}

	int Error = BifrostBasename(Heap, Path);

	if (Error < 0) {
		return BifrostCloseFile__(OldFd, AT_FDCWD, Error);
	}

	if (Heap->Ptr[Heap->Len - 1] != BIFROST_PATHSEP[0]) {
		if (unlinkat(OldFd, Heap->Ptr, 0) == 0 || (Error = -errno) != -EISDIR) {
			return BifrostCloseFile__(OldFd, AT_FDCWD, Error);
		}
	}

	if ((Flag & BIFROST_PATH_REMOVEALL) != BIFROST_PATH_REMOVEALL) {
		return BifrostCloseFile__(OldFd, AT_FDCWD, (unlinkat(OldFd, Heap->Ptr, AT_REMOVEDIR) < 0) ? -errno : 0);
	}

	int NewFd = openat(OldFd, Heap->Ptr, O_RDONLY | O_DIRECTORY | O_NONBLOCK | O_NOFOLLOW);

	if (NewFd < 0) {
		return BifrostCloseFile__(OldFd, AT_FDCWD, -errno);
	}

	size_t New = BifrostAlignLen(BIFROST_BUFSIZE * 4, sizeof(struct dirent64), __alignof__(struct dirent64));

	if (New + Heap->Len + 1 > Heap->Cap) {
		Error = BifrostMemAlloc(&Heap->Ptr, &Heap->Cap, 1, ((Heap->Len + 1 < BIFROST_BUFSIZE) ? BIFROST_BUFSIZE : Heap->Len + 1) + New, BIFROST_MEM_RALLOC);

		if (Error < 0) {
			return BifrostCloseFile__(OldFd, NewFd, Error);
		}
	}

	return BifrostCloseFile__(OldFd, NewFd, ((Error = BifrostRemoveChildren__(BifrostAlignPtr(&Heap->Ptr[Heap->Len + 1], __alignof__(struct dirent64)), BIFROST_BUFSIZE * 4, &NewFd)) < 0) ? Error : ((unlinkat(OldFd, Heap->Ptr, AT_REMOVEDIR) < 0) ? -errno : 0));
}
