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
#include <stdarg.h>

//+=============================================================================================================+
//| Appends the formatted ouput string to Heap, (re)allocating Heap->Ptr as required.                           |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Heap:                                                                                                     |
//|   The memory to append the formatted string into. Heap must be passed in as non-NULL pointer, Heap->Cap     |
//|   must be 0 or < PTRDIFF_MAX and Heap->Len must be 0 or < Heap->Cap. Additionally, Heap->Ptr is             |
//|   (re)allocated by this function and must be freed by the caller. Heap is NUL terminated on success.        |
//|                                                                                                             |
//| * Format:                                                                                                   |
//|   The printf style format string for parsing the variadic arguments. Format must be passed in a non-NULL    |
//|   pointer to a non-empty, NUL terminated string.                                                            |
//|                                                                                                             |
//| * Args:                                                                                                     |
//|   The variable arguments list.                                                                              |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and on errors, this function will return a negative number that     |
//| corresponds to the detected error, i.e., -errno.                                                            |
//+=============================================================================================================+
static int BifrostHeapFormat__(struct BifrostHeap *Heap, const char *Format, va_list Args) {
	va_list Args__; va_copy(Args__, Args); int Len = vsnprintf(NULL, 0, Format, Args__); va_end(Args__);

	if (Len < 0 || Heap->Len >= PTRDIFF_MAX - (size_t)Len - 1) {
		return -ERANGE;
	}

	size_t New = (size_t)Len + Heap->Len + 1;

	if (New > Heap->Cap) {
		int Error = BifrostMemAlloc((void **)&Heap->Ptr, &Heap->Cap, 1, (BIFROST_BUFSIZE > New) ? BIFROST_BUFSIZE : New, BIFROST_MEM_RALLOC);

		if (Error < 0) {
			return Error;
		}
	}

	return (vsnprintf(&Heap->Ptr[Heap->Len], Heap->Cap - Heap->Len, Format, Args) < 0) ? -errno : (Heap->Ptr[Heap->Len += (size_t)Len] = '\0');
}

//+=============================================================================================================+
//| Appends the formatted output string to Heap.                                                                |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Heap:                                                                                                     |
//|   The memory to append the formatted string into. Heap must be passed in as non-NULL pointer, Heap->Cap     |
//|   must be 0 or < PTRDIFF_MAX and Heap->Len must be 0 or < Heap->Cap. Additionally, Heap->Ptr is             |
//|   (re)allocated by this function and must be freed by the caller. Heap is NUL terminated on success.        |
//|                                                                                                             |
//| * Format:                                                                                                   |
//|   The printf style format string for parsing the variadic arguments. Format must be passed in a non-NULL    |
//|   pointer to a non-empty, NUL terminated string.                                                            |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and on errors, this function will return a negative number that     |
//| corresponds to the detected error, i.e., -errno.                                                            |
//+=============================================================================================================+
int BifrostHeapAppend(struct BifrostHeap *Heap, const char *Format, ...) {
	if (Heap == NULL || Heap->Cap >= PTRDIFF_MAX || (Heap->Cap != 0 && Heap->Ptr == NULL) || (Heap->Len != 0 && Heap->Len >= Heap->Cap) || Format == NULL) {
		return -EINVAL;
	}

	va_list Args; va_start(Args, Format); int Error = BifrostHeapFormat__(Heap, Format, Args); va_end(Args); return Error;
}

