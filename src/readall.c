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

#include <bifrost.h>
#include <errno.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <unistd.h>

#ifdef _WIN32
	#define BIFROST_CAST_TYPE unsigned int
#else
	#define BIFROST_CAST_TYPE size_t
#endif

//+-------------------------------------------------------------------------------------------------------------+
//| Reads the contents of an open file / stream into the provided buffer until an EOF is detected or until      |
//| an error that is not EINTR is detected, updating the number of bytes read and (re)allocating more memory    |
//| for the buffer as needed.                                                                                   |
//|                                                                                                             |
//| Note that the provided buffer is not NUL terminated after storing data in it, and that the number of        |
//| bytes read, BufLen, is not set to 0 before reading, allowing the caller to decide if the provided buffer    |
//| is overwritten or appended to.                                                                              |
//+-------------------------------------------------------------------------------------------------------------+
//| PARAMETERS                                                                                                  |
//+-------------------------------------------------------------------------------------------------------------+
//| * Buffer is a borrowed pointer (pointer to a pointer) to the string to store the file / stream contents     |
//|   into.                                                                                                     |
//| * BufLen is the total number of bytes / characters currently stored in Buffer.                              |
//| * BufCap is the total amount of memory allocated to Buffer. i.e., the number of bytes that Buffer can       |
//|   contain before needing to reallocate.                                                                     |
//| * FilePtr is the pointer to the opened FILE.                                                                |
//| * Flag                                                                                                      |
//|   BIFROST_IO_SIZEHINT                                                                                       |
//|   Estimate the size of the provided file / stream before performing the initial memory (re)allocation.      |
//|                                                                                                             |
//|   BIFROST_IO_NOBUFFER                                                                                       |
//|   Disable stream buffering for FilePtr.                                                                     |
//+-------------------------------------------------------------------------------------------------------------+
//| PRECONDITIONS                                                                                               |
//+-------------------------------------------------------------------------------------------------------------+
//| * Buffer, BufLen, BufCap must be non-NULL pointers. Additionally BufCap must be >= BufLen.                  |
//| * FilePtr must refer to a file / stream already opened for reading.                                         |
//| * Per the requirements of setvbuf(), if the value of Flag is BIFROST_IO_NOBUFFER, no IO operation should    |
//|   have occured on the provided stream / file.                                                               |
//+-------------------------------------------------------------------------------------------------------------+
//| RETURN VALUE                                                                                                |
//+-------------------------------------------------------------------------------------------------------------+
//| This function will return 0 on success, and if an error is detected, errno is set accordingly and -1 is     |
//| returned instead.                                                                                           |
//+-------------------------------------------------------------------------------------------------------------+
int BifrostFreadAll(char **Buffer, size_t *BufLen, size_t *BufCap, FILE *FilePtr, int Flag) {
	if ((Flag & BIFROST_IO_NOBUFFER) == BIFROST_IO_NOBUFFER) {
		(void)setvbuf(FilePtr, NULL, _IONBF, 0);
	}

	if ((Flag & BIFROST_IO_SIZEHINT) == BIFROST_IO_SIZEHINT) {
		long Position = ftell(FilePtr);
		long SizeHint = (fseek(FilePtr, 0, SEEK_END) == 0) ? ftell(FilePtr) : -1;

		if (SizeHint != -1 && Position != -1) {
			(void)fseek(FilePtr, Position, SEEK_SET);
		}

		size_t NewCap = (SizeHint == -1) ? BIFROST_IO_DEFAULT_SIZE : ((size_t)SizeHint + 32);

		if (NewCap > *BufCap) {
			if (BifrostRealloc((void **)Buffer, BufCap, sizeof(Buffer[0][0]), NewCap, 0) == -1) {
				return -1;
			}
		}
	}

	while (1) {
		if (*BufLen == *BufCap) {
			size_t NewCap = (*BufCap == 0) ? BIFROST_IO_DEFAULT_SIZE : *BufCap + (*BufCap / 2);

			if (BifrostRealloc((void **)Buffer, BufCap, sizeof(Buffer[0][0]), NewCap, 0) == -1) {
				return -1;
			}
		}

		size_t ReadLen = fread(*Buffer + *BufLen, sizeof(Buffer[0][0]), *BufCap - *BufLen, FilePtr);

		if (ReadLen > 0) {
			*BufLen += ReadLen;
			continue;
		}

		if (errno == EINTR) {
			errno = 0;
			continue;
		}

		return (ferror(FilePtr) == 0) ? 0 : -1;
	}
}

