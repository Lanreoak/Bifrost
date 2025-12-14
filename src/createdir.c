//+-------------------------------------------------------------------------------------------------------------+
//| Copyright (C) 2025 Kolade Ayomide                                                                           |
//+-------------------------------------------------------------------------------------------------------------+
//| This file is part of libbifrost: <https://codeberg.org/lanre/bifrost/>.                                     |
//+-------------------------------------------------------------------------------------------------------------+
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
//+-------------------------------------------------------------------------------------------------------------+

#if !defined(__ANDROID__) && !defined(_POSIX_C_SOURCE)
	#define _POSIX_C_SOURCE 200809L
#endif

#include <bifrost.h>
#include <errno.h>
#include <fcntl.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

//+-------------------------------------------------------------------------------------------------------------+
//| Creates a new directory in the specified path without following encountered symbolic links.                 |
//+-------------------------------------------------------------------------------------------------------------+
//| PARAMETERS                                                                                                  |
//+-------------------------------------------------------------------------------------------------------------+
//| * PathBuf is a NUL terminated string containing the directory to create.                                    |
//| * PathLen is the number of bytes stored in PathBuf.                                                         |
//| * Mode is the file permission bits to set when creating the directory. This parameter does nothing on       |
//|   Windows.                                                                                                  |
//| * Flag                                                                                                      |
//|   BIFROST_PATH_CREATE_PARENTS                                                                               |
//|   Create all missing parent directory components in the specified path.                                     |
//+-------------------------------------------------------------------------------------------------------------+
//| PRECONDITIONS                                                                                               |
//+-------------------------------------------------------------------------------------------------------------+
//| * PathBuf must be a non-NULL, non-empty, NUL terminated string, and PathLen must be the exact length of     |
//|   that string, excluding the NUL terminator.                                                                |
//+-------------------------------------------------------------------------------------------------------------+
//| RETURN VALUE                                                                                                |
//+-------------------------------------------------------------------------------------------------------------+
//| This function will return 0 on success, and if an error is detected, errno is set accordingly and -1 is     |
//| returned instead.                                                                                           |
//+-------------------------------------------------------------------------------------------------------------+
int BifrostCreateDir(const char *PathBuf, size_t PathLen, unsigned int Mode, int Flag) {
	char TmpBuf__[BIFROST_PATH_MAX] = { 0 };

	struct BifrostString PwdBuf = {
		.StrBuf = (PathLen >= BIFROST_PATH_MAX) ? NULL : TmpBuf__,
		.StrLen = 0,
		.StrCap = (PathLen >= BIFROST_PATH_MAX) ? 0 : BIFROST_PATH_MAX,
	};

	int PrefixLen = 0;

	if ((PrefixLen = BifrostNormalizePath(PathBuf, PathLen, &PwdBuf.StrBuf, &PwdBuf.StrLen, &PwdBuf.StrCap)) == -1) {
		if (PathLen >= BIFROST_PATH_MAX && PwdBuf.StrBuf != NULL) {
			free(PwdBuf.StrBuf);
		}

		return -1;
	}

	struct stat StatBuf = { 0 };
	int RetVal = -1;

	#ifdef _WIN32
		(void)Mode;
	#endif

	if (PwdBuf.StrLen >= 1 && PwdBuf.StrBuf[PwdBuf.StrLen - 1] == BIFROST_PATH_SEPERATOR) {
		PwdBuf.StrLen -= 1;
		PwdBuf.StrBuf[PwdBuf.StrLen] = '\0';
	}

	for (size_t Cursor = (size_t)PrefixLen; Cursor < PwdBuf.StrLen + 1; Cursor += 1) {
		if (PwdBuf.StrBuf[Cursor] != BIFROST_PATH_SEPERATOR && Cursor != PwdBuf.StrLen) {
			continue;
		}

		if ((Flag & BIFROST_PATH_CREATE_PARENTS) == BIFROST_PATH_CREATE_PARENTS) {
			PwdBuf.StrBuf[Cursor] = '\0';
		}
		
		#ifdef _WIN32
			if ((RetVal = mkdir(PwdBuf.StrBuf)) != 0) {
				if (errno != EEXIST) {
					goto ExitFunction;
				}

				errno = 0;

				if (stat(PwdBuf.StrBuf, &StatBuf) == -1 || (StatBuf.st_mode & S_IFMT) != S_IFDIR) {
					errno = (errno == 0) ? ENOTDIR : errno;
					goto ExitFunction;
				}

				RetVal = 0;
			}
		#else
			if ((RetVal = mkdir(PwdBuf.StrBuf, Mode)) != 0) {
				if (errno != EEXIST) {
					goto ExitFunction;
				}

				errno = 0;

				if (fstatat(AT_FDCWD, PwdBuf.StrBuf, &StatBuf, AT_SYMLINK_NOFOLLOW) == -1 || (StatBuf.st_mode & S_IFMT) != S_IFDIR) {
					errno = (errno == 0) ? ENOTDIR : errno;
					goto ExitFunction;
				}

				RetVal = 0;
			}
		#endif

		if ((Flag & BIFROST_PATH_CREATE_PARENTS) != BIFROST_PATH_CREATE_PARENTS) {
			goto ExitFunction;
		}

		PwdBuf.StrBuf[Cursor] = (Cursor == PwdBuf.StrLen) ? '\0' : BIFROST_PATH_SEPERATOR;
	}

	ExitFunction: {
		if (PathLen >= BIFROST_PATH_MAX) {
			free(PwdBuf.StrBuf);
		}

		return RetVal;
	};
}
