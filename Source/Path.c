//+=============================================================================================================+
//| Copyright (C) 2025-2026 Kolade Ayomide                                                                      |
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
//| `https://www.gnu.org/licenses'.                                                                             |
//+=============================================================================================================+

#if !defined (_GNU_SOURCE)
	#define _GNU_SOURCE (1)
#endif

#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <stdarg.h>
#include <stdint.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/syscall.h>

#include "Bifrost.h"

//+=============================================================================================================+
//| Recursively deletes the contents of the specified directory.                                                |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| - DirFd:                                                                                                    |
//|   The file descriptor of the directory to delete.                                                           |
//|                                                                                                             |
//| - DirPtr:                                                                                                   |
//|   The memory to store the directory entries into. DirPtr must be passed in as a non-NULL pointer.           |
//|                                                                                                             |
//| - DirLen:                                                                                                   |
//|   The total amount of memory (in bytes) allocated to DirPtr.                                                |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and on errors, this function will return a negative number that     |
//| corresponds to the detected error.                                                                          |
//+=============================================================================================================+
static int BifrostDelete__(int *DirFd, void *DirPtr, size_t DirLen) {
	long long int Error = 0;

	size_t Cursor = 0;
	size_t Len = 0;

	struct BifrostDirent *Dirent = NULL;

	while (1) {
		Error = BifrostGetdents(*DirFd, DirPtr, DirLen);

		if (Error < 0) {
			return (int)Error;
		}

		if (Error == 0) {
			return 0;
		}

		for (Cursor = 0, Len = (size_t)Error; Cursor < Len; Cursor += Dirent->d_reclen) {
			Dirent = (void *)&((char *)DirPtr)[Cursor];

			if (Dirent->d_name[0] == '\0' || strcmp(Dirent->d_name, ".") == 0 || strcmp(Dirent->d_name, "..") == 0) {
				continue;
			}

			if (unlinkat(*DirFd, Dirent->d_name, (Dirent->d_type != DT_DIR) ? 0 : AT_REMOVEDIR) == 0) {
				continue;
			}

			if (errno != ENOTEMPTY) {
				return -errno;
			}

			Error = openat(*DirFd, Dirent->d_name, O_RDONLY | O_DIRECTORY | O_NONBLOCK | O_NOFOLLOW);

			if (Error < 0) {
				return -errno;
			}
			else {
				*DirFd = BifrostClose((int)Error, 1, *DirFd);
			}

			Error = BifrostDelete__(DirFd, DirPtr, DirLen);

			if (Error < 0) {
				return (int)Error;
			}

			Error = openat(*DirFd, "..", O_RDONLY | O_DIRECTORY | O_NONBLOCK | O_NOFOLLOW);

			if (Error < 0) {
				return -errno;
			}
			else {
				*DirFd = BifrostClose((int)Error, 1, *DirFd);
				break;
			}
		}
	}
}

//+=============================================================================================================+
//| Flattens and returns the basename of the provided filepath without accessing the filesystem.                |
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
	size_t Prefix = 0;
	int Error = BifrostFlatten(Heap, Path, &Prefix);

	if (Error < 0) {
		return Error;
	}

	if (Heap->Len > Prefix && Heap->Ptr[Heap->Len - 1] == BIFROST_PATHSEP[0]) {
		Heap->Len -= 1;
	}

	for (struct BifrostToken Token = { 0 }; BifrostRsplit(&Token, &Heap->Ptr[Prefix], Heap->Len - Prefix, BIFROST_PATHSEP) == 0; /* ( * .*) */) {
		if (Token.Len == 0) {
			Heap->Ptr[Heap->Len] = '\0';
		}
		else {
			if (Heap->Ptr[Heap->Len] == BIFROST_PATHSEP[0]) {
				Heap->Len = Token.Len + 1;
			}
			else {
				Heap->Len = Token.Len;
			}

			(void)memmove(Heap->Ptr, Token.Ptr, Heap->Len);
			Heap->Ptr[Heap->Len] = '\0';
		}

		return 0;
	}

	// Unreachable.
	return -EFAULT;
}

