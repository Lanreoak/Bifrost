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
#include <sys/stat.h>
#include <unistd.h>

#if defined(_WIN32)
	#define BIFROST_CAST(Var__) ((unsigned int)(Var__))
#else
	#define BIFROST_CAST(Var__) ((size_t)(Var__))
#endif

//+=============================================================================================================+
//| Reads the contents of an open FILE into the provided buffer until either Length bytes have been read,       |
//| an EOF has been detected or an error that is not EINTR has been detected, (re)allocating more memory for    |
//| the buffer as needed. Note that the file cursor is not positioned at the start of the file, and that        |
//| StrLen is not set to 0 before reading from the file, allowing the caller to control what part of the file   |
//| is read, and if the provided buffer is overwritten or appended to.                                          |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * StrPtr is the pointer to the pointer of the string to store the contents of the file / stream into.       |
//| * StrLen is the total number of bytes / characters stored in StrPtr.                                        |
//| * StrCap is the total amount of memory allocated to StrPtr.                                                 |
//| * Length is the number of bytes to read from the file. If this parameter is the special value 0, this       |
//|   function will attempt to read the entire file into the provided buffer.                                   |
//| * FilePtr is the pointer to the opened FILE.                                                                |
//| * Flag                                                                                                      |
//|   BIFROST_IO_SIZEHINT                                                                                       |
//|   Estimate the size of the provided file and (re)allocate memory accordingly before reading from it.        |
//|                                                                                                             |
//|   BIFROST_IO_NOBUFFER                                                                                       |
//|   Disable buffering for the provided FILE before reading from it.                                           |
//|                                                                                                             |
//|   BIFROST_IO_NULLBYTE                                                                                       |
//|   Add a terminating NUL byte to the provided buffer after storing data in it.                               |
//+=============================================================================================================+
//| PRECONDITIONS                                                                                               |
//+=============================================================================================================+
//| * StrPtr, StrLen, StrCap must be non-NULL pointers. Additionally StrCap must be >= StrLen and <             |
//|   (PTRDIFF_MAX - 1).                                                                                        |
//| * Per the requirements of BifrostRealloc(), (Length + 1) must be < (PTRDIFF_MAX - 1).                       |
//| * Per the requirements of setvbuf(), if the value of Flag is BIFROST_IO_NOBUFFER, no IO operation should    |
//|   have been performed on the FILE before calling this function.                                             |
//| * FilePtr must refer to a FILE already opened for reading.                                                  |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and if an error is detected, this function will return a negative   |
//| number that corresponds to the detected error.                                                              |
//+=============================================================================================================+
int BifrostFread(char **StrPtr, size_t *StrLen, size_t *StrCap, size_t Length, FILE *FilePtr, int Flag) {
	int RetVal = 0;

	if ((Flag & BIFROST_IO_NOBUFFER) == BIFROST_IO_NOBUFFER) {
		(void)setvbuf(FilePtr, NULL, _IONBF, 0);
	}

	if ((Flag & BIFROST_IO_SIZEHINT) == BIFROST_IO_SIZEHINT) {
		long Position = ftell(FilePtr);
		long SizeHint = (Position != -1 && fseek(FilePtr, 0, SEEK_END) == 0) ? ftell(FilePtr) : -1;

		if (SizeHint != -1 && fseek(FilePtr, Position, SEEK_SET) == -1) {
			return -errno;
		}

		size_t NewCap = *StrLen + 1;
		{
			if (SizeHint <= 0) {
				NewCap += ((Length == 0) ? BIFROST_BUFFER_SIZE : BIFROST_MIN(BIFROST_BUFFER_SIZE, Length));
			}
			else {
				NewCap += ((Length == 0) ? (size_t)SizeHint : BIFROST_MIN((size_t)SizeHint, Length));
			}
		};

		if (NewCap > *StrCap && (RetVal = BifrostRealloc((void **)StrPtr, StrCap, sizeof(**StrPtr), NewCap, 0)) < 0) {
			return RetVal;
		}
	}

	for (size_t TmpLen = Length;;) {
		if (*StrLen == *StrCap) {
			size_t NewCap = 1;
			{
				if (*StrCap == 0) {
					NewCap += ((Length == 0) ? BIFROST_BUFFER_SIZE : BIFROST_MIN(BIFROST_BUFFER_SIZE, Length));
				}
				else {
					NewCap += ((Length == 0) ? *StrCap + (*StrCap / 2) : BIFROST_MIN(*StrCap + (*StrCap / 2), *StrCap + Length));
				}
			};

			if ((RetVal = BifrostRealloc((void **)StrPtr, StrCap, sizeof(**StrPtr), NewCap, 0)) < 0) {
				return RetVal;
			}
		}

		errno = 0;
		size_t ReadLen = fread(*StrPtr + *StrLen, sizeof(**StrPtr), (TmpLen == 0) ? *StrCap - *StrLen : BIFROST_MIN(*StrCap - *StrLen, Length), FilePtr);

		if (errno != 0 && errno != EINTR) {
			RetVal = -errno;
			break;
		}

		if (ReadLen > 0) {
			*StrLen += ReadLen;
			Length = (TmpLen == 0) ? 0 : Length - ReadLen;
		}

		if (feof(FilePtr) != 0 || (TmpLen != 0 && Length == 0)) {
			break;
		}
	}

	if ((Flag & BIFROST_IO_NULLBYTE) == BIFROST_IO_NULLBYTE) {
		(*StrPtr)[*StrLen] = '\0';
	}

	return RetVal;
}

