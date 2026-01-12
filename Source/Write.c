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

#include <Bifrost.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#if defined(_WIN32)
	#define BIFROST_CAST(Var__) ((unsigned int)(Var__))
#else
	#define BIFROST_CAST(Var__) ((size_t)(Var__))
#endif

//+=============================================================================================================+
//| Sync / commit the changes of the specified file descriptor to the underlying storage device.                |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * FileNo is the integer containing the file descriptor to the opened file.                                  |
//+=============================================================================================================+
//| PRECONDITIONS                                                                                               |
//+=============================================================================================================+
//| * FileNo must refer to a file / stream that has already been opened.                                        |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and if an error is detected, this function will return a negative   |
//| number that corresponds to the detected error.                                                              |
//+=============================================================================================================+
static int BifrostFsync__(int FileNo) {
	#if defined(_WIN32)
		return (_commit(FileNo) == -1) ? -errno : 0;
	#else
		return (fsync(FileNo) == -1) ? -errno : 0;
	#endif
}

//+=============================================================================================================+
//| Writes the contents of the provided buffer into the open FILE until StrLen bytes have been written or       |
//| until an error that is not EINTR is detected. Note that the cursor is not positioned at the start of the    |
//| FILE before writing, allowing the caller to control if the stream / file is overwritten or appended to.     |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * StrPtr is the string containing the data to write into the file / stream.                                 |
//| * StrLen is the total number of bytes / characters stored in StrPtr.                                        |
//| * FilePtr is the pointer to the opened FILE.                                                                |
//| * Flag                                                                                                      |
//|   BIFROST_IO_NOBUFFER                                                                                       |
//|   Disable buffering for the provided FILE before writing into it.                                           |
//+=============================================================================================================+
//| PRECONDITIONS                                                                                               |
//+=============================================================================================================+
//| * StrPtr must be a non-NULL, non-empty string, and StrLen must be the exact length of that string           |
//|   excluding the terminating NUL byte. Additionally, StrLen must be < SSIZE_MAX.                             |
//| * FilePtr must refer to a FILE already opened for writing.                                                  |
//| * Per the requirements of setvbuf(), if the value of Flag is BIFROST_IO_NOBUFFER, no IO operation should    |
//|   have been performed on the FILE before calling this function.                                             |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and if an error is detected, this function will return a negative   |
//| number that corresponds to the detected error.                                                              |
//+=============================================================================================================+
int BifrostFwrite(const char *StrPtr, size_t StrLen, FILE *FilePtr, int Flag) {
	int RetVal = 0;

	if ((Flag & BIFROST_IO_NOBUFFER) == BIFROST_IO_NOBUFFER) {
		(void)setvbuf(FilePtr, NULL, _IONBF, 0);
	}

	while (StrLen != 0) {
		errno = 0;
		size_t WriteLen = fwrite(StrPtr, sizeof(*StrPtr), StrLen, FilePtr);

		if (errno != 0 && errno != EINTR) {
			RetVal = -errno;
			break;
		}

		if (WriteLen > 0) {
			StrPtr += WriteLen;
			StrLen -= WriteLen;
		}
	}

	return RetVal;
}

//+=============================================================================================================+
//| Writes the contents of the provided buffer into the open file descriptor until StrLen bytes have been       |
//| written or until an error that is not EINTR is detected. Note that the cursor is not positioned at the      |
//| start of the file before writing, allowing the caller to control if the file is overwritten / appended to.  |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * StrPtr is the string containing the data to write into the file / stream.                                 |
//| * StrLen is the total number of bytes / characters stored in StrPtr.                                        |
//| * FileNo is the integer containing the file descriptor to the opened file.                                  |
//| * Flag                                                                                                      |
//|   BIFROST_IO_SYNCDATA                                                                                       |
//|   Perform an explicit flush to disk after writing to the provided file / stream.                            |
//+=============================================================================================================+
//| PRECONDITIONS                                                                                               |
//+=============================================================================================================+
//| * StrPtr must be a non-NULL, non-empty string, and StrLen must be the exact length of that string           |
//|   excluding the terminating NUL byte. Additionally, StrLen must be < SSIZE_MAX.                             |
//| * FileNo must refer to a file / stream already opened for writing.                                          |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and if an error is detected, this function will return a negative   |
//| number that corresponds to the detected error.                                                              |
//+=============================================================================================================+
int BifrostWrite(const char *StrPtr, size_t StrLen, int FileNo, int Flag) {
	int RetVal = 0;

	while (StrLen != 0) {
		errno = 0;
		ssize_t WriteLen = write(FileNo, StrPtr, BIFROST_CAST(StrLen));

		if (errno != 0 && errno != EINTR) {
			RetVal = -errno;
			break;
		}

		if (WriteLen > 0) {
			StrPtr += (size_t)WriteLen;
			StrLen -= (size_t)WriteLen;
		}
	}

	return (StrLen == 0 && (Flag & BIFROST_IO_SYNCDATA) == BIFROST_IO_SYNCDATA) ? BifrostFsync__(FileNo) : RetVal;
}
