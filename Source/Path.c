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

#include <Bifrost.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <sys/stat.h>

#if defined(_WIN32)
	#if !defined(WIN32_LEAN_AND_MEAN)
		#define WIN32_LEAN_AND_MEAN (1)
	#endif
	#include <windows.h>
#endif

//+=============================================================================================================+
//| Creates a new directory with the specified permissions.                                                     |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Path:                                                                                                     |
//|   The filepath of the directory to create. Path must be passed in as a non-NULL pointer to a non-empty,     |
//|   NUL terminated string.                                                                                    |
//|                                                                                                             |
//| * Mode:                                                                                                     |
//|   The file permission bits to set when creating the directory. The specified permissions bits in Mode       |
//|   are masked with the umask of the calling process by mkdir(2).                                             |
//|                                                                                                             |
//| * Flag:                                                                                                     |
//|   BIFROST_PATH_NOSYMLINK                                                                                    |
//|   Return an error, -ENOTDIR, if Path already exists as a symbolic link. Ordinarily -EEXIST is returned      |
//|   if Path already exists as a directory or a symbolic link to one.                                          |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and on errors, this function will return a negative number that     |
//| corresponds to the detected error, i.e., -errno.                                                            |
//+=============================================================================================================+
static int BifrostCreateDir__(const char *Path, unsigned Mode, int Flag) {
	int Error = 0;

#if defined(_WIN32)
	if (mkdir(Path) == 0 || (Error = -errno) != -EEXIST) {
		return Error;
	}

	if ((Mode = GetFileAttributesA(Path)) == INVALID_FILE_ATTRIBUTES) {
		return -BifrostMapError(GetLastError());
	}

	if ((Mode & FILE_ATTRIBUTE_DIRECTORY) != FILE_ATTRIBUTE_DIRECTORY) {
		return -ENOTDIR;
	}

	return ((Flag & BIFROST_PATH_NOSYMLINK) == BIFROST_PATH_NOSYMLINK && (Mode & FILE_ATTRIBUTE_REPARSE_POINT) == FILE_ATTRIBUTE_REPARSE_POINT) ? -ENOTDIR : Error;
#else
	if (mkdir(Path, Mode) == 0 || (Error = -errno) != -EEXIST) {
		return Error;
	}

	struct stat Stat = { 0 };

	if ((Flag & BIFROST_PATH_NOSYMLINK) == BIFROST_PATH_NOSYMLINK) {
		return (lstat(Path, &Stat) < 0) ? -errno : (((Stat.st_mode & S_IFMT) == S_IFDIR) ? Error : -ENOTDIR);
	}
	else {
		return (stat(Path, &Stat) < 0) ? -errno : (((Stat.st_mode & S_IFMT) == S_IFDIR) ? Error : -ENOTDIR);
	}
#endif
}

//+=============================================================================================================+
//| Deletes the specified directory.                                                                            |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Path:                                                                                                     |
//|   The filepath of the directory to delete. Path must be passed in as a non-NULL pointer to a non-empty,     |
//|   NUL terminated string.                                                                                    |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and on errors, this function will return a negative number that     |
//| corresponds to the detected error, i.e., -errno.                                                            |
//+=============================================================================================================+
static inline int BifrostRemoveDir__(const char *Path) {
	return (rmdir(Path) < 0) ? -errno : 0;
}

//+=============================================================================================================+
//| Deletes the specified file.                                                                                 |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Path:                                                                                                     |
//|   The filepath of the file to delete. Path must be passed in as a non-NULL pointer to a non-empty, NUL      |
//|   terminated string.                                                                                        |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and on errors, this function will return a negative number that     |
//| corresponds to the detected error.                                                                          |
//+=============================================================================================================+
static inline int BifrostRemoveFile__(const char *Path) {
	return (unlink(Path) < 0) ? -errno : 0;
}

