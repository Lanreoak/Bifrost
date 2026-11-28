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
#include <stdarg.h>
#include <stdint.h>
#include <stdlib.h>

#include "Bifrost.h"

//+=============================================================================================================+
//| Appends the formatted ouput string to Heap, (re)allocating Heap->Ptr as required.                           |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| - Heap:                                                                                                     |
//|   The memory to append the formatted string into. Heap must be passed in as a non-NULL pointer, Heap->Cap   |
//|   must be 0 or < PTRDIFF_MAX and Heap->Len must be 0 or < Heap->Cap. Additionally, Heap->Ptr is             |
//|   (re)allocated by this function and must be freed by the caller. Heap is NUL terminated on success.        |
//|                                                                                                             |
//| - Format:                                                                                                   |
//|   The printf style format string for parsing the variadic arguments. Format must be passed in a non-NULL    |
//|   pointer to a non-empty, NUL terminated string.                                                            |
//|                                                                                                             |
//| - Args:                                                                                                     |
//|   The variable arguments list.                                                                              |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and on errors, this function will return a negative number that     |
//| corresponds to the detected error, i.e., -errno.                                                            |
//+=============================================================================================================+
static int BifrostHeapFormat__(struct BifrostHeap *Heap, const char *Format, va_list Args) {
	va_list Args__;
	va_copy(Args__, Args);

	int Len = vsnprintf(NULL, 0, Format, Args__);
	va_end(Args__);

	if (Len < 0 || Heap->Len >= PTRDIFF_MAX - (size_t)Len - 1) {
		return -ERANGE;
	}

	size_t New = (size_t)Len + Heap->Len + 1;

	if (New > Heap->Cap) {
		int Error = BifrostAlloc(&Heap->Ptr, &Heap->Cap, 1, BIFROST_BUFSIZE + New, BIFROST_MEM_RALLOC);

		if (Error < 0) {
			return Error;
		}
	}

	if (vsnprintf(&Heap->Ptr[Heap->Len], Heap->Cap - Heap->Len, Format, Args) < 0) {
		return -errno;
	}

	Heap->Len += (size_t)Len;
	Heap->Ptr[Heap->Len] = '\0';

	return 0;
}

//+=============================================================================================================+
//| Securely fills the memory range referred to by Ptr with zeroes.                                             |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| - Ptr:                                                                                                      |
//|   The pointer to the memory fill. Ptr must be passed in as a non-NULL pointer.                              |
//|                                                                                                             |
//| - Len:                                                                                                      |
//|   The range / amount of Ptr to fill with zeroes.                                                            |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function has no return value. Invalid function parameters are not handled by this function.            |
//+=============================================================================================================+
static inline void BifrostZeroMemory__(void *Ptr, size_t Len) {
	for (volatile char *Ptr__ = (volatile char *)Ptr; Len > 0; /* ( * .*) */) {
		Len -= 1;
		Ptr__[Len] = 0;
	}
}

//+=============================================================================================================+
//| Computes and returns an aligned length that can hold Cap elements of the specified TypeSize.                |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| - Cap:                                                                                                      |
//|   The amount of objects / elements required. Cap, (Cap * TypeSize) must be > 0 and < PTRDIFF_MAX.           |
//|                                                                                                             |
//| - TypeSize:                                                                                                 |
//|   The size of the type of the required object, i.e., sizeof(T). TypeSize must be > 0 and < PTRDIFF_MAX.     |
//|                                                                                                             |
//| - Align:                                                                                                    |
//|   The alignment of the required object, i.e., alignof(T). Align must be > 0 and < PTRDIFF_MAX.              |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return the computed length. Invalid function parameters are not handled by this          |
//| function.                                                                                                   |
//+=============================================================================================================+
size_t BifrostAlignLen(size_t Cap, size_t TypeSize, size_t Align) {
	return (Cap * TypeSize) + Align - 1;
}