//+=============================================================================================================+
//| Reads the contents of an open file descriptor into the provided buffer until either Length bytes have       |
//| been read, an EOF has been detected or an error that is not EINTR has been detected, (re)allocating         |
//| more memory for the buffer as needed. Note that the file cursor is not positioned at the start of the       |
//| file, and that StrLen is not set to 0 before reading from the file, allowing the caller to control what     |
//| part of the file is read, and if the provided buffer is overwritten or appended to.                         |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * StrPtr is the pointer to the pointer of the string to store the contents of the file / stream into.       |
//| * StrLen is the total number of bytes / characters stored in StrPtr.                                        |
//| * StrCap is the total amount of memory allocated to StrPtr.                                                 |
//| * Length is the number of bytes to read from the file. If this parameter is the special value 0, this       |
//|   function will attempt to read the entire file into the provided buffer.                                   |
//| * FileNo is the integer containing the file descriptor to the opened file.                                  |
//| * Flag                                                                                                      |
//|   BIFROST_IO_SIZEHINT                                                                                       |
//|   Estimate the size of the provided file and (re)allocate memory accordingly before reading from it.        |
//|                                                                                                             |
//|   BIFROST_IO_NULLBYTE                                                                                       |
//|   Add a terminating NUL byte to the provided buffer after storing data in it.                               |
//+=============================================================================================================+
//| PRECONDITIONS                                                                                               |
//+=============================================================================================================+
//| * StrPtr, StrLen, StrCap must be non-NULL pointers. Additionally StrCap must be >= StrLen and <             |
//|   (PTRDIFF_MAX - 1).                                                                                        |
//| * Per the requirements of BifrostRealloc(), (Length + 1) must be < (PTRDIFF_MAX - 1).                       |
//| * FileNo must refer to a file / stream already opened for reading.                                          |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and if an error is detected, this function will return a negative   |
//| number that corresponds to the detected error.                                                              |
//+=============================================================================================================+
int BifrostRead(char **StrPtr, size_t *StrLen, size_t *StrCap, size_t Length, int FileNo, int Flag) {
	int RetVal = 0;

	if ((Flag & BIFROST_IO_SIZEHINT) == BIFROST_IO_SIZEHINT) {
		struct stat StatBuf = { 0 };

		size_t NewCap = *StrLen + 1;
		{
			if (fstat(FileNo, &StatBuf) == -1 || StatBuf.st_size == 0) {
				NewCap += ((Length == 0) ? BIFROST_BUFFER_SIZE : BIFROST_MIN(BIFROST_BUFFER_SIZE, Length));
			}
			else {
				NewCap += ((Length == 0) ? (size_t)StatBuf.st_size : BIFROST_MIN((size_t)StatBuf.st_size, Length));
			}
		};

		if (NewCap > *StrCap && (RetVal = BifrostRealloc((void **)StrPtr, StrCap, sizeof(**StrPtr), NewCap, 0)) < 0) {
			return RetVal;
		}
	}

	for (size_t TmpLen = Length;;) {
		if (*StrLen == *StrCap) {
			size_t NewCap = 1;
			{
				if (*StrCap == 0) {
					NewCap += ((Length == 0) ? BIFROST_BUFFER_SIZE : BIFROST_MIN(BIFROST_BUFFER_SIZE, Length));
				}
				else {
					NewCap += ((Length == 0) ? *StrCap + (*StrCap / 2) : BIFROST_MIN(*StrCap + (*StrCap / 2), *StrCap + Length));
				}
			};

			if ((RetVal = BifrostRealloc((void **)StrPtr, StrCap, sizeof(**StrPtr), NewCap, 0)) < 0) {
				return RetVal;
			}
		}

		errno = 0;
		ssize_t ReadLen = read(FileNo, *StrPtr + *StrLen, BIFROST_CAST((TmpLen == 0) ? *StrCap - *StrLen : BIFROST_MIN(*StrCap - *StrLen, Length)));

		if (errno != 0 && errno != EINTR) {
			RetVal = -errno;
			break;
		}

		if (ReadLen > 0) {
			*StrLen += (size_t)ReadLen;
			Length = (TmpLen == 0) ? 0 : Length - (size_t)ReadLen;
		}

		if (ReadLen == 0 || (TmpLen != 0 && Length == 0)) {
			break;
		}
	}

	if ((Flag & BIFROST_IO_NULLBYTE) == BIFROST_IO_NULLBYTE) {
		(*StrPtr)[*StrLen] = '\0';
	}

	return RetVal;
}