//+=============================================================================================================+
//| Recursively deletes the contents of the specified directory.                                                |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Heap:                                                                                                     |
//|   The normalized version of the filepath to delete. Heap must contain a filepath already processed by       |
//|   BifrostNormalize().                                                                                       |
//|   0 or < PTRDIFF_MAX. Additionally, Heap->Ptr is (re)allocated by this function and must be freed by the    |
//|   caller. On success, Heap will contain the NUL-terminated normalized version of the input Path.            |
//|                                                                                                             |
//| * Prefix:                                                                                                   |
//|   The length of the filepath prefix.                                                                        |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and on errors, this function will return a negative number that     |
//| corresponds to the detected error.                                                                          |
//+=============================================================================================================+
static int BifrostRemoveChildren__(struct BifrostHeap *Heap, size_t Prefix) {
	DIR *Dir = opendir(Heap->Ptr);

	if (Dir == NULL) {
		return -errno;
	}

	size_t OldLen = Heap->Len;
	int Error = 0;

	for (struct dirent *Dirent = NULL; (Dirent = readdir(Dir)) != NULL; /* ( x _ x) */) {
		if (Dirent->d_name[0] == '\0' || (Dirent->d_name[0] == '.' && (Dirent->d_name[1] == '\0' || (Dirent->d_name[1] == '.' && Dirent->d_name[2] == '\0')))) {
			continue;
		}

		Error = BifrostHeapAppend(Heap, "%s%s", (Heap->Len == Prefix) ? "" : BIFROST_PATHSEP, Dirent->d_name);

		if (Error < 0) {
			return Error;
		}

		if ((Error = BifrostRemoveFile__(Heap->Ptr)) < 0) {
			if (Error != -EISDIR && Error != -EPERM && Error != -EACCES) {
				return Error;
			}

			if ((Error = BifrostRemoveDir__(Heap->Ptr)) < 0) {
				if (Error != -ENOTEMPTY || (Error = BifrostRemoveChildren__(Heap, Prefix)) < 0 || (Error = BifrostRemoveDir__(Heap->Ptr)) < 0) {
					return Error;
				}
			}
		}

		Heap->Ptr[Heap->Len = OldLen] = '\0';
	}

	return closedir(Dir), 0;
}

//+=============================================================================================================+
//| Creates a new directory in the specified path.                                                              |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Heap:                                                                                                     |
//|   The memory to use in this function. Heap must be passed in as non-NULL pointer and Heap->Cap must be      |
//|   0 or < PTRDIFF_MAX. Additionally, Heap->Ptr is (re)allocated by this function and must be freed by the    |
//|   caller. On success, Heap will contain the NUL-terminated normalized version of the input Path.            |
//|                                                                                                             |
//| * Path:                                                                                                     |
//|   The filepath of the directory to create. Path must be passed in as a non-NULL pointer to a non-empty,     |
//|   NUL terminated string.                                                                                    |
//|                                                                                                             |
//| * Mode:                                                                                                     |
//|   The file permission bits to set when creating the directory.                                              |
//|                                                                                                             |
//| * Flag:                                                                                                     |
//|   BIFROST_PATH_CREATEALL                                                                                    |
//|   Create all the missing parent directories before creating the specified directory. (0755 & ~umask(2))     |
//|   is used as the file permission bits for all created dirname directories.                                  |
//|                                                                                                             |
//|   BIFROST_PATH_NOSYMLINK                                                                                    |
//|   Return an error, -ENOTDIR, if Path already exists as a symbolic link. Ordinarily -EEXIST is returned      |
//|   if Path already exists as a directory or a symbolic link to one. Only the basename is considered, and     |
//|   symbolic links in the dirname components are still followed.                                              |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return the length of the filepath prefix on success, and on errors, this function will   |
//| return a negative number that corresponds to the detected error, i.e., -errno.                              |
//+=============================================================================================================+
long long int BifrostCreateDir(struct BifrostHeap *Heap, const char *Path, unsigned int Mode, int Flag) {
	if (Heap == NULL || (Heap->Cap != 0 && Heap->Ptr == NULL) || Heap->Cap >= PTRDIFF_MAX || Path == NULL || Path[0] == '\0') {
		return -EINVAL;
	}

	long long int Prefix = BifrostNormalize(Heap, Path);

	if (Prefix < 0) {
		return Prefix;
	}

	int Error = 0;

	if ((Flag & BIFROST_PATH_CREATEALL) == BIFROST_PATH_CREATEALL) {
		struct BifrostSlice Slice = { .Ptr = &Heap->Ptr[Prefix], .Len = Heap->Len - (size_t)Prefix };

		if (Slice.Len != 0 && Slice.Ptr[Slice.Len - 1] == BIFROST_PATHSEP[0]) {
			Slice.Len -= 1;
		}

		char Char = '\0';

		for (struct BifrostToken Token = { 0 }; BifrostSplit(&Token, Slice.Ptr, Slice.Len, BIFROST_PATHSEP) == 0; /* ( x _ x) */) {
			if (Token.Ind >= Slice.Len) {
				Slice.Len -= Token.Len;
				break;
			}

			Char = Token.Ptr[Token.Len], Token.Ptr[Token.Len] = '\0', Error = BifrostCreateDir__(Heap->Ptr, S_IRWXU | S_IRGRP | S_IXGRP | S_IROTH | S_IXOTH, 0), Token.Ptr[Token.Len] = Char;

			if (Error < 0 && Error != -EEXIST) {
				return Error;
			}
		}
	}

#if defined(_WIN32)
	return ((Error = BifrostCreateDir__(Heap->Ptr, Mode, Flag)) < 0) ? Error : ((chmod(Heap->Ptr, (mode_t)Mode) < 0) ? -errno : Prefix);
#else
	return ((Error = BifrostCreateDir__(Heap->Ptr, Mode, Flag)) < 0) ? Error : ((fchmodat(AT_FDCWD, Heap->Ptr, (mode_t)Mode, AT_SYMLINK_NOFOLLOW) < 0) ? -errno : Prefix);
#endif
}

