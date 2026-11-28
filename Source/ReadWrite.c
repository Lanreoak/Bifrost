//+=============================================================================================================+
//| Copyright (C) 2025-2026 Kolade Ayomide                                                                      |
//+=============================================================================================================+
//| This file is part of Bifrost: `https://codeberg.org/Lanre/Bifrost'.                                         |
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

#include <errno.h>
#include <stdint.h>
#include <string.h>
#include <sys/stat.h>

#include "Bifrost.h"

//+=============================================================================================================+
//| Base 16 digits.                                                                                             |
//+=============================================================================================================+
#define BIFROST_HEXDIGITS__ "0123456789ABCDEF"

//+=============================================================================================================+
//| Commit the changes made on the specified file descriptor to the underlying storage device.                  |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| - File:                                                                                                     |
//|   The file descriptor of the opened file. File must refer to a file already opened for reading or writing.  |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and on errors, this function will return a negative number that     |
//| corresponds to the detected error, i.e., -errno.                                                            |
//+=============================================================================================================+
static inline int BifrostFsync__(int File) {
	return (fsync(File) < 0) ? -errno : 0;
}

//+=============================================================================================================+
//| Writes the contents of Ptr into the specified File until Len bytes have been written or an error that is    |
//| not EINTR is detected.                                                                                      |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| - Ptr:                                                                                                      |
//|   The string containing the data to write into the file.                                                    |
//|                                                                                                             |
//| - Len:                                                                                                      |
//|   The amount of data to write from Ptr. Len must be < PTRDIFF_MAX.                                          |
//|                                                                                                             |
//| - File:                                                                                                     |
//|   The file descriptor of the file to write into. File must refer to a file already opened for writing.      |
//|   The file cursor is not positioned at the start of the file before writing.                                |
//|                                                                                                             |
//| - Flag:                                                                                                     |
//|   BIFROST_IO_SYNCDATA                                                                                       |
//|   Perform an explicit fsync(2) on the specified file descriptor after writing into it.                      |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and on errors, this function will return a negative number that     |
//| corresponds to the detected error, i.e., -errno.                                                            |
//+=============================================================================================================+
static int BifrostWrite__(const char *Ptr, size_t Len, int File, unsigned int Flag) {
	for (long long int WriteLen = 0; Len != 0; /* ( * .*) */) {
		errno = 0;
		WriteLen = write(File, Ptr, Len);

		if (errno != 0 && errno != EINTR) {
			return -errno;
		}

		if (WriteLen > 0) {
			Ptr += (size_t)WriteLen;
			Len -= (size_t)WriteLen;
		}
	}

	return ((Flag & BIFROST_IO_SYNCDATA) == BIFROST_IO_SYNCDATA) ? BifrostFsync__(File) : 0;
}