//+=============================================================================================================+
//| Returns a suitably aligned pointer within the specified memory range.                                       |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| - Ptr:                                                                                                      |
//|   The pointer to the allocated memory. Ptr must be passed in as a non-NULL pointer to a memory range        |
//|   allocated using the result of BifrostAlignLen().                                                          |
//|                                                                                                             |
//| - Align:                                                                                                    |
//|   The alignment of the required object, i.e., alignof(T). Align must be > 0 and < PTRDIFF_MAX.              |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return the aligned pointer. Invalid function parameters are not handled by this          |
//| function.                                                                                                   |
//+=============================================================================================================+
void *BifrostAlignPtr(void *Ptr, size_t Align) {
	return &((char *)Ptr)[(Align - ((unsigned long long int)Ptr % Align)) % Align];
}

//+=============================================================================================================+
//| Appends the formatted output string to Heap.                                                                |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| - Heap:                                                                                                     |
//|   The memory to append the formatted string into. Heap must be passed in as a non-NULL pointer, Heap->Cap   |
//|   must be 0 or < PTRDIFF_MAX and Heap->Len must be 0 or < Heap->Cap. Additionally, Heap->Ptr is             |
//|   (re)allocated by this function and must be freed by the caller. Heap is NUL terminated on success.        |
//|                                                                                                             |
//| - Format:                                                                                                   |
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

	va_list Args;
	va_start(Args, Format);

	int Error = BifrostHeapFormat__(Heap, Format, Args);
	va_end(Args);

	return Error;
}

//+=============================================================================================================+
//| Overwrites (or appends) the formatted output string into Heap, and writes the contents of Heap into the     |
//| specified File, until Heap->Len bytes have been written, or an error that is not EINTR is detected.         |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| - Heap:                                                                                                     |
//|   The memory to store the formatted string. Heap must be passed in as a non-NULL pointer, Heap->Cap         |
//|   must be 0 or < PTRDIFF_MAX and Heap->Len must be 0 or < Heap->Cap. Additionally, Heap->Ptr is             |
//|   (re)allocated by this function and must be freed by the caller. Heap is NUL terminated on success.        |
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
//|                                                                                                             |
//|   BIFROST_IO_PROTHEAP                                                                                       |
//|   Do not reset Heap->Len to 0 before writing data into Heap->Ptr. Heap is overwritten with the contents     |
//|   of the formatted output string if this flag is not set.                                                   |
//|                                                                                                             |
//| - Format:                                                                                                   |
//|   The printf style format string for parsing the variadic arguments. Format must be passed in a non-NULL    |
//|   pointer to a non-empty, NUL terminated string.                                                            |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and on errors, this function will return a negative number that     |
//| corresponds to the detected error, i.e., -errno.                                                            |
//+=============================================================================================================+
int BifrostHeapWrite(struct BifrostHeap *Heap, int File, unsigned int Flag, const char *Format, ...) {
	if (Heap == NULL || Heap->Cap >= PTRDIFF_MAX || (Heap->Cap != 0 && Heap->Ptr == NULL) || (Heap->Len != 0 && Heap->Len >= Heap->Cap) || File < 0 || Format == NULL) {
		return -EINVAL;
	}

	if ((Flag & BIFROST_IO_PROTHEAP) != BIFROST_IO_PROTHEAP) {
		Heap->Len = 0;
	}

	va_list Args;
	va_start(Args, Format);

	int Error = BifrostHeapFormat__(Heap, Format, Args);
	va_end(Args);

	return (Error < 0) ? Error : BifrostWrite(Heap->Ptr, Heap->Len, File, Flag);
}

