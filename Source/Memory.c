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
#include <stdlib.h>

//+=============================================================================================================+
//| Securely fills the memory range referred to by Ptr with zeroes.                                             |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Ptr is the memory to fill.                                                                                |
//| * Len is the range / amount of Ptr to fill with zeroes.                                                     |
//+=============================================================================================================+
//| FOREWARNING                                                                                                 |
//+=============================================================================================================+
//| * Ptr must be passed in as a non-NULL pointer.                                                              |
//| * Len must be a size within the memory range referred to by Ptr.                                            |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function has no return value.                                                                          |
//+=============================================================================================================+
static inline void BifrostZeroMemory__(void *Ptr, size_t Len) {
	volatile unsigned char *Ptr__ = (volatile unsigned char *)Ptr;

	while (Len > 0) {
		Ptr__[Len -= 1] = 0;
	}
}

//+=============================================================================================================+
//| Returns a suitably aligned pointer within the specified memory range.                                       |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Ptr is the pointer to the allocated memory.                                                               |
//| * Align is the required alignment.                                                                          |
//+=============================================================================================================+
//| FOREWARNING                                                                                                 |
//+=============================================================================================================+
//| * Ptr must be passed in as a non-NULL pointer.                                                              |
//| * Align must be > 0 and < UINTPTR_MAX.                                                                      |
//| * Ptr must have been allocated with enough memory to contain the required object.                           |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return a suitably aligned pointer on success, and on errors, this function will return   |
//| NULL.                                                                                                       |
//+=============================================================================================================+
void *BifrostAlignPtr(void *Ptr, size_t Align) {
	if (Ptr == NULL || Align == 0 || Align >= UINTPTR_MAX - (uintptr_t)Ptr) {
		return NULL;
	}

	return (void *)((((uintptr_t)Ptr + Align - 1) / Align) * Align);
}

//+=============================================================================================================+
//| (Re)allocates *Ptr, handles integer overflows in allocation logic and updates *Cap on success.              |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Ptr is the memory to (re)allocate.                                                                        |
//| * Cap is the integer to store the amount of allocated memory into.                                          |
//| * Offset is the size of the type of the objects in *Ptr.                                                    |
//| * NewCap is the number of objects that *Ptr should be able to contain on success.                           |
//| * Flag                                                                                                      |
//|   BIFROST_MEM_ZEROED                                                                                        |
//|   Fill the newly allocated memory range with zeroes.                                                        |
//|                                                                                                             |
//|   BIFROST_MEM_RALLOC                                                                                        |
//|   (Re)allocate *Ptr using realloc(3) instead of malloc(3).                                                  |
//+=============================================================================================================+
//| FOREWARNING                                                                                                 |
//+=============================================================================================================+
//| * If BIFROST_MEM_RALLOC is set in Flag:                                                                     |
//|   - Ptr, Cap must be passed in as non-NULL pointers.                                                        |
//|   - *Cap must be < NewCap.                                                                                  |
//|   Else:                                                                                                     |
//|   - Ptr must be passed in as a non-NULL pointer, and *Ptr must be a NULL pointer.                           |
//|   - Cap can be optionally NULL, if the amount of allocated memory is not needed.                            |
//| * NewCap, Offset, (NewCap * Offset) must be > 0 and < PTRDIFF_MAX.                                          |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and on errors, this function will return a negative number that     |
//| corresponds to the detected error.                                                                          |
//+=============================================================================================================+
int BifrostMemAlloc(void **Ptr, size_t *Cap, size_t Offset, size_t NewCap, int Flag) {
	if ((Flag & BIFROST_MEM_RALLOC) == BIFROST_MEM_RALLOC) {
		if (Ptr == NULL || Cap == NULL || *Cap >= NewCap || NewCap == 0 || Offset == 0) {
			return -EINVAL;
		}

		if (NewCap >= (PTRDIFF_MAX / Offset) || NewCap >= (SIZE_MAX / Offset)) {
			return -ERANGE;
		}

		void *NewPtr = realloc(*Ptr, NewCap * Offset);

		if (NewPtr == NULL) {
			return -errno;
		}

		if ((Flag & BIFROST_MEM_ZEROED) == BIFROST_MEM_ZEROED) {
			BifrostZeroMemory__(&((char *)NewPtr)[*Cap * Offset], (NewCap * Offset) - (*Cap * Offset));
		}

		*Ptr = NewPtr;
		*Cap = NewCap;
	}
	else {
		if (Ptr == NULL || *Ptr != NULL || NewCap == 0 || Offset == 0) {
			return -EINVAL;
		}

		if (NewCap >= (PTRDIFF_MAX / Offset) || NewCap >= (SIZE_MAX / Offset)) {
			return -ERANGE;
		}

		if ((*Ptr = malloc(NewCap * Offset)) == NULL) {
			return -errno;
		}

		if (Cap != NULL) {
			*Cap = NewCap;
		}

		if ((Flag & BIFROST_MEM_ZEROED) == BIFROST_MEM_ZEROED) {
			BifrostZeroMemory__((char *)*Ptr, NewCap * Offset);
		}
	}

	return 0;
}

//+=============================================================================================================+
//| Deallocates Ptr.                                                                                            |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Ptr is the memory to deallocate.                                                                          |
//| * Cap is the total amount of memory already allocated to Ptr.                                               |
//| * Offset is the size of the type of the objects in *Ptr.                                                    |
//| * Flag                                                                                                      |
//|   BIFROST_MEM_ZEROED                                                                                        |
//|   Fill the allocated memory range with zeroes before deallocating it.                                       |
//+=============================================================================================================+
//| FOREWARNING                                                                                                 |
//+=============================================================================================================+
//| * If Ptr is a non-NULL pointer:                                                                             |
//|   - It must have been allocated by BifrostMemAlloc() or a function in the malloc(3) family.                 |
//|   - Cap must refer to the total amount of memory allocated to Ptr.                                          |
//| * Offset must be > 0 and < PTRDIFF_MAX.                                                                     |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function has no return value.                                                                          |
//+=============================================================================================================+
void BifrostMemFree(void *Ptr, size_t Cap, size_t Offset, int Flag) {
	if (Ptr != NULL) {
		if ((Flag & BIFROST_MEM_ZEROED) == BIFROST_MEM_ZEROED) {
			BifrostZeroMemory__(Ptr, Cap * Offset);
		}

		free(Ptr);
	}
}