//+=============================================================================================================+
//| Writes the contents of Ptr into the specified File until Len bytes have been written or an error that is    |
//| not EINTR is detected, while escaping every control character encountered.                                  |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| - Ptr:                                                                                                      |
//|   The string containing the data to write into the file.                                                    |
//|                                                                                                             |
//| - Len:                                                                                                      |
//|   The amount of data to write from Ptr. Len must be < PTRDIFF_MAX.                                          |
//|                                                                                                             |
//| - File:                                                                                                     |
//|   The file descriptor of the file to write into. File must refer to a file already opened for writing.      |
//|   The file cursor is not positioned at the start of the file before writing.                                |
//|                                                                                                             |
//| * Flag                                                                                                      |
//|   BIFROST_IO_SYNCDATA                                                                                       |
//|   Perform an explicit fsync(2) on the specified file descriptor after writing into it.                      |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and on errors, this function will return a negative number that     |
//| corresponds to the detected error, i.e., -errno.                                                            |
//+=============================================================================================================+
static int BifrostWriteEscaped__(const char *Ptr, size_t Len, int File, unsigned int Flag) {
	int Error = 0;

	if (Len == 0) {
		goto ExitFunction;
	}

	unsigned char Char = '\0';
	struct BifrostHeap Buf = { .Ptr = (char[BIFROST_BUFSIZE]) { 0 }, .Len = 0, .Cap = BIFROST_BUFSIZE };

	for (size_t Cursor = 0, ToPrint = 0; Cursor < Len + 1; Cursor += 1) {
		if (Cursor != Len && Ptr[Cursor] >= ' ' && Ptr[Cursor] <= '~') {
			ToPrint += 1;
			continue;
		}

		while (ToPrint > Buf.Cap - Buf.Len) {
			(void)memcpy(&Buf.Ptr[Buf.Len], &Ptr[Cursor - ToPrint], Buf.Cap - Buf.Len);
			Error = BifrostWrite__(Buf.Ptr, Buf.Cap, File, 0);

			if (Error < 0) {
				return Error;
			}

			ToPrint -= (Buf.Cap - Buf.Len);
			Buf.Len = 0;
		}

		(void)memcpy(&Buf.Ptr[Buf.Len], &Ptr[Cursor - ToPrint], ToPrint);

		Buf.Len += ToPrint;
		ToPrint = 0;

		if (Cursor == Len) {
			if (Buf.Len != 0) {
				Error = BifrostWrite__(Buf.Ptr, Buf.Len, File, 0);

				if (Error < 0) {
					return Error;
				}
			}

			goto ExitFunction;
		}

		if (Buf.Cap - Buf.Len < 4) {
			Error = BifrostWrite__(Buf.Ptr, Buf.Len, File, 0);

			if (Error < 0) {
				return Error;
			}

			Buf.Len = 0;
		}

		Char = (unsigned char)Ptr[Cursor];

		switch (Char) {
			case '\0':
				Buf.Ptr[Buf.Len] = '\\';
				Buf.Ptr[Buf.Len + 1] = '0';
				Buf.Len += 2;
				break;

			case '\a':
				Buf.Ptr[Buf.Len] = '\\';
				Buf.Ptr[Buf.Len + 1] = 'a';
				Buf.Len += 2;
				break;

			case '\b':
				Buf.Ptr[Buf.Len] = '\\';
				Buf.Ptr[Buf.Len + 1] = 'b';
				Buf.Len += 2;
				break;

			case '\f':
				Buf.Ptr[Buf.Len] = '\\';
				Buf.Ptr[Buf.Len + 1] = 'f';
				Buf.Len += 2;
				break;

			case '\n':
				Buf.Ptr[Buf.Len] = '\\';
				Buf.Ptr[Buf.Len + 1] = 'n';
				Buf.Ptr[Buf.Len + 2] = '\n';
				Buf.Len += 3;
				break;

			case '\r':
				Buf.Ptr[Buf.Len] = '\\';
				Buf.Ptr[Buf.Len + 1] = 'r';
				Buf.Len += 2;
				break;

			case '\t':
				Buf.Ptr[Buf.Len] = '\\';
				Buf.Ptr[Buf.Len + 1] = 't';
				Buf.Len += 2;
				break;

			case '\v':
				Buf.Ptr[Buf.Len] = '\\';
				Buf.Ptr[Buf.Len + 1] = 'v';
				Buf.Len += 2;
				break;

			default:
				Buf.Ptr[Buf.Len] = '\\';
				Buf.Ptr[Buf.Len + 1] = 'x';
				Buf.Ptr[Buf.Len + 2] = BIFROST_HEXDIGITS__[(Char >> 4) & 15];
				Buf.Ptr[Buf.Len + 3] = BIFROST_HEXDIGITS__[Char & 15];
				Buf.Len += 4;
				break;
		}
	}

ExitFunction:
	return (Error < 0 || (Flag & BIFROST_IO_SYNCDATA) != BIFROST_IO_SYNCDATA) ? Error : BifrostFsync__(File);
}