//+=============================================================================================================+
//| Creates all the missing parent directories in the specified path.                                           |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Heap:                                                                                                     |
//|   The memory to use in this function. Heap must be passed in as non-NULL pointer and Heap->Cap must be      |
//|   0 or < PTRDIFF_MAX. Additionally, Heap->Ptr is (re)allocated by this function and must be freed by the    |
//|   caller. On success, Heap will contain the NUL-terminated normalized version of the input Path.            |
//|                                                                                                             |
//| * Path:                                                                                                     |
//|   The filepath of the directory to create. Path must be passed in as a non-NULL pointer to a non-empty,     |
//|   NUL terminated string. The basename of the filepath is not created by this function.                      |
//|                                                                                                             |
//| * Mode:                                                                                                     |
//|   The file permission bits to set when creating the directory. The specified permissions bits are only      |
//|   applied to the last dirname component. All leading components are created with (0755 & ~umask(2)).        |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return the length of the filepath prefix on success, and on errors, this function will   |
//| return a negative number that corresponds to the detected error, i.e., -errno.                              |
//+=============================================================================================================+
long long int BifrostCreateDirname(struct BifrostHeap *Heap, const char *Path, unsigned int Mode) {
	if (Heap == NULL || (Heap->Cap != 0 && Heap->Ptr == NULL) || Heap->Cap >= PTRDIFF_MAX || Path == NULL || Path[0] == '\0') {
		return -EINVAL;
	}

	long long int Prefix = BifrostNormalize(Heap, Path);

	if (Prefix < 0) {
		return Prefix;
	}

	struct BifrostSlice Slice = { .Ptr = &Heap->Ptr[Prefix], .Len = Heap->Len - (size_t)Prefix };

	if (Slice.Len != 0 && Slice.Ptr[Slice.Len - 1] == BIFROST_PATHSEP[0]) {
		Slice.Len -= 1;
	}

	int Error = 0; char Char = '\0';

	for (struct BifrostToken Token = { 0 }; BifrostSplit(&Token, Slice.Ptr, Slice.Len, BIFROST_PATHSEP) == 0; /* ( x _ x) */) {
		if (Token.Ind >= Slice.Len) {
			Slice.Len -= Token.Len;
			break;
		}

		Char = Token.Ptr[Token.Len], Token.Ptr[Token.Len] = '\0', Error = BifrostCreateDir__(Heap->Ptr, S_IRWXU | S_IRGRP | S_IXGRP | S_IROTH | S_IXOTH, 0), Token.Ptr[Token.Len] = Char;

		if (Error < 0 && Error != -EEXIST) {
			return Error;
		}
	}

	if (Slice.Len > 0 && Error == 0) {
	#if defined(_WIN32)
		Char = Slice.Ptr[Slice.Len - 1], Slice.Ptr[Slice.Len - 1] = '\0', Error = (chmod(Heap->Ptr, (mode_t)Mode) < 0) ? -errno : 0, Slice.Ptr[Slice.Len - 1] = Char;
	#else
		Char = Slice.Ptr[Slice.Len - 1], Slice.Ptr[Slice.Len - 1] = '\0', Error = (fchmodat(AT_FDCWD, Heap->Ptr, (mode_t)Mode, AT_SYMLINK_NOFOLLOW) < 0) ? -errno : 0, Slice.Ptr[Slice.Len - 1] = Char;
	#endif
	}

	return (Error < 0) ? Error : Prefix;
}

