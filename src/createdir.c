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

#define _POSIX_C_SOURCE 200809L
#include <bifrost.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

//+-------------------------------------------------------------------------------------------------------------+
//| Creates a new directory in the specified path without following symbolic links.                             |
//|                                                                                                             |
//| If a symbolic link is encountered while creating any component of the specified path, it is not followed,   |
//| and this function will return -1 with errno set to ENOTDIR.                                                 |
//+--------------+----------------------------------------------------------------------------------------------+
//|  PARAMETERS  |                                                                                              |
//+--------------+----------------------------------------------------------------------------------------------+
//| > [INP]: PathBuf is the string containing the directory to create.                                          |
//| > [INP]: PathLen is the total number of bytes in PathBuf.                                                   |
//| > [INP]: Mode is the file permission bits to create the directory with.                                     |
//+--------------+----------------------------------------------------------------------------------------------+
//|    FLAGS     |                                                                                              |
//+--------------+----------------------------------------------------------------------------------------------+
//| > BIFROST_PATH_CREATE_PARENTS                                                                               |
//|   Create all missing parent directory components in the specified path.                                     |
//+--------------+----------------------------------------------------------------------------------------------+
//|  INVARIANTS  |                                                                                              |
//+--------------+----------------------------------------------------------------------------------------------+
//| > PathBuf must be a non-NULL, non-empty, NUL terminated string.                                             |
//+--------------+----------------------------------------------------------------------------------------------+
//| RETURN VALUE |                                                                                              |
//+--------------+----------------------------------------------------------------------------------------------+
//| This function will return 0 on success, and on detected errors, errno is set accordingly and -1 is          |
//| returned instead.                                                                                           |
//+-------------------------------------------------------------------------------------------------------------+
#ifdef _WIN32
	int BifrostCreateDir(const char *PathBuf, size_t PathLen, mode_t Mode, int Flag) {
		if (PathBuf == NULL || PathBuf[0] == '\0') {
			errno = EINVAL;
			return -1;
		}

		char TmpBuf__[BIFROST_PATH_MAX] = { 0 };
		char *PwdBuf = TmpBuf__;

		if (PathLen > BIFROST_PATH_MAX && (PwdBuf = malloc(PathLen * sizeof(char))) == NULL) {
			return -1;
		}
	
		(void)memcpy(PwdBuf, PathBuf, PathLen);
		int RetVal = -1;

		struct stat StatBuf = { 0 };
		(void)Mode;

		for (size_t Cursor = 0; Cursor < PathLen; Cursor += 1) {
			if (PwdBuf[Cursor] == '/') {
				PwdBuf[Cursor] = '\\';
			}
		}

		if (Flag != BIFROST_PATH_CREATE_PARENTS) {
			if ((RetVal = mkdir(PwdBuf)) != 0) {
				if (errno != EEXIST) {
					goto ExitFunction;
				}

				errno = 0;

				if (stat(PwdBuf, &StatBuf) == -1 || (StatBuf.st_mode & S_IFMT) != S_IFDIR) {
					errno = (errno == 0) ? ENOTDIR : errno;
					goto ExitFunction;
				}

				RetVal = 0;
			}

			goto ExitFunction;
		}

		for (size_t Cursor = (PathBuf[0] == '\\') ? 1 : ((PathBuf[1] == ':' && PathBuf[2] == '\\') ? 3 : 0); Cursor < (PathLen + 1); Cursor += 1) {
			if (PathBuf[Cursor] != '\\' && PathBuf[Cursor] != '\0') {
				continue;
			}

			PwdBuf[Cursor] = '\0';

			if ((RetVal = mkdir(PwdBuf)) != 0) {
				if (errno != EEXIST) {
					goto ExitFunction;
				}

				errno = 0;

				if (stat(PwdBuf, &StatBuf) == -1 || (StatBuf.st_mode & S_IFMT) != S_IFDIR) {
					errno = (errno == 0) ? ENOTDIR : errno;
					goto ExitFunction;
				}

				RetVal = 0;
			}

			PwdBuf[Cursor] = (PathBuf[Cursor] == '/') ? '\\' : PathBuf[Cursor];
		}

		ExitFunction: {
			if (PathLen > BIFROST_PATH_MAX) {
				free(PwdBuf);
			}

			return RetVal;
		};
	}
#else
	int BifrostCreateDir(const char *PathBuf, size_t PathLen, mode_t Mode, int Flag) {
		if (PathBuf == NULL || PathBuf[0] == '\0') {
			errno = EINVAL;
			return -1;
		}

		char TmpBuf__[BIFROST_PATH_MAX] = { 0 };
		char *PwdBuf = TmpBuf__;

		if (PathLen > BIFROST_PATH_MAX && (PwdBuf = malloc(PathLen * sizeof(char))) == NULL) {
			return -1;
		}
	
		(void)memcpy(PwdBuf, PathBuf, PathLen);
		int RetVal = -1;

		struct stat StatBuf = { 0 };

		if (Flag != BIFROST_PATH_CREATE_PARENTS) {
			if ((RetVal = mkdir(PwdBuf, Mode)) != 0) {
				if (errno != EEXIST) {
					goto ExitFunction;
				}

				errno = 0;

				if (fstatat(AT_FDCWD, PwdBuf, &StatBuf, AT_SYMLINK_NOFOLLOW) == -1 || (StatBuf.st_mode & S_IFMT) != S_IFDIR) {
					errno = (errno == 0) ? ENOTDIR : errno;
					goto ExitFunction;
				}

				RetVal = 0;
			}

			goto ExitFunction;
		}

		for (size_t Cursor = (PathBuf[0] == '/') ? 1 : 0; Cursor < (PathLen + 1); Cursor += 1) {
			if (PathBuf[Cursor] != '/' && PathBuf[Cursor] != '\0') {
				continue;
			}

			PwdBuf[Cursor] = '\0';

			if ((RetVal = mkdir(PwdBuf, Mode)) != 0) {
				if (errno != EEXIST) {
					goto ExitFunction;
				}

				errno = 0;

				if (fstatat(AT_FDCWD, PwdBuf, &StatBuf, AT_SYMLINK_NOFOLLOW) == -1 || (StatBuf.st_mode & S_IFMT) != S_IFDIR) {
					errno = (errno == 0) ? ENOTDIR : errno;
					goto ExitFunction;
				}

				RetVal = 0;
			}

			PwdBuf[Cursor] = PathBuf[Cursor];
		}

		ExitFunction: {
			if (PathLen > BIFROST_PATH_MAX) {
				free(PwdBuf);
			}

			return RetVal;
		};
	}
#endif
