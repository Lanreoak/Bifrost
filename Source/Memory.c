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

//+=============================================================================================================+
//| Securely fills the memory range referred to by Ptr with zeroes.                                             |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Ptr:                                                                                                      |
//|   The pointer to the memory fill. Ptr must be passed in as a non-NULL pointer.                              |
//|                                                                                                             |
//| * Len:                                                                                                      |
//|   The range / amount of Ptr to fill with zeroes.                                                            |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function has no return value. Invalid function parameters are not handled by this function.            |
//+=============================================================================================================+
static inline void BifrostZeroMemory__(void *Ptr, size_t Len) {
	for (volatile char *Ptr__ = (volatile char *)Ptr; Len > 0; Ptr__[Len -= 1] = 0);
}

//+=============================================================================================================+
//| Computes and returns an aligned length that can hold Cap elements of the specified TypeSize.                |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Cap:                                                                                                      |
//|   The amount of objects / elements required. Cap must be > 0 and < PTRDIFF_MAX.                             |
//|                                                                                                             |
//| * TypeSize:                                                                                                 |
//|   The size of the type of the required object, i.e., sizeof(T). TypeSize must be > 0 and < PTRDIFF_MAX.     |
//|                                                                                                             |
//| * Align:                                                                                                    |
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
//| * Ptr:                                                                                                      |
//|   The pointer to the allocated memory. Ptr must be passed in as a non-NULL pointer to a memory range        |
//|   allocated using the result of BifrostAlignLen().                                                          |
//|                                                                                                             |
//| * Align:                                                                                                    |
//|   The alignment of the required object, i.e., alignof(T). Align must be > 0 and < PTRDIFF_MAX.              |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return the aligned pointer. Invalid function parameters are not handled by this          |
//| function.                                                                                                   |
//+=============================================================================================================+
void *BifrostAlignPtr(void *Ptr, size_t Align) {
	return (void *)((((unsigned long long int)Ptr + Align - 1) / Align) * Align);
}

//+=============================================================================================================+
//| (Re)allocates Ptr, handles overflows and updates Cap on success.                                            |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Ptr:                                                                                                      |
//|   The memory to (re)allocate. Ptr must be passed in as a non-NULL pointer. Ptr[0] must be a NULL pointer    |
//|   if the BIFROST_MEM_RALLOC flag is not set.                                                                |
//|                                                                                                             |
//| * Cap:                                                                                                      |
//|   The amount of memory currently allocated to Ptr. Cap must be passed in as a non-NULL pointer if the       |
//|   BIFROST_MEM_RALLOC flag is set.                                                                           |
//|                                                                                                             |
//| * TypeSize:                                                                                                 |
//|   The size of the type of the objects in Ptr, i.e., sizeof(Ptr[0][0]).                                      |
//|                                                                                                             |
//| * NewCap:                                                                                                   |
//|   The amount of memory to allocate to Ptr. NewCap must be > Cap[0] if the BIFROST_MEM_RALLOC flag is set.   |
//|                                                                                                             |
//| * Flag:                                                                                                     |
//|   BIFROST_MEM_ZEROED                                                                                        |
//|   Fill the newly allocated memory range with zeroes.                                                        |
//|                                                                                                             |
//|   BIFROST_MEM_RALLOC                                                                                        |
//|   (Re)allocate Ptr using realloc(3) instead of malloc(3).                                                   |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and on errors, this function will return a negative number that     |
//| corresponds to the detected error, i.e., -errno.                                                            |
//+=============================================================================================================+
int BifrostMemAlloc(void **Ptr, size_t *Cap, size_t TypeSize, size_t NewCap, int Flag) {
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

		*Ptr = NewPtr, *Cap = NewCap;
	}
	else {
		if (Ptr == NULL || *Ptr != NULL || NewCap == 0 || NewCap >= PTRDIFF_MAX || TypeSize == 0 || TypeSize >= PTRDIFF_MAX) {
			return -EINVAL;
		}

		if (NewCap >= (PTRDIFF_MAX / TypeSize)) {
			return -ERANGE;
		}

		if ((*Ptr = malloc(NewCap * TypeSize)) == NULL) {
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
//| * Ptr:                                                                                                      |
//|   The memory to deallocate. Ptr must be passed in as a NULL pointer or a pointer to memory allocated        |
//|   using BifrostMemAlloc() or a function in the malloc(3) family.                                            |
//|                                                                                                             |
//| * Cap:                                                                                                      |
//|   The amount of memory currently allocated to Ptr.                                                          |
//|                                                                                                             |
//| * TypeSize:                                                                                                 |
//|   The size of the type of the objects in Ptr, i.e., sizeof(Ptr[0]).                                         |
//|                                                                                                             |
//| * Flag:                                                                                                     |
//|   BIFROST_MEM_ZEROED                                                                                        |
//|   Fill the memory range (Ptr[0]..Ptr[Cap - 1]) with zeroes before deallocating Ptr.                         |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function has no return value. Invalid function parameters are not handled by this function.            |
//+=============================================================================================================+
void BifrostMemFree(void *Ptr, size_t Cap, size_t TypeSize, int Flag) {
	if (Ptr != NULL) {
		if ((Flag & BIFROST_MEM_ZEROED) == BIFROST_MEM_ZEROED) {
			BifrostZeroMemory__(Ptr, Cap * TypeSize);
		}

		free(Ptr);
	}
}