//+-------------------------------------------------------------------------------------------------------------+
//| Reads the contents of an open file descriptor into the provided buffer until an EOF is detected or until    |
//| an error that is not EINTR is detected, updating the number of bytes read and (re)allocating more memory    |
//| for the buffer as needed.                                                                                   |
//|                                                                                                             |
//| Note that the provided buffer is not NUL terminated after storing data in it, and that the number of        |
//| bytes read, BufLen, is not set to 0 before reading, allowing the caller to decide if the provided buffer    |
//| is overwritten or appended to.                                                                              |
//+-------------------------------------------------------------------------------------------------------------+
//| PARAMETERS                                                                                                  |
//+-------------------------------------------------------------------------------------------------------------+
//| * Buffer is a borrowed pointer (pointer to a pointer) to the string to store the file / stream contents     |
//|   into.                                                                                                     |
//| * BufLen is the total number of bytes / characters currently stored in Buffer.                              |
//| * BufCap is the total amount of memory allocated to Buffer. i.e., the number of bytes that Buffer can       |
//|   contain before needing to reallocate.                                                                     |
//| * FileNo is the integer containing the file descriptor to the opened file.                                  |
//| * Flag                                                                                                      |
//|   BIFROST_IO_SIZEHINT                                                                                       |
//|   Estimate the size of the provided file / stream before performing the initial memory (re)allocation.      |
//+-------------------------------------------------------------------------------------------------------------+
//| PRECONDITIONS                                                                                               |
//+-------------------------------------------------------------------------------------------------------------+
//| * Buffer, BufLen, BufCap must be non-NULL pointers. Additionally BufCap must be >= BufLen.                  |
//| * FileNo must refer to a file / stream already opened for reading.                                          |
//| * Per the requirements of setvbuf(), if the value of Flag is BIFROST_IO_NOBUFFER, no IO operation should    |
//|   have occured on the provided stream / file.                                                               |
//+-------------------------------------------------------------------------------------------------------------+
//| RETURN VALUE                                                                                                |
//+-------------------------------------------------------------------------------------------------------------+
//| This function will return 0 on success, and if an error is detected, errno is set accordingly and -1 is     |
//| returned instead.                                                                                           |
//+-------------------------------------------------------------------------------------------------------------+
int BifrostReadAll(char **Buffer, size_t *BufLen, size_t *BufCap, int FileNo, int Flag) {
	if ((Flag & BIFROST_IO_SIZEHINT) == BIFROST_IO_SIZEHINT) {
		struct stat StatBuf = { 0 };
		size_t NewCap = (fstat(FileNo, &StatBuf) == -1) ? BIFROST_IO_DEFAULT_SIZE : ((size_t)StatBuf.st_size + 32);

		if (NewCap > *BufCap) {
			if (BifrostRealloc((void **)Buffer, BufCap, sizeof(Buffer[0][0]), NewCap, 0) == -1) {
				return -1;
			}
		}
	}

	while (1) {
		if (*BufLen == *BufCap) {
			size_t NewCap = (*BufCap == 0) ? BIFROST_IO_DEFAULT_SIZE : *BufCap + (*BufCap / 2);

			if (BifrostRealloc((void **)Buffer, BufCap, sizeof(Buffer[0][0]), NewCap, 0) == -1) {
				return -1;
			}
		}

		ssize_t ReadLen = read(FileNo, *Buffer + *BufLen, (BIFROST_CAST_TYPE)(*BufCap - *BufLen));

		if (ReadLen > 0) {
			*BufLen += (size_t)ReadLen;
			continue;
		}

		if (ReadLen == -1 && errno == EINTR) {
			errno = 0;
			continue;
		}

		return (ReadLen == -1) ? -1 : 0;
	}
}