//+=============================================================================================================+
//| Overwrites (or appends) the formatted output string into Heap, and writes the contents of Heap into the     |
//| specified File, until Heap->Len bytes have been written, or an error that is not EINTR is detected.         |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Heap:                                                                                                     |
//|   The memory to ovewrite with the formatted string. Heap must be passed in as non-NULL pointer, Heap->Cap   |
//|   must be 0 or < PTRDIFF_MAX and Heap->Len must be 0 or < Heap->Cap. Additionally, Heap->Ptr is             |
//|   (re)allocated by this function and must be freed by the caller. Heap is NUL terminated on success.        |
//|                                                                                                             |
//| * File:                                                                                                     |
//|   The FILE stream to write into. File must be passed in as a non-NULL pointer to a FILE stream already      |
//|   opened for writing. The file cursor is not positioned at the start of the FILE before writing.            |
//|                                                                                                             |
//| * Flag:                                                                                                     |
//|   BIFROST_IO_NOBUFFER                                                                                       |
//|   Perform an explicit fflush(3) and setvbuf(3) with _IONBF on the specified FILE before writing into it.    |
//|                                                                                                             |
//|   BIFROST_IO_FLUSHBUF                                                                                       |
//|   Perform an explicit fflush(3) on the specified FILE after writing into it.                                |
//|                                                                                                             |
//|   BIFROST_IO_DBGPRINT                                                                                       |
//|   Escape every control character encountered while writing into the specified FILE.                         |
//|                                                                                                             |
//|   BIFROST_IO_PROTHEAP                                                                                       |
//|   Do not reset Heap->Len to 0 before writing data into Heap->Ptr. Heap is overwritten with the contents     |
//|   of the formatted output string if this flag is not set.                                                   |
//|                                                                                                             |
//| * Format:                                                                                                   |
//|   The printf style format string for parsing the variadic arguments. Format must be passed in a non-NULL    |
//|   pointer to a non-empty, NUL terminated string.                                                            |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and on errors, this function will return a negative number that     |
//| corresponds to the detected error, i.e., -errno.                                                            |
//+=============================================================================================================+
int BifrostHeapFwrite(struct BifrostHeap *Heap, FILE *File, int Flag, const char *Format, ...) {
	if (Heap == NULL || Heap->Cap >= PTRDIFF_MAX || (Heap->Cap != 0 && Heap->Ptr == NULL) || (Heap->Len != 0 && Heap->Len >= Heap->Cap) || File == NULL || Format == NULL) {
		return -EINVAL;
	}

	if ((Flag & BIFROST_IO_PROTHEAP) != BIFROST_IO_PROTHEAP) {
		Heap->Len = 0;
	}

	va_list Args; va_start(Args, Format); int Error = BifrostHeapFormat__(Heap, Format, Args); va_end(Args); return (Error < 0) ? Error : BifrostFwrite(Heap->Ptr, Heap->Len, File, Flag);
}

//+=============================================================================================================+
//| Overwrites (or appends) the formatted output string into Heap, and writes the contents of Heap into the     |
//| specified File, until Heap->Len bytes have been written, or an error that is not EINTR is detected.         |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Heap:                                                                                                     |
//|   The memory to ovewrite with the formatted string. Heap must be passed in as non-NULL pointer, Heap->Cap   |
//|   must be 0 or < PTRDIFF_MAX and Heap->Len must be 0 or < Heap->Cap. Additionally, Heap->Ptr is             |
//|   (re)allocated by this function and must be freed by the caller. Heap is NUL terminated on success.        |
//|                                                                                                             |
//| * File:                                                                                                     |
//|   The file descriptor of the file to write into. File must refer to a file already opened for writing.      |
//|   The file cursor is not positioned at the start of the file before writing.                                |
//|                                                                                                             |
//| * Flag:                                                                                                     |
//|   BIFROST_IO_SYNCDATA                                                                                       |
//|   Perform an explicit fsync(2) on the specified file descriptor after writing into it.                      |
//|                                                                                                             |
//|   BIFROST_IO_DBGPRINT                                                                                       |
//|   Escape every control character encountered while writing into the specified File.                         |
//|                                                                                                             |
//|   BIFROST_IO_PROTHEAP                                                                                       |
//|   Do not reset Heap->Len to 0 before writing data into Heap->Ptr. Heap is overwritten with the contents     |
//|   of the formatted output string if this flag is not set.                                                   |
//|                                                                                                             |
//| * Format:                                                                                                   |
//|   The printf style format string for parsing the variadic arguments. Format must be passed in a non-NULL    |
//|   pointer to a non-empty, NUL terminated string.                                                            |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and on errors, this function will return a negative number that     |
//| corresponds to the detected error, i.e., -errno.                                                            |
//+=============================================================================================================+
int BifrostHeapWrite(struct BifrostHeap *Heap, int File, int Flag, const char *Format, ...) {
	if (Heap == NULL || Heap->Cap >= PTRDIFF_MAX || (Heap->Cap != 0 && Heap->Ptr == NULL) || (Heap->Len != 0 && Heap->Len >= Heap->Cap) || File < 0 || Format == NULL) {
		return -EINVAL;
	}

	if ((Flag & BIFROST_IO_PROTHEAP) != BIFROST_IO_PROTHEAP) {
		Heap->Len = 0;
	}

	va_list Args; va_start(Args, Format); int Error = BifrostHeapFormat__(Heap, Format, Args); va_end(Args); return (Error < 0) ? Error : BifrostWrite(Heap->Ptr, Heap->Len, File, Flag);
}
