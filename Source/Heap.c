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
#include <limits.h>
#include <stdarg.h>

//+=============================================================================================================+
//| Appends the formatted ouput string to Heap, (re)allocating Heap->Ptr as required.                           |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Fmt is the printf style format string to use for parsing the va_list.                                     |
//| * Args is the variable arguments list.                                                                      |
//+=============================================================================================================+
//| FOREWARNING                                                                                                 |
//+=============================================================================================================+
//| * Heap, Fmt must be passed in as non-NULL pointers.                                                         |
//| * Fmt must contain a valid printf style format string.                                                      |
//| * Heap->Len must be 0 or < Heap->Cap. Additionally, Heap->Ptr is (re)allocated by this function and must    |
//|   be freed by the caller.                                                                                   |
//| * On success, this function adds a terminating NUL byte to Heap->Ptr[Heap->Len].                            |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and on errors, this function will return a negative number that     |
//| corresponds to the detected error.                                                                          |
//+=============================================================================================================+
static int BifrostHeapFmt__(struct BifrostHeap *Heap, const char *Fmt, va_list Args) {
	va_list Args__; int Len = 0;

	if ((va_copy(Args__, Args), Len = vsnprintf(NULL, 0, Fmt, Args__), va_end(Args__), Len) < 0 || Heap->Len >= PTRDIFF_MAX - (size_t)Len - 1 || Heap->Len >= SIZE_MAX - (size_t)Len - 1) {
		return -ERANGE;
	}

	size_t New = (size_t)Len + Heap->Len + 1;
	int Error = 0;

	if (New > Heap->Cap) {
		if ((Error = BifrostMemAlloc((void **)&Heap->Ptr, &Heap->Cap, 1, (BIFROST_BUFSIZE > New) ? BIFROST_BUFSIZE : New, BIFROST_MEM_RALLOC)) < 0) {
			return Error;
		}
	}

	return ((Error = vsnprintf(&Heap->Ptr[Heap->Len], Heap->Cap - Heap->Len, Fmt, Args)) < 0) ? -errno : ((Error == Len) ? (Heap->Ptr[Heap->Len += (size_t)Len] = '\0') : -EFAULT);
}

//+=============================================================================================================+
//| Appends the formatted output string to Heap.                                                                |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Heap is the BifrostHeap structure to append the formatted string to.                                      |
//| * Fmt is the printf style format string to use for parsing the variadic arguments.                          |
//+=============================================================================================================+
//| FOREWARNING                                                                                                 |
//+=============================================================================================================+
//| * Heap, Fmt must be passed in as non-NULL pointers.                                                         |
//| * Fmt must contain a valid printf style format string.                                                      |
//| * Heap->Len must be 0 or < Heap->Cap. Additionally, Heap->Ptr is (re)allocated by this function and must    |
//|   be freed by the caller.                                                                                   |
//| * On success, this function adds a terminating NUL byte to Heap->Ptr[Heap->Len].                            |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and on errors, this function will return a negative number that     |
//| corresponds to the detected error.                                                                          |
//+=============================================================================================================+
int BifrostHeapAppend(struct BifrostHeap *Heap, const char *Fmt, ...) {
	if (Heap == NULL || (Heap->Len != 0 && Heap->Len >= Heap->Cap) || Fmt == NULL) {
		return -EINVAL;
	}

	va_list Args; int Error = 0;
	return (va_start(Args, Fmt), Error = BifrostHeapFmt__(Heap, Fmt, Args), va_end(Args), Error);
}

//+=============================================================================================================+
//| Overwrites Heap with the formatted output string and writes the contents of Heap->Ptr into File, until      |
//| Heap->Len bytes have been written, or an error that is not EINTR is detected.                               |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * File is the FILE stream to write into.                                                                    |
//| * Flag                                                                                                      |
//|   BIFROST_IO_NOBUFFER                                                                                       |
//|   Perform an explicit fflush(3) and setvbuf(3) with _IONBF on the specified FILE before writing into it.    |
//|                                                                                                             |
//|   BIFROST_IO_FLUSHBUF                                                                                       |
//|   Perform an explicit fflush(3) on the specified FILE after writing into it.                                |
//|                                                                                                             |
//|   BIFROST_IO_DBGPRINT                                                                                       |
//|   Escape every control character encountered while writing into the specified FILE.                         |
//| * Fmt is the printf style format string to use for parsing the variadic arguments.                          |
//+=============================================================================================================+
//| FOREWARNING                                                                                                 |
//+=============================================================================================================+
//| * Heap, File, Fmt must be passed in as non-NULL pointers.                                                   |
//| * Fmt must contain a valid printf style format string.                                                      |
//| * Heap->Len must be 0 or < Heap->Cap. Additionally, Heap->Ptr is (re)allocated by this function and must    |
//|   be freed by the caller.                                                                                   |
//| * File must refer to a FILE already opened for writing.                                                     |
//| * The file cursor is not positioned at the start of File before writing into it.                            |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and on errors, this function will return a negative number that     |
//| corresponds to the detected error.                                                                          |
//+=============================================================================================================+
int BifrostHeapFwrite(struct BifrostHeap *Heap, FILE *File, int Flag, const char *Fmt, ...) {
	if (Heap == NULL || (Heap->Len != 0 && Heap->Len >= Heap->Cap) || File == NULL || Fmt == NULL) {
		return -EINVAL;
	}

	va_list Args; int Error = 0;
	return (va_start(Args, Fmt), Error = BifrostHeapFmt__((Heap->Len = 0, Heap), Fmt, Args), va_end(Args), (Error < 0) ? Error : BifrostFwrite(Heap->Ptr, Heap->Len, File, Flag));
}

//+=============================================================================================================+
//| Overwrites Heap with the formatted output string and writes the contents of Heap->Ptr into File, until      |
//| Heap->Len bytes have been written, or an error that is not EINTR is detected.                               |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * File is the file descriptor of the file to write into.                                                    |
//| * Flag                                                                                                      |
//|   BIFROST_IO_SYNCDATA                                                                                       |
//|   Perform an explicit fsync(2) on the specified file descriptor after writing into it.                      |
//|                                                                                                             |
//|   BIFROST_IO_DBGPRINT                                                                                       |
//|   Escape every control character encountered while writing into the specified File.                         |
//| * Fmt is the printf style format string to use for parsing the variadic arguments.                          |
//+=============================================================================================================+
//| FOREWARNING                                                                                                 |
//+=============================================================================================================+
//| * Heap, Fmt must be passed in as non-NULL pointers.                                                         |
//| * Fmt must contain a valid printf style format string.                                                      |
//| * Heap->Len must be 0 or < Heap->Cap. Additionally, Heap->Ptr is (re)allocated by this function and must    |
//|   be freed by the caller.                                                                                   |
//| * File must refer to a file already opened for writing.                                                     |
//| * The file cursor is not positioned at the start of File before writing into it.                            |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and on errors, this function will return a negative number that     |
//| corresponds to the detected error.                                                                          |
//+=============================================================================================================+
int BifrostHeapWrite(struct BifrostHeap *Heap, int File, int Flag, const char *Fmt, ...) {
	if (Heap == NULL || (Heap->Len != 0 && Heap->Len >= Heap->Cap) || File < 0 || Fmt == NULL) {
		return -EINVAL;
	}

	va_list Args; int Error = 0;
	return (va_start(Args, Fmt), Error = BifrostHeapFmt__((Heap->Len = 0, Heap), Fmt, Args), va_end(Args), (Error < 0) ? Error : BifrostWrite(Heap->Ptr, Heap->Len, File, Flag));
}