//+=============================================================================================================+
//| Detects and returns the length of the filepath prefix.                                                      |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Heap:                                                                                                     |
//|   The filepath to process. Heap must refer to a filepath returned by BifrostExecPath().                     |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return the length of the filepath prefix.                                                |
//+=============================================================================================================+
static long long int BifrostCountPathPrefix__(struct BifrostHeap *Heap) {
	long long int Prefix = (Heap->Len >= 1 && Heap->Ptr[0] == BIFROST_PATHSEP[0]) ? 1 : 0;

#if defined(_WIN32)
	if (Heap->Len >= 3 && Heap->Ptr[0] == BIFROST_PATHSEP[0] && (Heap->Ptr[0] == Heap->Ptr[1] || Heap->Ptr[1] == '?') && Heap->Ptr[2] == '?') {
		if (Heap->Len == 3 || Heap->Ptr[0] == Heap->Ptr[3]) {
			return (Heap->Len == 3) ? 3 : 4;
		}
	}

	if (Heap->Len >= 3 && Heap->Ptr[0] == BIFROST_PATHSEP[0] && Heap->Ptr[0] == Heap->Ptr[1] && Heap->Ptr[2] == '.') {
		if (Heap->Len == 3 || Heap->Ptr[0] == Heap->Ptr[3]) {
			return (Heap->Len == 3) ? 3 : 4;
		}
	}

	if (Heap->Len >= 2 && BifrostIsAlpha(Heap->Ptr[0]) == 0 && Heap->Ptr[1] == ':') {
		if (Heap->Len == 2 || Heap->Ptr[2] == BIFROST_PATHSEP[0]) {
			return (Heap->Len == 2) ? 2 : 3;
		}
	}

	if (Heap->Len >= 2 && Heap->Ptr[0] == BIFROST_PATHSEP[0] && Heap->Ptr[0] == Heap->Ptr[1] && (Heap->Len == 2 || Heap->Ptr[0] != Heap->Ptr[2])) {
		int Seen = 0; Prefix = 2;

		for (struct BifrostToken Token = { 0 }; BifrostSplit(&Token, &Heap->Ptr[2], Heap->Len - 2, BIFROST_PATHSEP) == 0 && Seen < 2; Seen += 1) {
			Prefix += (long long int)(Token.Len + 1);
		}
	}
#else
	if (Prefix == 1) {
		if (Heap->Len >= 2 && Heap->Ptr[0] == Heap->Ptr[1] && (Heap->Len == 2 || Heap->Ptr[0] != Heap->Ptr[2])) {
			Prefix = 2;
		}
	}
#endif

	return Prefix;
}

