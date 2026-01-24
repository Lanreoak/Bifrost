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
//| Frees / deallocates the memory referred to by Buffer.                                                       |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Buffer is the pointer to the pointer of the buffer to deallocate.                                         |
//| * BufCap is the amount of memory allocated to Buffer.                                                       |
//| * Flag                                                                                                      |
//|   BIFROST_MEM_ZERO_RANGE                                                                                    |
//|   Memset the memory range referred to by Buffer to 0 before deallocating it.                                |
//|                                                                                                             |
//|   BIFROST_MEM_NULL_AFTER                                                                                    |
//|   Set the pointer to NULL after deallocating the memory it refers to.                                       |
//+=============================================================================================================+
//| PRECONDITIONS                                                                                               |
//+=============================================================================================================+
//| * Buffer must be a non-NULL pointer to a valid pointer.                                                     |
//| * BufCap must be the total amount of memory allocated for Buffer.                                           |
//| * Both BufCap and (BufCap * Offset) must be < than PTRDIFF_MAX.                                             |
//| * Per the requirements of free(), Buffer must have been allocated by a previous call to malloc().           |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function has no return value.                                                                          |
//+=============================================================================================================+
void BifrostFree(void **Buffer, size_t BufCap, size_t Offset, int Flag) {
	if (*Buffer == NULL) {
		return;
	}

	if ((Flag & BIFROST_MEM_ZERO_RANGE) == BIFROST_MEM_ZERO_RANGE) {
		(void)BifrostMemSet(*Buffer, 0, BufCap * Offset);
	}

	free(*Buffer);

	if ((Flag & BIFROST_MEM_NULL_AFTER) == BIFROST_MEM_NULL_AFTER) {
		*Buffer = NULL;
	}
}

//+=============================================================================================================+
//| Allocates memory for the provided buffer, handling integer overflows and updating the capacity on           |
//| successful allocations.                                                                                     |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Buffer is the pointer to the pointer of the buffer to allocate.                                           |
//| * BufCap is the pointer to the integer to store the amount of allocated memory.                             |
//| * Offset is the size of the type of the element(s) in Buffer.                                               |
//| * NewCap is the number of items / elements the buffer should be able to contain after allocation.           |
//| * Flag                                                                                                      |
//|   BIFROST_MEM_ZERO_RANGE                                                                                    |
//|   Memset the newly allocated memory range to 0.                                                             |
//+=============================================================================================================+
//| PRECONDITIONS                                                                                               |
//+=============================================================================================================+
//| * Buffer must be a non-NULL pointer to a NULL pointer.                                                      |
//| * BufCap must be a non-NULL pointer. Additionally, NewCap and Offset must be > 0.                           |
//| * Per the requirements of malloc(), both NewCap and (NewCap * Offset) must be < than PTRDIFF_MAX.           |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and if an error is detected, this function will return a negative   |
//| number that corresponds to the detected error.                                                              |
//+=============================================================================================================+
int BifrostMalloc(void **Buffer, size_t *BufCap, size_t Offset, size_t NewCap, int Flag) {
	if (NewCap >= PTRDIFF_MAX) {
		return -EINVAL;
	}

	if (NewCap >= (SIZE_MAX / Offset) || NewCap >= (PTRDIFF_MAX / Offset)) {
		return -ERANGE;
	}

	size_t NewSize = NewCap * Offset;
	errno = 0;

	if ((*Buffer = malloc(NewSize)) == NULL) {
		return (errno == 0) ? -ENOMEM : -errno;
	}

	*BufCap = NewCap;

	if ((Flag & BIFROST_MEM_ZERO_RANGE) == BIFROST_MEM_ZERO_RANGE) {
		(void)BifrostMemSet((char *)(*Buffer), 0, NewSize);
	}

	return 0;
}

//+=============================================================================================================+
//| Securely fills the memory referred to by Buffer with the specified Constant byte.                           |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Buffer is the pointer to the memory to fill.                                                              |
//| * Constant is the value to fill into Buffer.                                                                |
//| * Length is the range / amount of memory to fill with Constant.                                             |
//+=============================================================================================================+
//| PRECONDITIONS                                                                                               |
//+=============================================================================================================+
//| * Buffer must be a non-NULL pointer.                                                                        |
//| * Length must refer to a size within the range of memory allocated to Buffer.                               |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function returns a pointer to Buffer.                                                                  |
//+=============================================================================================================+
void *BifrostMemSet(void *Buffer, unsigned char Constant, size_t Length) {
	volatile unsigned char *TmpPtr = (volatile unsigned char *)Buffer;

	for (size_t Index = 0; Index < Length; Index += 1) {
		TmpPtr[Index] = Constant;
	}

	return Buffer;
}

//+=============================================================================================================+
//| (Re)allocates memory for the provided buffer, handling integer overflows and updating the capacity on       |
//| successful (re)allocations.                                                                                 |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Buffer is the pointer to the pointer of the buffer to (re)allocate.                                       |
//| * BufCap is the pointer to the integer containing the amount of memory currently allocated to Buffer.       |
//| * Offset is the size of the type of the element(s) in Buffer.                                               |
//| * NewCap is the number of items / elements the buffer should be able to contain after (re)allocation.       |
//| * Flag                                                                                                      |
//|   BIFROST_MEM_ZERO_RANGE                                                                                    |
//|   Memset the newly allocated memory range to 0.                                                             |
//+=============================================================================================================+
//| PRECONDITIONS                                                                                               |
//+=============================================================================================================+
//| * Buffer and BufCap must be non-NULL pointers. Additionally, NewCap must be > BufCap and Offset must be     |
//|   > 0.                                                                                                      |
//| * Per the requirements of realloc(), both NewCap and (NewCap * Offset) must be < than PTRDIFF_MAX.          |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and if an error is detected, this function will return a negative   |
//| number that corresponds to the detected error.                                                              |
//+=============================================================================================================+
int BifrostRealloc(void **Buffer, size_t *BufCap, size_t Offset, size_t NewCap, int Flag) {
	if (NewCap >= PTRDIFF_MAX || *BufCap >= NewCap) {
		return -EINVAL;
	}

	if (NewCap >= (SIZE_MAX / Offset) || NewCap >= (PTRDIFF_MAX / Offset)) {
		return -ERANGE;
	}

	size_t NewSize = NewCap * Offset;
	errno = 0;

	void *NewBuf = realloc(*Buffer, NewSize);
	{
		if (NewBuf == NULL) {
			return (errno == 0) ? -ENOMEM : -errno;
		}
	};

	if ((Flag & BIFROST_MEM_ZERO_RANGE) == BIFROST_MEM_ZERO_RANGE) {
		(void)BifrostMemSet((char *)NewBuf + (*BufCap * Offset), 0, NewSize - (*BufCap * Offset));
	}

	*Buffer = NewBuf;
	*BufCap = NewCap;

	return 0;
}