//+=============================================================================================================+
//| Reads the contents of the specified File into Heap, until either Limit bytes have been read, an EOF has     |
//| been detected, or an error that is not EINTR has been detected.                                             |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| - Heap:                                                                                                     |
//|   The memory to append the data read from the File into. Heap must be passed in as a non-NULL pointer,      |
//|   Heap->Cap must be 0 or < PTRDIFF_MAX and Heap->Len must be 0 or < Heap->Cap. Additionally, Heap->Ptr      |
//|   is (re)allocated by this function and must be freed by the caller. Heap is NUL terminated on success.     |
//|                                                                                                             |
//| - Limit:                                                                                                    |
//|   The maximum number of bytes to read from the file. If this parameter is 0, this function will attempt     |
//|   to read the entire file into Heap.                                                                        |
//|                                                                                                             |
//| - File:                                                                                                     |
//|   The file descriptor of the file to read from. File must refer to a file already opened for reading.       |
//|   The file cursor is not positioned at the start of the file before reading from it.                        |
//|                                                                                                             |
//| - Flag:                                                                                                     |
//|   BIFROST_IO_SIZEHINT                                                                                       |
//|   Estimate the size of the specified file and (re)allocate memory accordingly before reading from it. If    |
//|   Limit is specified as a non-zero value, whichever is smaller between Limit and the filesize will be       |
//|   preemptively allocated.                                                                                   |
//|                                                                                                             |
//|   BIFROST_IO_READLINE                                                                                       |
//|   Read up to Limit bytes or return on the first newline character encountered. The behavior of this flag    |
//|   on a file descriptor other than the standard input is undefined.                                          |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and on errors, this function will return a negative number that     |
//| corresponds to the detected error, i.e., -errno.                                                            |
//+=============================================================================================================+
int BifrostRead(struct BifrostHeap *Heap, size_t Limit, int File, unsigned int Flag) {
	if (Heap == NULL || Heap->Cap >= PTRDIFF_MAX || (Heap->Cap != 0 && Heap->Ptr == NULL) || (Heap->Len != 0 && Heap->Len >= Heap->Cap) || File < 0) {
		return -EINVAL;
	}

	int Error = 0;

	if ((Flag & BIFROST_IO_SIZEHINT) == BIFROST_IO_SIZEHINT) {
		struct stat Stat = { 0 };
		size_t New = Heap->Len + 1;

		if (fstat(File, &Stat) == 0) {
			size_t Size = (size_t)Stat.st_size;
			New += ((Limit > Size) ? Size : Limit);
		}

		if (New > Heap->Cap) {
			Error = BifrostAlloc(&Heap->Ptr, &Heap->Cap, 1, BIFROST_BUFSIZE + New, BIFROST_MEM_RALLOC);

			if (Error < 0) {
				return Error;
			}
		}
	}

	long long int ReadLen = -1;

	size_t Unused = 0;
	size_t TmpLimit = Limit;

	while (1) {
		if (Heap->Cap == 0 || Heap->Len >= Heap->Cap - 1) {
			Error = BifrostAlloc(&Heap->Ptr, &Heap->Cap, 1, BIFROST_BUFSIZE + Heap->Len + 1, BIFROST_MEM_RALLOC);

			if (Error < 0) {
				return Error;
			}
		}

		Unused = Heap->Cap - Heap->Len - 1;

		errno = 0;
		ReadLen = read(File, &Heap->Ptr[Heap->Len], (TmpLimit == 0 || Unused <= Limit) ? Unused : Limit);

		if (errno != 0 && errno != EINTR) {
			return -errno;
		}

		if (ReadLen > 0) {
			Heap->Len += (size_t)ReadLen;

			if (TmpLimit != 0) {
				Limit -= (size_t)ReadLen;
			}

			if ((Flag & BIFROST_IO_READLINE) == BIFROST_IO_READLINE) {
				if (Heap->Ptr[Heap->Len - 1] == '\r' || Heap->Ptr[Heap->Len - 1] == '\n') {
					break;
				}
			}
		}

		if (ReadLen == 0 || (TmpLimit != 0 && Limit == 0)) {
			break;
		}
	}

	Heap->Ptr[Heap->Len] = '\0';
	return 0;
}

//+=============================================================================================================+
//| Writes the contents of Ptr into the specified File until Len bytes have been written or an error that is    |
//| not EINTR is detected.                                                                                      |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| - Ptr:                                                                                                      |
//|   The string containing the data to write into the file.                                                    |
//|                                                                                                             |
//| - Len:                                                                                                      |
//|   The amount of data to write from Ptr. Len must be < PTRDIFF_MAX.                                          |
//|                                                                                                             |
//| - File:                                                                                                     |
//|   The file descriptor of the file to write into. File must refer to a file already opened for writing.      |
//|   The file cursor is not positioned at the start of the file before writing.                                |
//|                                                                                                             |
//| - Flag:                                                                                                     |
//|   BIFROST_IO_SYNCDATA                                                                                       |
//|   Perform an explicit fsync(2) on the specified file descriptor after writing into it.                      |
//|                                                                                                             |
//|   BIFROST_IO_DBGPRINT                                                                                       |
//|   Escape every control character encountered while writing into the specified File.                         |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and on errors, this function will return a negative number that     |
//| corresponds to the detected error, i.e., -errno.                                                            |
//+=============================================================================================================+
int BifrostWrite(const char *Ptr, size_t Len, int File, unsigned int Flag) {
	if (File < 0 || Len >= PTRDIFF_MAX || (Ptr == NULL && Len != 0)) {
		return -EINVAL;
	}

	return ((Flag & BIFROST_IO_DBGPRINT) == BIFROST_IO_DBGPRINT) ? BifrostWriteEscaped__(Ptr, Len, File, Flag) : BifrostWrite__(Ptr, Len, File, Flag);
}
