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

#if !defined(__ANDROID__) && !defined(_POSIX_C_SOURCE)
	#define _POSIX_C_SOURCE (200809L)
#endif

#include <Bifrost.h>
#include <errno.h>
#include <fcntl.h>
#include <stdlib.h>
#include <sys/stat.h>

#if defined(_WIN32)
	#define WIN32_LEAN_AND_MEAN (1)
	#include <windows.h>
#endif

//+=============================================================================================================+
//| Checks if the provided file path refers to a directory.                                                     |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * PathBuf is the string containing the file path to check.                                                  |
//| * Flag                                                                                                      |
//|   BIFROST_PATH_FOLLOW_SYMLINKS                                                                              |
//|   Check the file referenced by the link, if the provided file path is a symbolic link.                      |
//+=============================================================================================================+
//| PRECONDITIONS                                                                                               |
//+=============================================================================================================+
//| * PathBuf must be a non-NULL, non-empty string, NUL terminated string.                                      |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and if an error is detected or if the provided path is not a        |
//| directory, this function will return a negative number that corresponds to the detected error.              |
//+=============================================================================================================+
static int BifrostIsDir__(const char *PathBuf, int Flag) {
	if ((Flag & BIFROST_PATH_FOLLOW_SYMLINKS) == BIFROST_PATH_FOLLOW_SYMLINKS) {
		struct stat StatBuf = { 0 };
		errno = 0;

		if (stat(PathBuf, &StatBuf) == -1 || (StatBuf.st_mode & S_IFMT) != S_IFDIR) {
			return (errno == 0) ? -ENOTDIR : -errno;
		}
	}
	else {
		#if defined(_WIN32)
			DWORD RetVal = GetFileAttributes(PathBuf);

			if (RetVal == INVALID_FILE_ATTRIBUTES) {
				return -BifrostMapError(GetLastError());
			}

			if ((RetVal & FILE_ATTRIBUTE_DIRECTORY) != FILE_ATTRIBUTE_DIRECTORY || (RetVal & FILE_ATTRIBUTE_REPARSE_POINT) == FILE_ATTRIBUTE_REPARSE_POINT) {
				return -ENOTDIR;
			}
		#else
			struct stat StatBuf = { 0 };
			errno = 0;

			if (lstat(PathBuf, &StatBuf) == -1 || (StatBuf.st_mode & S_IFMT) != S_IFDIR) {
				return (errno == 0) ? -ENOTDIR : -errno;
			}
		#endif
	}

	return 0;
}

//+=============================================================================================================+
//| Creates a new directory with the specified permissions. The specified permissions will be masked with       |
//| the umask of the calling process.                                                                           |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * PathBuf is the string containing the directory to create.                                                 |
//| * Mode is the integer containing the file permission bits to set when creating the directory.               |
//| * Flag                                                                                                      |
//|   BIFROST_PATH_FOLLOW_SYMLINKS                                                                              |
//|   Check the file referenced by the link, if the provided file path is a symbolic link.                      |
//+=============================================================================================================+
//| PRECONDITIONS                                                                                               |
//+=============================================================================================================+
//| * PathBuf must be a non-NULL, non-empty, NUL terminated string.                                             |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and if an error is detected, this function will return a negative   |
//| number that corresponds to the detected error.                                                              |
//+=============================================================================================================+
static int BifrostMkdir__(const char *PathBuf, unsigned int Mode, int Flag) {
	#if defined(_WIN32)
		(void)Mode;
		int RetVal = (mkdir(PathBuf) == -1) ? -errno : 0;
	#else
		int RetVal = (mkdir(PathBuf, Mode) == -1) ? -errno : 0;
	#endif

	return (RetVal == -EEXIST && (RetVal = BifrostIsDir__(PathBuf, Flag)) == 0) ? -EEXIST : RetVal;
}