//+=============================================================================================================+
//| Closes all open file descriptors and returns the specified error code.                                      |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| - Error:                                                                                                    |
//|   The error code to return from this function.                                                              |
//|                                                                                                             |
//| - Count:                                                                                                    |
//|   The amount of file descriptors passed in VarArg. Count must be the exact amount of variadic arguments     |
//|   passed to this function.                                                                                  |
//|                                                                                                             |
//| - VarArg:                                                                                                   |
//|   The file descriptors to close. VarArg must contain valid open file descriptors, -1 or AT_FDCWD.           |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return whatever value was provided for Error. Invalid function parameters are not        |
//| handled by this function.                                                                                   |
//+=============================================================================================================+
int BifrostClose(int Error, int Count, ... /* int */) {
	va_list Args;
	int File = 0;

	for (va_start(Args, Count); Count > 0; Count -= 1) {
		File = va_arg(Args, int);

		if (File < 0 || File == AT_FDCWD) {
			continue;
		}

		(void)close(File);
	}

	va_end(Args);
	return Error;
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
//|   The file permission bits to set when creating the directory. Mode is only applied to the last dirname     |
//|   component of Path.                                                                                        |
//|                                                                                                             |
//| - Flag:                                                                                                     |
//|   BIFROST_PATH_CREATEALL                                                                                    |
//|   Create the specified directory and all its missing dirname components.                                    |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and on errors, this function will return a negative number that     |
//| corresponds to the detected error, i.e., -errno.                                                            |
//+=============================================================================================================+
int BifrostCreateDir(struct BifrostHeap *Heap, const char *Path, unsigned int Mode, unsigned int Flag) {
	size_t Prefix = 0;
	int Error = BifrostFlatten(Heap, Path, &Prefix);

	if (Error < 0) {
		return Error;
	}

	int OldFd = AT_FDCWD;
	int NewFd = AT_FDCWD;

	if (Prefix != 0) {
		char Tmp = Heap->Ptr[Prefix];
		Heap->Ptr[Prefix] = '\0';

		NewFd = openat(NewFd, Heap->Ptr, O_RDONLY | O_DIRECTORY | O_NONBLOCK);
		Heap->Ptr[Prefix] = Tmp;

		if (NewFd < 0) {
			return -errno;
		}
	}

	if (Heap->Len == Prefix) {
		goto ExitFunction;
	}

	if (Heap->Len > Prefix && Heap->Ptr[Heap->Len - 1] == BIFROST_PATHSEP[0]) {
		Heap->Len -= 1;
	}

	for (struct BifrostToken Token = { 0 }; BifrostSplit(&Token, &Heap->Ptr[Prefix], Heap->Len - Prefix, BIFROST_PATHSEP) == 0; /* ( * .*) */) {
		if (Token.Len == 2 && Token.Ptr[0] == '.' && Token.Ptr[1] == '.') {
			if (OldFd != AT_FDCWD) {
				NewFd = BifrostClose(OldFd, 1, NewFd);
				OldFd = AT_FDCWD;
				continue;
			}

			Error = openat(NewFd, "..", O_RDONLY | O_DIRECTORY | O_NONBLOCK);

			if (Error < 0) {
				return BifrostClose(-errno, 1, NewFd);
			}
			else {
				NewFd = BifrostClose(Error, 1, NewFd);
				continue;
			}
		}

		Token.Ptr[Token.Len] = '\0';
		Error = openat(NewFd, Token.Ptr, O_RDONLY | O_DIRECTORY | O_NONBLOCK);

		if (Error < 0) {
			if (errno != ENOENT) {
				return BifrostClose(-errno, 2, OldFd, NewFd);
			}

			if (Token.Ind >= Heap->Len) {
				Error = 0;

				if (mkdirat(NewFd, Token.Ptr, S_IRWXU | S_IRGRP | S_IXGRP | S_IROTH | S_IXOTH) < 0 || fchmodat(NewFd, Token.Ptr, Mode, AT_SYMLINK_NOFOLLOW) < 0) {
					Error = -errno;
				}

				return BifrostClose(Error, 2, OldFd, NewFd);
			}

			if ((Flag & BIFROST_PATH_CREATEALL) != BIFROST_PATH_CREATEALL || mkdirat(NewFd, Token.Ptr, S_IRWXU | S_IRGRP | S_IXGRP | S_IROTH | S_IXOTH) < 0) {
				return BifrostClose(-errno, 2, OldFd, NewFd);
			}

			Error = openat(NewFd, Token.Ptr, O_RDONLY | O_DIRECTORY | O_NONBLOCK);

			if (Error < 0) {
				return BifrostClose(-errno, 2, OldFd, NewFd);
			}
		}

		OldFd = BifrostClose(NewFd, 1, OldFd);
		NewFd = Error;
	}

ExitFunction:
	return BifrostClose(-EEXIST, 2, OldFd, NewFd);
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
//|   BIFROST_PATH_DELETEALL                                                                                    |
//|   Delete the specified directory and all its contents (files, sub-directories...).                          |
//+=============================================================================================================+
//| This function will return 0 on success, and on errors, this function will return a negative number that     |
//| corresponds to the detected error, i.e., -errno.                                                            |
//+=============================================================================================================+
int BifrostDelete(struct BifrostHeap *Heap, const char *Path, unsigned int Flag) {
	if (Path == NULL || Path[0] == '\0') {
		return -EINVAL;
	}

	size_t New = ((strlen(Path) + 1) * 2) + BIFROST_BUFSIZE + __alignof__(struct BifrostDirent);
	int Error = 0;

	if (New > Heap->Cap) {
		Error = BifrostAlloc(&Heap->Ptr, &Heap->Cap, 1, BIFROST_BUFSIZE + New, BIFROST_MEM_RALLOC);

		if (Error < 0) {
			return Error;
		}
	}

	Error = BifrostDirname(Heap, Path);

	if (Error < 0) {
		return Error;
	}

	int OldFd = BifrostOpen(&(struct BifrostHeap) { .Ptr = &Heap->Ptr[Heap->Len + 1], .Len = 0, .Cap = Heap->Cap - (Heap->Len + 1) }, Heap->Ptr, O_RDONLY | O_DIRECTORY | O_NONBLOCK, 0);

	if (OldFd < 0) {
		return OldFd;
	}

	Error = BifrostBasename(Heap, Path);

	if (Error < 0) {
		return BifrostClose(Error, 1, OldFd);
	}

	if (Heap->Ptr[Heap->Len - 1] != BIFROST_PATHSEP[0]) {
		Error = 0;

		if (unlinkat(OldFd, Heap->Ptr, 0) < 0) {
			Error = -errno;
		}

		if (Error == 0 || Error != -EISDIR) {
			return BifrostClose(Error, 1, OldFd);
		}
	}

	if ((Flag & BIFROST_PATH_DELETEALL) != BIFROST_PATH_DELETEALL) {
		Error = 0;

		if (unlinkat(OldFd, Heap->Ptr, AT_REMOVEDIR) < 0) {
			Error = -errno;
		}

		return BifrostClose(Error, 1, OldFd);
	}

	int NewFd = openat(OldFd, Heap->Ptr, O_RDONLY | O_DIRECTORY | O_NONBLOCK | O_NOFOLLOW);

	if (NewFd < 0) {
		return BifrostClose(-errno, 1, OldFd);
	}

	Error = BifrostDelete__(&NewFd, BifrostAlignPtr(&Heap->Ptr[Heap->Len + 1], __alignof__(struct BifrostDirent)), Heap->Cap - Heap->Len - 1 - __alignof__(struct BifrostDirent));

	if (Error == 0) {
		if (unlinkat(OldFd, Heap->Ptr, AT_REMOVEDIR) < 0) {
			Error = -errno;
		}
	}

	return BifrostClose(Error, 2, OldFd, NewFd);
}

//+=============================================================================================================+
//| Flattens and returns the dirname of the provided filepath without accessing the filesystem.                 |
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
	size_t Prefix = 0;
	int Error = BifrostFlatten(Heap, Path, &Prefix);

	if (Error < 0) {
		return Error;
	}

	if (Heap->Len > Prefix && Heap->Ptr[Heap->Len - 1] == BIFROST_PATHSEP[0]) {
		Heap->Len -= 1;
	}

	for (struct BifrostToken Token = { 0 }; BifrostRsplit(&Token, &Heap->Ptr[Prefix], Heap->Len - Prefix, BIFROST_PATHSEP) == 0; /* ( * .*) */) {
		Heap->Len -= Token.Len;

		if (Heap->Len == 0) {
			Heap->Ptr[0] = '.';
			Heap->Len = 1;
		}

		if (Heap->Len > Prefix && Heap->Ptr[Heap->Len - 1] == BIFROST_PATHSEP[0]) {
			Heap->Len -= 1;
		}

		Heap->Ptr[Heap->Len] = '\0';
		return 0;
	}

	// Unreachable.
	return -EFAULT;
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
	return BifrostReadlink(Heap, "/proc/self/exe");
}

//+=============================================================================================================+
//| Normalizes a filepath, removing current directory components (.) and multiple path seperators, without      |
//| accessing the filesystem. Note that this function does not perform any resolution or removal of parent      |
//| directory components (..).                                                                                  |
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
//|                                                                                                             |
//| - Prefix:                                                                                                   |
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

	if (Len + 1 > Heap->Cap) {
		int Error = BifrostAlloc(&Heap->Ptr, &Heap->Cap, 1, BIFROST_BUFSIZE + Len, BIFROST_MEM_RALLOC);

		if (Error < 0) {
			return Error;
		}
	}

	Heap->Len = 0;
	size_t Prefix = (Path[0] != BIFROST_PATHSEP[0]) ? 0 : ((Path[0] == Path[1] && Path[0] != Path[2]) ? 2 : 1);

	if (Prefix != 0) {
		Heap->Len = Prefix;
		(void)memcpy(Heap->Ptr, Path, Heap->Len);

		if (Prefix == Len) {
			goto ExitFunction;
		}
	}

	for (struct BifrostToken Token = { 0 }; BifrostSplit(&Token, (char *)&Path[Prefix], Len - Prefix, BIFROST_PATHSEP) == 0; /* ( * .*) */) {
		if (Token.Len != 0 && (Token.Len != 1 || Token.Ptr[0] != '.')) {
			if (Token.Ind <= Len - Prefix) {
				Token.Len += 1;
			}

			(void)memcpy(&Heap->Ptr[Heap->Len], Token.Ptr, Token.Len);
			Heap->Len += Token.Len;
		}
	}

ExitFunction:
	if (Prefix__ != NULL) {
		*Prefix__ = Prefix;
	}

	if (Heap->Len == 0) {
		Heap->Ptr[0] = '.';
		Heap->Len += 1;
	}

	Heap->Ptr[Heap->Len] = '\0';
	return 0;
}

