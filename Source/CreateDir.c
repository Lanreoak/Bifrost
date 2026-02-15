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
//| Checks if the provided filepath refers to an existing directory.                                            |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Ptr is the string containing the filepath to check.                                                       |
//| * Flag                                                                                                      |
//|   BIFROST_PATH_FOLLOW                                                                                       |
//|   Follow symbolic links encountered while resolving the filepath to the specified directory.                |
//+=============================================================================================================+
//| PRECONDITIONS                                                                                               |
//+=============================================================================================================+
//| * Ptr must be a non-NULL, non-empty, NUL terminated string.                                                 |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and if an error is detected or if the provided path is not a        |
//| directory, this function will return a negative number that corresponds to the detected error.              |
//+=============================================================================================================+
static int BifrostIsDir__(const char *Ptr, int Flag) {
	if ((Flag & BIFROST_PATH_FOLLOW) == BIFROST_PATH_FOLLOW) {
		struct stat StatBuf = { 0 };
		errno = 0;

		if (stat(Ptr, &StatBuf) == -1 || (StatBuf.st_mode & S_IFMT) != S_IFDIR) {
			return (errno == 0) ? -ENOTDIR : -errno;
		}
	}
	else {
		#if defined(_WIN32)
			DWORD RetVal = GetFileAttributes(Ptr);

			if (RetVal == INVALID_FILE_ATTRIBUTES) {
				return -BifrostMapError(GetLastError());
			}

			if ((RetVal & FILE_ATTRIBUTE_DIRECTORY) != FILE_ATTRIBUTE_DIRECTORY) {
				return -ENOTDIR;
			}

			if ((RetVal & FILE_ATTRIBUTE_REPARSE_POINT) == FILE_ATTRIBUTE_REPARSE_POINT) {
				return -ENOTDIR;
			}
		#else
			struct stat StatBuf = { 0 };
			errno = 0;

			if (lstat(Ptr, &StatBuf) == -1 || (StatBuf.st_mode & S_IFMT) != S_IFDIR) {
				return (errno == 0) ? -ENOTDIR : -errno;
			}
		#endif
	}

	return 0;
}

//+=============================================================================================================+
//| Creates a new directory with the specified permissions. The specified permissions will be implicitly        |
//| masked with the umask of the calling process.                                                               |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Ptr is the string containing the directory to create.                                                     |
//| * Mode is the file permission bit to set when creating the directory.                                       |
//| * Flag                                                                                                      |
//|   BIFROST_PATH_FOLLOW                                                                                       |
//|   Follow symbolic links encountered while resolving the filepath to the specified directory.                |
//+=============================================================================================================+
//| PRECONDITIONS                                                                                               |
//+=============================================================================================================+
//| * Ptr must be a non-NULL, non-empty, NUL terminated string.                                                 |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and if an error is detected, this function will return a negative   |
//| number that corresponds to the detected error.                                                              |
//+=============================================================================================================+
static int BifrostMkdir__(const char *Ptr, unsigned int Mode, int Flag) {
	#if defined(_WIN32)
		(void)Mode;
		int RetVal = (mkdir(Ptr) == -1) ? -errno : 0;
	#else
		int RetVal = (mkdir(Ptr, Mode) == -1) ? -errno : 0;
	#endif

	return (RetVal == -EEXIST && (RetVal = BifrostIsDir__(Ptr, Flag)) == 0) ? -EEXIST : RetVal;
}

//+=============================================================================================================+
//| Creates a new directory in the specified path. Note that by default, this function does not follow any      |
//| symbolic links encountered while resolving the filepath.                                                    |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Path is the BifrostSlice containing the filepath of the directory to create.                              |
//| * Mode is the file permission bit to set when creating the directory.                                       |
//| * Flag                                                                                                      |
//|   BIFROST_PATH_CREATE                                                                                       |
//|   Create all the missing parent directories before creating the specified directory.                        |
//|                                                                                                             |
//|   BIFROST_PATH_FOLLOW                                                                                       |
//|   Follow symbolic links encountered while resolving the filepath to the specified directory.                |
//+=============================================================================================================+
//| PRECONDITIONS                                                                                               |
//+=============================================================================================================+
//| * Path.Ptr must be a non-empty, (optionally) NUL terminated string and Path.Len must be the exact lenth     |
//|   of that string, excluding the terminating NUL byte.                                                       |
//| * Per the requirements of BifrostMalloc(), (Path.Len + 1) must be < (PTRDIFF_MAX - 1).                      |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and if an error is detected, this function will return a negative   |
//| number that corresponds to the detected error.                                                              |
//+=============================================================================================================+
int BifrostCreateDir(struct BifrostSlice Path, unsigned int Mode, int Flag) {
	char Ptr[BIFROST_BUFSIZE];

	struct BifrostString String = { 0 };
	size_t Prefix = 0;

	if (Path.Len + 1 <= BIFROST_BUFSIZE) {
		String.Ptr = Ptr;
		String.Cap = BIFROST_BUFSIZE;
	}

	int RetVal = BifrostNormPath(Path, &Prefix, &String);

	if (RetVal == 0) {
		// Remove trailing path seperator. BifrostNormPath() guarantees only one trailing path seperator
		// can be present, and that String.Len will always be >= 1.
		if (String.Len > 1 && String.Ptr[String.Len - 1] == BIFROST_PATHSEP) {
			String.Ptr[String.Len -= 1] = '\0';
		}

		if ((Flag & BIFROST_PATH_CREATE) != BIFROST_PATH_CREATE) {
			RetVal = BifrostMkdir__(String.Ptr, Mode, Flag);
		}
		else {
			while (Prefix < String.Len + 1) {
				if (String.Ptr[Prefix] == BIFROST_PATHSEP || Prefix == String.Len) {
					String.Ptr[Prefix] = '\0';
					RetVal = BifrostMkdir__(String.Ptr, Mode, Flag);

					if (RetVal < 0 && RetVal != -EEXIST) {
						break;
					}

					if (Prefix != String.Len) {
						String.Ptr[Prefix] = BIFROST_PATHSEP;
					}
				}

				Prefix += 1;
			}
		}
	}

	if (Path.Len + 1 > BIFROST_BUFSIZE) {
		BifrostFree(String.Ptr, String.Cap, sizeof(*String.Ptr), BIFROST_MEM_ERASE);
	}

	return RetVal;
}