//+=============================================================================================================+
//| Frees all memory allocated by BifrostCreateDir() and returns the provided error code.                       |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * ToCreate is the BifrostString structure containing the file path.                                         |
//| * RetVal is the value to return from this function.                                                         |
//+=============================================================================================================+
//| PRECONDITIONS                                                                                               |
//+=============================================================================================================+
//| * ToCreate.StrPtr must be a non-NULL pointer. Additionally, if ToCreate.StrPtr was heap allocated,          |
//|   ToCreate.StrCap must be > BIFROST_BUFFER_SIZE.                                                            |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return whatever value was provided for RetVal.                                           |
//+=============================================================================================================+
static int BifrostExitCreateDir__(struct BifrostString ToCreate, int RetVal) {
	if (ToCreate.StrCap > BIFROST_BUFFER_SIZE) {
		BifrostFree((void **)&ToCreate.StrPtr, ToCreate.StrCap, sizeof(*ToCreate.StrPtr), BIFROST_MEM_ZERO_RANGE);
	}

	return RetVal;
}

//+=============================================================================================================+
//| Creates a new directory in the specified path. Note that by default, this function does not follow any      |
//| encountered symbolic links.                                                                                 |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * PathBuf is the string containing the directory to create.                                                 |
//| * PathLen is the number of bytes stored in PathBuf.                                                         |
//| * Mode is the file permission bits to set when creating the directory.                                      |
//| * Flag                                                                                                      |
//|   BIFROST_PATH_PROCESS_PARENTS                                                                              |
//|   Create all the missing parent components while creating the specified directory.                          |
//|                                                                                                             |
//|   BIFROST_PATH_FOLLOW_SYMLINKS                                                                              |
//|   Follow symbolic links encountered while creating the specified directory.                                 |
//+=============================================================================================================+
//| PRECONDITIONS                                                                                               |
//+=============================================================================================================+
//| * PathBuf must be a non-NULL, non-empty string and PathLen must be the exact length of that string,         |
//|   excluding the terminating NUL byte.                                                                       |
//| * Per the requirements of BifrostMalloc(), (PathLen + 1) must be < (PTRDIFF_MAX - 1).                       |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and if an error is detected, this function will return a negative   |
//| number that corresponds to the detected error.                                                              |
//+=============================================================================================================+
int BifrostCreateDir(const char *PathBuf, size_t PathLen, unsigned int Mode, int Flag) {
	char TmpBuf[BIFROST_BUFFER_SIZE];
	int RetVal = 0;

	struct BifrostString ToCreate = { 0 }; size_t Prefix = 0;
	{
		if (PathLen < BIFROST_BUFFER_SIZE) {
			ToCreate.StrPtr = TmpBuf;
			ToCreate.StrLen = 0;
			ToCreate.StrCap = BIFROST_BUFFER_SIZE;
		}

		if ((RetVal = BifrostNormalizePath(PathBuf, PathLen, &Prefix, &ToCreate.StrPtr, &ToCreate.StrLen, &ToCreate.StrCap)) < 0) {
			return BifrostExitCreateDir__(ToCreate, RetVal);
		}

		if (ToCreate.StrPtr[ToCreate.StrLen - 1] == BIFROST_PATH_SEPERATOR) {
			ToCreate.StrLen -= 1;
			ToCreate.StrPtr[ToCreate.StrLen] = '\0';
		}
	};

	if ((Flag & BIFROST_PATH_PROCESS_PARENTS) != BIFROST_PATH_PROCESS_PARENTS) {
		return BifrostExitCreateDir__(ToCreate, BifrostMkdir__(ToCreate.StrPtr, Mode, Flag));
	}

	for (size_t Cursor = Prefix; Cursor < ToCreate.StrLen + 1; Cursor += 1) {
		if (ToCreate.StrPtr[Cursor] != BIFROST_PATH_SEPERATOR && Cursor != ToCreate.StrLen) {
			continue;
		}

		ToCreate.StrPtr[Cursor] = '\0';

		if ((RetVal = BifrostMkdir__(ToCreate.StrPtr, Mode, Flag)) < 0 && RetVal != -EEXIST) {
			return BifrostExitCreateDir__(ToCreate, RetVal);
		}

		if (Cursor != ToCreate.StrLen) {
			ToCreate.StrPtr[Cursor] = BIFROST_PATH_SEPERATOR;
		}
	}

	return BifrostExitCreateDir__(ToCreate, RetVal);
}