//+=============================================================================================================+
//| Returns a string containing the filetype extracted from specified file permission bits.                     |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| - Mode:                                                                                                     |
//|   The file permission bits to extract the filetype from.                                                    |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return a const string containing the filetype of the file. The returned string must      |
//| not be passed to free(3) or any dealloction function.                                                       |
//+=============================================================================================================+
const char *BifrostFtype(unsigned int Mode) {
	switch (Mode & S_IFMT) {
		case S_IFBLK:
			return "block device file";

		case S_IFCHR:
			return "character device file";

		case S_IFDIR:
			return "directory";

		case S_IFIFO:
			return "named pipe";

		case S_IFLNK:
			return "symbolic link";

		case S_IFREG:
			return "regular file";

		case S_IFSOCK:
			return "socket file";

		default:
			return "unknown file";
	}
}

//+=============================================================================================================+
//| Reads and returns directory entries from the specified file descriptor.                                     |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| - DirFd:                                                                                                    |
//|   The file descriptor of the directory to read from. DirFd must refer to a valid open file descriptor.      |
//|                                                                                                             |
//| - DirPtr:                                                                                                   |
//|   The memory to store the directory entries into. DirPtr must be passed in as a non-NULL pointer.           |
//|                                                                                                             |
//| - DirLen:                                                                                                   |
//|   The total amount of memory (in bytes) allocated to DirPtr.                                                |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return the amount (in bytes) of directory entries read on success, and on errors, this   |
//| function will return a negative number that corresponds to the detected error, i.e., -errno.                |
//+=============================================================================================================+
long long int BifrostGetdents(int DirFd, struct BifrostDirent *DirPtr, size_t DirLen) {
	if (DirFd < 0 || DirLen == 0 || DirLen >= PTRDIFF_MAX || DirPtr == NULL) {
		return -EINVAL;
	}

#if !defined (SYS_getdents64)
	return -ENOSYS;
#else
	long long int Error = syscall(SYS_getdents64, DirFd, DirPtr, DirLen);
	return (Error < 0) ? -errno : Error;
#endif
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
	char Path[BIFROST_BUFSIZE] = { 0 };

	if (snprintf(Path, BIFROST_BUFSIZE, "/proc/self/fd/%d", File) < 0) {
		return -errno;
	}

	return BifrostReadlink(Heap, Path);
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
//|   The filepath of the file / directory to open. Path must be passed in as a non-NULL pointer to a non-      |
//|   empty, NUL terminated string.                                                                             |
//|                                                                                                             |
//| - OpenFlag:                                                                                                 |
//|   The flags to pass to openat(2). OpenFlag is only applied to the last dirname component of Path.           |
//|                                                                                                             |
//| - OpenMode:                                                                                                 |
//|   The file permission bits to pass to openat(2). OpenMode is only applied to the last dirname component     |
//|   of Path.                                                                                                  |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return the open file descriptor on success, and on errors, this function will return a   |
//| negative number that corresponds to the detected error, i.e., -errno.                                       |
//+=============================================================================================================+
int BifrostOpen(struct BifrostHeap *Heap, const char *Path, int OpenFlag, int OpenMode) {
	int Error = BifrostDirname(Heap, Path);

	if (Error < 0) {
		return Error;
	}

	size_t Prefix = (Path[0] != BIFROST_PATHSEP[0]) ? 0 : ((Path[0] == Path[1] && Path[0] != Path[2]) ? 2 : 1);

	int OldFd = AT_FDCWD;
	int NewFd = AT_FDCWD;

	if (Prefix != 0) {
		char Tmp = Heap->Ptr[Prefix];
		Heap->Ptr[Prefix] = '\0';

		NewFd = openat(NewFd, Heap->Ptr, O_RDONLY | O_DIRECTORY | O_NONBLOCK);
		Heap->Ptr[Prefix] = Tmp;

		if (NewFd < 0) {
			return -errno;
		}
	}

	if (Heap->Len == Prefix || (Heap->Len == 1 && Heap->Ptr[0] == '.')) {
		goto ExitFunction;
	}

	for (struct BifrostToken Token = { 0 }; BifrostSplit(&Token, &Heap->Ptr[Prefix], Heap->Len - Prefix, BIFROST_PATHSEP) == 0; /* ( * .*) */) {
		if (Token.Len == 2 && Token.Ptr[0] == '.' && Token.Ptr[1] == '.') {
			if (OldFd != AT_FDCWD) {
				NewFd = BifrostClose(OldFd, 1, NewFd);
				OldFd = AT_FDCWD;
				continue;
			}

			Error = openat(NewFd, "..", O_RDONLY | O_DIRECTORY | O_NONBLOCK);

			if (Error < 0) {
				return BifrostClose(-errno, 1, NewFd);
			}
			else {
				NewFd = BifrostClose(Error, 1, NewFd);
				continue;
			}
		}

		Token.Ptr[Token.Len] = '\0';
		Error = openat(NewFd, Token.Ptr, O_RDONLY | O_DIRECTORY | O_NONBLOCK);

		if (Error < 0) {
			return BifrostClose(-errno, 2, OldFd, NewFd);
		}

		OldFd = BifrostClose(NewFd, 1, OldFd);
		NewFd = Error;
	}

ExitFunction:
	Error = BifrostBasename(Heap, Path);

	if (Error < 0) {
		return BifrostClose(Error, 2, OldFd, NewFd);
	}

	if (Heap->Len == Prefix && Heap->Ptr[0] == BIFROST_PATHSEP[0]) {
		Error = NewFd;
		NewFd = AT_FDCWD;
	}
	else {
		Error = openat(NewFd, Heap->Ptr, OpenFlag, OpenMode);

		if (Error < 0) {
			Error = -errno;
		}
	}

	return BifrostClose(Error, 2, OldFd, NewFd);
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
//|   The flags to pass to openat(2). OpenFlag is only applied to the last dirname component of Path.           |
//|                                                                                                             |
//| - OpenMode:                                                                                                 |
//|   The file permission bits to pass to openat(2). OpenMode is only applied to the last dirname component     |
//|   of Path.                                                                                                  |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return the open file descriptor on success, and on errors, this function will return a   |
//| negative number that corresponds to the detected error, i.e., -errno.                                       |
//+=============================================================================================================+
//| IMPLEMENTATION                                                                                              |
//+=============================================================================================================+
//| Refer to ../Source/Path.c.                                                                                  |
//+=============================================================================================================+
int BifrostOpenat(struct BifrostHeap *Heap, int DirFd, const char *Path, int OpenFlag, int OpenMode) {
	if (DirFd == AT_FDCWD || DirFd < 0 || Path == NULL || Path[0] == BIFROST_PATHSEP[0]) {
		return -EINVAL;
	}

	int Error = BifrostDirname(Heap, Path);

	if (Error < 0) {
		return Error;
	}

	int OldFd = AT_FDCWD;
	int NewFd = AT_FDCWD;

	if (Heap->Len == 1 && Heap->Ptr[0] == '.') {
		goto ExitFunction;
	}

	for (struct BifrostToken Token = { 0 }; BifrostSplit(&Token, Heap->Ptr, Heap->Len, BIFROST_PATHSEP) == 0; /* ( * .*) */) {
		if (Token.Len == 2 && Token.Ptr[0] == '.' && Token.Ptr[1] == '.') {
			if (OldFd != AT_FDCWD) {
				NewFd = BifrostClose(OldFd, 1, NewFd);
				OldFd = AT_FDCWD;
				continue;
			}

			Error = openat((NewFd == AT_FDCWD) ? DirFd : NewFd, "..", O_RDONLY | O_DIRECTORY | O_NONBLOCK);

			if (Error < 0) {
				return BifrostClose(-errno, 1, NewFd);
			}
			else {
				NewFd = BifrostClose(Error, 1, NewFd);
				continue;
			}
		}

		Token.Ptr[Token.Len] = '\0';
		Error = openat((NewFd == AT_FDCWD) ? DirFd : NewFd, Token.Ptr, O_RDONLY | O_DIRECTORY | O_NONBLOCK);

		if (Error < 0) {
			return BifrostClose(-errno, 2, OldFd, NewFd);
		}

		OldFd = BifrostClose(NewFd, 1, OldFd);
		NewFd = Error;
	}

ExitFunction:
	Error = BifrostBasename(Heap, Path);

	if (Error < 0) {
		return BifrostClose(Error, 2, OldFd, NewFd);
	}

	Error = openat((NewFd == AT_FDCWD) ? DirFd : NewFd, Heap->Ptr, OpenFlag, OpenMode);

	if (Error < 0) {
		Error = -errno;
	}

	return BifrostClose(Error, 2, OldFd, NewFd);
}

//+=============================================================================================================+
//| Reads and returns the target filepath of the specified symbolic link.                                       |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| - Heap:                                                                                                     |
//|   The memory to store the filepath into. Heap must be passed in as a non-NULL pointer and Heap->Cap must    |
//|   be 0 or < PTRDIFF_MAX. Additionally, Heap->Ptr is (re)allocated by this function and must be freed by     |
//|   the caller. Heap is NUL terminated on success.                                                            |
//|                                                                                                             |
//| - Path:                                                                                                     |
//|   The filepath of the file to read. Path must be passed in as a non-NULL pointer to a non-empty, NUL        |
//|   terminated string.                                                                                        |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and on errors, this function will return a negative number that     |
//| corresponds to the detected error, i.e., -errno.                                                            |
//+=============================================================================================================+
int BifrostReadlink(struct BifrostHeap *Heap, const char *Path) {
	if (Heap == NULL || (Heap->Cap != 0 && Heap->Ptr == NULL) || Heap->Cap >= PTRDIFF_MAX || Path == NULL || Path[0] == '\0') {
		return -EINVAL;
	}

	Heap->Len = 0;
	long long int Error = 0;

	while (1) {
		if (Heap->Len + 1 > Heap->Cap) {
			Error = BifrostAlloc(&Heap->Ptr, &Heap->Cap, 1, BIFROST_BUFSIZE + Heap->Len, BIFROST_MEM_RALLOC);

			if (Error < 0) {
				return (int)Error;
			}
		}

		Error = readlink(Path, Heap->Ptr, Heap->Cap);

		if (Error < 0) {
			return -errno;
		}

		Heap->Len = (size_t)Error;

		if (Heap->Len < Heap->Cap) {
			Heap->Ptr[Heap->Len] = '\0';
			return 0;
		}
	}
}

//+=============================================================================================================+
//| Reads and returns the target filepath of the specified symbolic link relative to DirFd.                     |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| - Heap:                                                                                                     |
//|   The memory to store the filepath into. Heap must be passed in as a non-NULL pointer and Heap->Cap must    |
//|   be 0 or < PTRDIFF_MAX. Additionally, Heap->Ptr is (re)allocated by this function and must be freed by     |
//|   the caller. Heap is NUL terminated on success.                                                            |
//|                                                                                                             |
//| - DirFd:                                                                                                    |
//|   The file descriptor of the directory to search for the specified file. DirFd must refer to a valid        |
//|   file descriptor opened with the relevant open(2) flags.                                                   |
//|                                                                                                             |
//| - Path:                                                                                                     |
//|   The filepath of the file to read. Path must be passed in as a non-NULL pointer to a non-empty, NUL        |
//|   terminated string containing a relative filepath.                                                         |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and on errors, this function will return a negative number that     |
//| corresponds to the detected error, i.e., -errno.                                                            |
//+=============================================================================================================+
int BifrostReadlinkat(struct BifrostHeap *Heap, int DirFd, const char *Path) {
	if (Heap == NULL || (Heap->Cap != 0 && Heap->Ptr == NULL) || Heap->Cap >= PTRDIFF_MAX || DirFd == AT_FDCWD || DirFd < 0 || Path == NULL || Path[0] == '\0' || Path[0] == BIFROST_PATHSEP[0]) {
		return -EINVAL;
	}

	Heap->Len = 0;
	long long int Error = 0;

	while (1) {
		if (Heap->Len + 1 > Heap->Cap) {
			Error = BifrostAlloc(&Heap->Ptr, &Heap->Cap, 1, BIFROST_BUFSIZE + Heap->Len, BIFROST_MEM_RALLOC);

			if (Error < 0) {
				return (int)Error;
			}
		}

		Error = readlinkat(DirFd, Path, Heap->Ptr, Heap->Cap);

		if (Error < 0) {
			return -errno;
		}

		Heap->Len = (size_t)Error;

		if (Heap->Len < Heap->Cap) {
			Heap->Ptr[Heap->Len] = '\0';
			return 0;
		}
	}
}
