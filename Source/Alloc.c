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
#include <string.h>

//+=============================================================================================================+
//| Frees / deallocates the memory referred to by Ptr.                                                          |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Ptr is the pointer to the memory to deallocate.                                                           |
//| * Cap is the total amount of allocated memory.                                                              |
//| * Offset is the size of the type of the objects in *Ptr.                                                    |
//| * Flag                                                                                                      |
//|   BIFROST_MEM_ERASE                                                                                         |
//|   Memset the memory range referred to by Ptr to 0 before deallocating it.                                   |
//+=============================================================================================================+
//| PRECONDITIONS                                                                                               |
//+=============================================================================================================+
//| * Ptr must be a non-NULL pointer. Additionally, Cap must be the total amount of memory allocated to Ptr.    |
//| * Offset must be > 0.                                                                                       |
//| * Cap, (Cap * Offset) must be < than PTRDIFF_MAX.                                                           |
//| * Per the requirements of free(3), Ptr must have been allocated by a previous call to malloc(3).            |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function has no return value.                                                                          |
//+=============================================================================================================+
void BifrostFree(void *Ptr, size_t Cap, size_t Offset, int Flag) {
	if (Ptr != NULL) {
		if ((Flag & BIFROST_MEM_ERASE) == BIFROST_MEM_ERASE) {
			(void)BifrostMemSet(Ptr, 0, Cap * Offset);
		}

		free(Ptr);
	}
}

//+=============================================================================================================+
//| Allocates memory to *Ptr, handles integer overflows in allocation logic and updates *Cap on success         |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Ptr is the pointer to the pointer of the memory to allocate.                                              |
//| * Cap is the pointer to the integer to store the amount of allocated memory. This parameter can be NULL     |
//|   if information about the amount of allocated memory is not needed.                                        |
//| * Offset is the size of the type of the objects in *Ptr.                                                    |
//| * NewCap is the number of objects that *Ptr should be able to contain on success.                           |
//| * Flag                                                                                                      |
//|   BIFROST_MEM_ERASE                                                                                         |
//|   Memset the newly allocated memory range to 0.                                                             |
//+=============================================================================================================+
//| PRECONDITIONS                                                                                               |
//+=============================================================================================================+
//| * Ptr must be a non-NULL pointer. Additionally *Ptr must be a NULL pointer.                                 |
//| * NewCap, Offset must be > 0.                                                                               |
//| * Per the requirements of malloc(3), NewCap, (NewCap * Offset) must be < than PTRDIFF_MAX.                  |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and if an error is detected, this function will return a negative   |
//| number that corresponds to the detected error.                                                              |
//+=============================================================================================================+
int BifrostMalloc(void **Ptr, size_t *Cap, size_t Offset, size_t NewCap, int Flag) {
	if (NewCap >= PTRDIFF_MAX) {
		return -EINVAL;
	}

	if (NewCap >= (SIZE_MAX / Offset) || NewCap >= (PTRDIFF_MAX / Offset)) {
		return -ERANGE;
	}

	if ((*Ptr = malloc(NewCap * Offset)) == NULL) {
		return -errno;
	}

	if (Cap != NULL) {
		*Cap = NewCap;
	}

	if ((Flag & BIFROST_MEM_ERASE) == BIFROST_MEM_ERASE) {
		(void)BifrostMemSet((char *)*Ptr, 0, NewCap * Offset);
	}

	return 0;
}

//+=============================================================================================================+
//| Securely fills the memory referred to by Ptr with Byte.                                                     |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Ptr is the pointer to the memory to fill.                                                                 |
//| * Byte is the value to fill Ptr with.                                                                       |
//| * Len is the range / amount of memory to fill with Byte.                                                    |
//+=============================================================================================================+
//| PRECONDITIONS                                                                                               |
//+=============================================================================================================+
//| * Ptr must be a non-NULL pointer.                                                                           |
//| * Len must be a size within the memory range referred to by Ptr.                                            |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function returns Ptr.                                                                                  |
//+=============================================================================================================+
void *BifrostMemSet(void *Ptr, unsigned char Byte, size_t Len) {
	volatile unsigned char *Ptr__ = (volatile unsigned char *)Ptr;

	while (Len > 0) {
		Ptr__[Len -= 1] = Byte;
	}

	return Ptr;
}

//+=============================================================================================================+
//| (Re)allocates memory to *Ptr, handles integer overflows in allocation logic and updates *Cap on success     |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Ptr is the pointer to the pointer of the memory to (re)allocate.                                          |
//| * Cap is the pointer to the integer containing the amount of memory currently allocated to *Ptr.            |
//| * Offset is the size of the type of the objects in *Ptr.                                                    |
//| * NewCap is the number of objects that *Ptr should be able to contain on success.                           |
//| * Flag                                                                                                      |
//|   BIFROST_MEM_ERASE                                                                                         |
//|   Memset the newly allocated memory range to 0.                                                             |
//+=============================================================================================================+
//| PRECONDITIONS                                                                                               |
//+=============================================================================================================+
//| * Ptr, Cap must be non-NULL pointers.                                                                       |
//| * NewCap, Offset must be > 0.                                                                               |
//| * Per the requirements of realloc(3), NewCap, (NewCap * Offset) must be < than PTRDIFF_MAX.                 |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and if an error is detected, this function will return a negative   |
//| number that corresponds to the detected error.                                                              |
//+=============================================================================================================+
int BifrostRealloc(void **Ptr, size_t *Cap, size_t Offset, size_t NewCap, int Flag) {
	if (NewCap >= PTRDIFF_MAX || *Cap >= NewCap) {
		return -EINVAL;
	}

	if (NewCap >= (SIZE_MAX / Offset) || NewCap >= (PTRDIFF_MAX / Offset)) {
		return -ERANGE;
	}

	void *NewPtr = realloc(*Ptr, NewCap * Offset);

	if (NewPtr == NULL) {
		return -errno;
	}

	if ((Flag & BIFROST_MEM_ERASE) == BIFROST_MEM_ERASE) {
		(void)BifrostMemSet((char *)NewPtr + (*Cap * Offset), 0, (NewCap * Offset) - (*Cap * Offset));
	}

	*Ptr = NewPtr;
	*Cap = NewCap;

	return 0;
}

//+=============================================================================================================+
//| Swaps the content of *A with *B.                                                                            |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * A, B are the pointers to the variables to swap the contents of.                                           |
//| * Offset is the size of the type of the object referred to by *A / *B.                                      |
//+=============================================================================================================+
//| PRECONDITIONS                                                                                               |
//+=============================================================================================================+
//| * A, B must be non-NULL pointers that refer to variables of the same type.                                  |
//| * Offset must be > 0.                                                                                       |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function has no return value.                                                                          |
//+=============================================================================================================+
void BifrostSwap(void *A, void *B, size_t Offset) {
	unsigned char *A__ = (unsigned char *)A;
	unsigned char *B__ = (unsigned char *)B;

	while (Offset > 0) {
		unsigned char C__ = A__[Offset -= 1];
		A__[Offset] = B__[Offset];
		B__[Offset] = C__;
	}
}
