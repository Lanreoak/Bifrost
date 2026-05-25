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
#include <sys/stat.h>

#if defined(_WIN32)
	#define BIFROST_CAST__(Var__) ((unsigned int)(Var__))
#else
	#define BIFROST_CAST__(Var__) (Var__)
#endif

//+=============================================================================================================+
//| Reads the contents of the specified File into Heap, until either Limit bytes have been read, an EOF has     |
//| been detected, or an error that is not EINTR has been detected.                                             |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Heap is the BifrostHeap structure to store the data read from the file into.                              |
//| * Limit is the maximum number of bytes to read from the file. If this parameter is the special value 0,     |
//|   this function will attempt to read the entire file.                                                       |
//| * File is the FILE stream to read from.                                                                     |
//| * Flag                                                                                                      |
//|   BIFROST_IO_SIZEHINT                                                                                       |
//|   Estimate the size of the specified file and (re)allocate memory accordingly before reading from it.       |
//|                                                                                                             |
//|   BIFROST_IO_NOBUFFER                                                                                       |
//|   Perform an explicit fflush(3) and setvbuf(3) with _IONBF on the specified FILE before reading from it.    |
//+=============================================================================================================+
//| FOREWARNING                                                                                                 |
//+=============================================================================================================+
//| * Heap, File must be passed in as non-NULL pointers.                                                        |
//| * Heap->Len must be 0 or < Heap->Cap. Additionally, Heap->Ptr is (re)allocated by this function and must    |
//|   be freed by the caller.                                                                                   |
//| * File must refer to a FILE already opened for reading.                                                     |
//| * The file cursor is not positioned at the start of File before reading from it.                            |
//| * Heap->Len is not set to 0 by this function before storing data in Heap->Ptr.                              |
//| * On success, this function adds a terminating NUL byte to Heap->Ptr[Heap->Len].                            |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and on errors, this function will return a negative number that     |
//| corresponds to the detected error.                                                                          |
//+=============================================================================================================+
int BifrostFread(struct BifrostHeap *Heap, size_t Limit, FILE *File, int Flag) {
	if (Heap == NULL || (Heap->Len != 0 && Heap->Len >= Heap->Cap) || File == NULL) {
		return -EINVAL;
	}

	if ((Flag & BIFROST_IO_NOBUFFER) == BIFROST_IO_NOBUFFER) {
		if (fflush(File) != 0 || setvbuf(File, NULL, _IONBF, 0) != 0) {
			return -errno;
		}
	}

	int Error = 0;

	if ((Flag & BIFROST_IO_SIZEHINT) == BIFROST_IO_SIZEHINT) {
		long Position = ftell(File);
		long SizeHint = (Position >= 0 && fseek(File, 0, SEEK_END) == 0) ? ftell(File) : -1;

		if (SizeHint >= 0 && fseek(File, Position, SEEK_SET) < 0) {
			return -errno;
		}

		size_t New = Heap->Len + 1 + ((SizeHint <= 0) ? 0 : (size_t)SizeHint);

		if (New > Heap->Cap) {
			if ((Error = BifrostMemAlloc((void **)&Heap->Ptr, &Heap->Cap, 1, (BIFROST_BUFSIZE > New) ? BIFROST_BUFSIZE : New, BIFROST_MEM_RALLOC)) < 0) {
				return Error;
			}
		}
	}

	for (size_t TmpLimit = Limit, Unused = 0, ReadLen = 0;;) {
		if (Heap->Len == Heap->Cap) {
			Unused = Heap->Cap * 2;

			if ((Error = BifrostMemAlloc((void **)&Heap->Ptr, &Heap->Cap, 1, (BIFROST_BUFSIZE > Unused) ? BIFROST_BUFSIZE : Unused, BIFROST_MEM_RALLOC)) < 0) {
				return Error;
			}
		}

		Unused = Heap->Cap - Heap->Len;
		errno = 0;

		ReadLen = fread(&Heap->Ptr[Heap->Len], 1, (TmpLimit == 0) ? Unused : ((Unused > Limit) ? Limit : Unused), File);

		if (errno != 0 && errno != EINTR) {
			return -errno;
		}

		if (ReadLen > 0) {
			Heap->Len += ReadLen;
			Limit -= ((TmpLimit == 0) ? 0 : ReadLen);
		}

		if ((ReadLen == 0 && ferror(File) == 0) || (TmpLimit != 0 && Limit == 0)) {
			break;
		}
	}

	if (Heap->Len == Heap->Cap) {
		if ((Error = BifrostMemAlloc((void **)&Heap->Ptr, &Heap->Cap, 1, Heap->Cap * 2, BIFROST_MEM_RALLOC)) < 0) {
			return Error;
		}
	}

	return (Heap->Ptr[Heap->Len] = '\0');
}

