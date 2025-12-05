//+-------------------------------------------------------------------------------------------------------------+
//| Copyright (C) 2025 Kolade Ayomide                                                                           |
//+-------------------------------------------------------------------------------------------------------------+
//| This file is part of libbifrost: <https://codeberg.org/lanre/bifrost/>.                                     |
//+-------------------------------------------------------------------------------------------------------------+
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
//+-------------------------------------------------------------------------------------------------------------+

#include <bifrost.h>
#include <errno.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>

//+-------------------------------------------------------------------------------------------------------------+
//| (Re)allocates more memory for the specified buffer, handling integer overflows and updating the buffer      |
//| capacity on successful (re)allocations.                                                                     |
//+-------------------------------------------------------------------------------------------------------------+
//| PARAMETERS                                                                                                  |
//+-------------------------------------------------------------------------------------------------------------+
//| * Buffer is a borrowed pointer (pointer to a pointer) to the buffer to (re)allocate.                        |
//| * BufCap is a pointer to an integer containing the current number of items / elements the buffer can        |
//|   contain before needing to reallocate.                                                                     |
//| * BufElemSize is the size of the type of the elements stored in the buffer. i.e., sizeof(Buffer[0][0]).     |
//| * NewCap is the number of items / elements the buffer will be able to contain after (re)allocation.         |
//| * Flag                                                                                                      |
//|   BIFROST_ALLOC_ZERO_RANGE                                                                                  |
//|   Set the memory that was just (re)allocated to 0. i.e., memset(Buffer + BufCap, 0, NewCap - BufCap).       |
//+-------------------------------------------------------------------------------------------------------------+
//| PRECONDITIONS                                                                                               |
//+-------------------------------------------------------------------------------------------------------------+
//| * Buffer and BufCap must be non-NULL pointer. Additionally, NewCap must be > BufCap.                        |
//| * BufElemSize must be > 0.                                                                                  |
//| * Per the requirements of realloc(), both NewCap and (NewCap * BufElemSize) must be < than PTRDIFF_MAX.     |
//+-------------------------------------------------------------------------------------------------------------+
//| RETURN VALUE                                                                                                |
//+-------------------------------------------------------------------------------------------------------------+
//| This function will return 0 on success, and if an error is detected, errno is set accordingly and -1 is     |
//| returned instead.                                                                                           |
//+-------------------------------------------------------------------------------------------------------------+
int BifrostRealloc(void **Buffer, size_t *BufCap, size_t BufElemSize, size_t NewCap, int Flag) {
	if (NewCap >= PTRDIFF_MAX || *BufCap >= NewCap) {
		errno = EINVAL;
		return -1;
	}

	size_t NewSize = NewCap * BufElemSize;

	if (NewSize >= PTRDIFF_MAX || (NewCap >= NewSize && BufElemSize != 1) || NewCap > NewSize) {
		errno = ERANGE;
		return -1;
	}

	errno = 0;
	void *NewBuf = realloc(*Buffer, NewSize);

	if (NewBuf == NULL) {
		errno = (errno == 0) ? ENOMEM : errno;
		return -1;
	}

	if ((Flag & BIFROST_ALLOC_ZERO_RANGE) == BIFROST_ALLOC_ZERO_RANGE) {
		(void)memset((char *)NewBuf + (*BufCap * BufElemSize), 0, NewSize - (*BufCap * BufElemSize));
	}

	*Buffer = NewBuf;
	*BufCap = NewCap;

	return 0;
}