//+=============================================================================================================+
//| (Re)allocates Ptr, handles overflows and updates Cap on success.                                            |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| - Ptr:                                                                                                      |
//|   The memory to (re)allocate. Ptr must be passed in as a non-NULL pointer. Ptr[0] must be a NULL pointer    |
//|   if the BIFROST_MEM_RALLOC flag is not set.                                                                |
//|                                                                                                             |
//| - Cap:                                                                                                      |
//|   The amount of memory currently allocated to Ptr. Cap must be passed in as a non-NULL pointer if the       |
//|   BIFROST_MEM_RALLOC flag is set.                                                                           |
//|                                                                                                             |
//| - TypeSize:                                                                                                 |
//|   The size of the type of the objects in Ptr, i.e., sizeof(Ptr[0][0]).                                      |
//|                                                                                                             |
//| - NewCap:                                                                                                   |
//|   The amount of memory to allocate to Ptr. NewCap must be > Cap[0] if the BIFROST_MEM_RALLOC flag is set.   |
//|                                                                                                             |
//| - Flag:                                                                                                     |
//|   BIFROST_MEM_ZEROED                                                                                        |
//|   Fill the newly allocated memory range with zeroes.                                                        |
//|                                                                                                             |
//|   BIFROST_MEM_RALLOC                                                                                        |
//|   (Re)allocate memory for Ptr using realloc(3) instead of malloc(3).                                        |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and on errors, this function will return a negative number that     |
//| corresponds to the detected error, i.e., -errno.                                                            |
//+=============================================================================================================+
int BifrostAlloc(void *Ptr__, size_t *Cap, size_t TypeSize, size_t NewCap, unsigned int Flag) {
	void **Ptr = (void **)Ptr__;

	if ((Flag & BIFROST_MEM_RALLOC) == BIFROST_MEM_RALLOC) {
		if (Ptr == NULL || Cap == NULL || *Cap >= NewCap || NewCap == 0 || NewCap >= PTRDIFF_MAX || TypeSize == 0 || TypeSize >= PTRDIFF_MAX) {
			return -EINVAL;
		}

		if (NewCap >= (PTRDIFF_MAX / TypeSize)) {
			return -ERANGE;
		}

		void *NewPtr = realloc(*Ptr, NewCap * TypeSize);

		if (NewPtr == NULL) {
			return -errno;
		}

		if ((Flag & BIFROST_MEM_ZEROED) == BIFROST_MEM_ZEROED) {
			BifrostZeroMemory__(&((char *)NewPtr)[*Cap * TypeSize], (NewCap - *Cap) * TypeSize);
		}

		*Ptr = NewPtr;
		*Cap = NewCap;
	}
	else {
		if (Ptr == NULL || *Ptr != NULL || NewCap == 0 || NewCap >= PTRDIFF_MAX || TypeSize == 0 || TypeSize >= PTRDIFF_MAX) {
			return -EINVAL;
		}

		if (NewCap >= (PTRDIFF_MAX / TypeSize)) {
			return -ERANGE;
		}

		*Ptr = malloc(NewCap * TypeSize);

		if (*Ptr == NULL) {
			return -errno;
		}

		if ((Flag & BIFROST_MEM_ZEROED) == BIFROST_MEM_ZEROED) {
			BifrostZeroMemory__((char *)*Ptr, NewCap * TypeSize);
		}

		if (Cap != NULL) {
			*Cap = NewCap;
		}
	}

	return 0;
}

//+=============================================================================================================+
//| Deallocates Ptr.                                                                                            |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| - Ptr:                                                                                                      |
//|   The memory to deallocate. Ptr must be passed in as a NULL pointer or a pointer to memory allocated        |
//|   using BifrostAlloc() or a function in the malloc(3) family.                                               |
//|                                                                                                             |
//| - Cap:                                                                                                      |
//|   The amount of memory currently allocated to Ptr.                                                          |
//|                                                                                                             |
//| - TypeSize:                                                                                                 |
//|   The size of the type of the objects in Ptr, i.e., sizeof(Ptr[0]).                                         |
//|                                                                                                             |
//| - Flag:                                                                                                     |
//|   BIFROST_MEM_ZEROED                                                                                        |
//|   Fill the memory range (Ptr[0]..Ptr[Cap - 1]) with zeroes before deallocating Ptr.                         |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function has no return value. Invalid function parameters are not handled by this function.            |
//+=============================================================================================================+
void BifrostFree(void *Ptr, size_t Cap, size_t TypeSize, unsigned int Flag) {
	if (Ptr != NULL) {
		if ((Flag & BIFROST_MEM_ZEROED) == BIFROST_MEM_ZEROED) {
			BifrostZeroMemory__(Ptr, Cap * TypeSize);
		}

		free(Ptr);
	}
}