//+=============================================================================================================+
//| Reads the contents of the specified File into Heap, until either Limit bytes have been read, an EOF has     |
//| been detected, or an error that is not EINTR has been detected.                                             |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Heap is the BifrostHeap structure to store the data read from the file into.                              |
//| * Limit is the maximum number of bytes to read from the file. If this parameter is the special value 0,     |
//|   this function will attempt to read the entire file.                                                       |
//| * File is the file descriptor of the file to read from.                                                     |
//| * Flag                                                                                                      |
//|   BIFROST_IO_SIZEHINT                                                                                       |
//|   Estimate the size of the specified file and (re)allocate memory accordingly before reading from it.       |
//+=============================================================================================================+
//| FOREWARNING                                                                                                 |
//+=============================================================================================================+
//| * Heap must be passed in as a non-NULL pointer.                                                             |
//| * Heap->Len must be 0 or < Heap->Cap. Additionally, Heap->Ptr is (re)allocated by this function and must    |
//|   be freed by the caller.                                                                                   |
//| * File must refer to a File already opened for reading.                                                     |
//| * The file cursor is not positioned at the start of File before reading from it.                            |
//| * Heap->Len is not set to 0 by this function before storing data in Heap->Ptr.                              |
//| * On success, this function adds a terminating NUL byte to Heap->Ptr[Heap->Len].                            |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and on errors, this function will return a negative number that     |
//| corresponds to the detected error.                                                                          |
//+=============================================================================================================+
int BifrostRead(struct BifrostHeap *Heap, size_t Limit, int File, int Flag) {
	if (Heap == NULL || (Heap->Len != 0 && Heap->Len >= Heap->Cap) || File < 0) {
		return -EINVAL;
	}

	int Error = 0;

	if ((Flag & BIFROST_IO_SIZEHINT) == BIFROST_IO_SIZEHINT) {
		struct stat Stat = { 0 };
		size_t New = Heap->Len + 1 + ((fstat(File, &Stat) < 0 || Stat.st_size <= 0) ? 0 : (size_t)Stat.st_size);

		if (New > Heap->Cap) {
			if ((Error = BifrostMemAlloc((void **)&Heap->Ptr, &Heap->Cap, 1, (BIFROST_BUFSIZE > New) ? BIFROST_BUFSIZE : New, BIFROST_MEM_RALLOC)) < 0) {
				return Error;
			}
		}
	}

	for (size_t TmpLimit = Limit, Unused = 0;;) {
		if (Heap->Len == Heap->Cap) {
			Unused = Heap->Cap * 2;

			if ((Error = BifrostMemAlloc((void **)&Heap->Ptr, &Heap->Cap, 1, (BIFROST_BUFSIZE > Unused) ? BIFROST_BUFSIZE : Unused, BIFROST_MEM_RALLOC)) < 0) {
				return Error;
			}
		}

		Unused = Heap->Cap - Heap->Len;
		errno = 0;

		ssize_t ReadLen = read(File, &Heap->Ptr[Heap->Len], BIFROST_CAST__((TmpLimit == 0) ? Unused : ((Unused > Limit) ? Limit : Unused)));

		if (errno != 0 && errno != EINTR) {
			return -errno;
		}

		if (ReadLen > 0) {
			Heap->Len += (size_t)ReadLen;
			Limit -= ((TmpLimit == 0) ? 0 : (size_t)ReadLen);
		}

		if (ReadLen == 0 || (TmpLimit != 0 && Limit == 0)) {
			break;
		}
	}

	if (Heap->Len == Heap->Cap) {
		if ((Error = BifrostMemAlloc((void **)&Heap->Ptr, &Heap->Cap, 1, Heap->Cap * 2, BIFROST_MEM_RALLOC)) < 0) {
			return Error;
		}
	}

	return (Heap->Ptr[Heap->Len] = '\0');
}