//+=============================================================================================================+
//| Extracts and returns the absolute filepath to the current executable.                                       |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Heap:                                                                                                     |
//|   The memory to store the executable filepath into. Heap must be passed in as non-NULL pointer and          |
//|   Heap->Cap must be 0 or < PTRDIFF_MAX. Additionally, Heap->Ptr is (re)allocated by this function and       |
//|   must be freed by the caller. Heap is NUL terminated on success.                                           |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return the length of the filepath prefix on success, and on errors, this function will   |
//| return a negative number that corresponds to the detected error, i.e., -errno.                              |
//+=============================================================================================================+
long long int BifrostExecPath(struct BifrostHeap *Heap) {
	if (Heap == NULL || (Heap->Cap != 0 && Heap->Ptr == NULL) || Heap->Cap >= PTRDIFF_MAX) {
		return -EINVAL;
	}

#if !defined(_WIN32) && !defined(__linux__)
	return -ENOSYS;
#else
	long long int Error = 0;

	for (long long int Len = 0; /* ( x _ x ) */; /* ( x _ x) */) {
		if (Heap->Cap == 0 || Heap->Len >= Heap->Cap - 1) {
			Error = BifrostMemAlloc((void **)&Heap->Ptr, &Heap->Cap, 1, (BIFROST_BUFSIZE > (Heap->Len * 2) + 1) ? BIFROST_BUFSIZE : (Heap->Len * 2) + 1, BIFROST_MEM_RALLOC);

			if (Error < 0) {
				return Error;
			}
		}

	#if defined(_WIN32)
		Len = GetModuleFileNameA(NULL, Heap->Ptr, (DWORD)Heap->Cap);

		if (Len == 0) {
			return -BifrostMapError(GetLastError());
		}
	#else
		Len = readlink("/proc/self/exe", Heap->Ptr, Heap->Cap);

		if (Len < 0) {
			return -errno;
		}
	#endif
		
		if ((Heap->Len = (size_t)Len) < Heap->Cap) {
			return Heap->Ptr[Heap->Len] = '\0', BifrostCountPathPrefix__(Heap);
		}
	}
#endif
}

//+=============================================================================================================+
//| Deletes the file / directory in the specified path.                                                         |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Heap:                                                                                                     |
//|   The memory to use in this function. Heap must be passed in as non-NULL pointer and Heap->Cap must be      |
//|   0 or < PTRDIFF_MAX. Additionally, Heap->Ptr is (re)allocated by this function and must be freed by the    |
//|   caller. On success, Heap will contain the NUL-terminated normalized version of the input Path.            |
//|                                                                                                             |
//| * Path:                                                                                                     |
//|   The filepath of the file / directory to delete. Path must be passed in as a non-NULL pointer to a         |
//|   non-empty, NUL terminated string.                                                                         |
//|                                                                                                             |
//| * Flag:                                                                                                     |
//|   BIFROST_PATH_REMOVEALL                                                                                    |
//|   Delete Path and all its contents (files, sub-directories...).                                             |
//+=============================================================================================================+
//| This function will return the length of the filepath prefix on success, and on errors, this function will   |
//| return a negative number that corresponds to the detected error, i.e., -errno.                              |
//+=============================================================================================================+
long long int BifrostRemove(struct BifrostHeap *Heap, const char *Path, int Flag) {
	if (Heap == NULL || (Heap->Cap != 0 && Heap->Ptr == NULL) || Heap->Cap >= PTRDIFF_MAX || Path == NULL || Path[0] == '\0') {
		return -EINVAL;
	}

	long long int Prefix = BifrostNormalize(Heap, Path);

	if (Prefix < 0) {
		return Prefix;
	}

	if (Heap->Len > (size_t)Prefix && Heap->Ptr[Heap->Len - 1] == BIFROST_PATHSEP[0]) {
		goto RemoveDirectory;
	}

	int Error = BifrostRemoveFile__(Heap->Ptr);

	if (Error == 0) {
		return Prefix;
	}

	if (Error != -EISDIR && Error != -EPERM && Error != -EACCES) {
		return Error;
	}

RemoveDirectory:
	if ((Flag & BIFROST_PATH_REMOVEALL) == BIFROST_PATH_REMOVEALL) {
		Error = BifrostRemoveChildren__(Heap, (size_t)Prefix);

		if (Error < 0) {
			return Error;
		}
	}

	return ((Error = BifrostRemoveDir__(Heap->Ptr)) < 0) ? Error : Prefix;
}
