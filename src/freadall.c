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

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>

#include "bifrost.h"

//+-------------------------------------------------------------------------------------------------------------+
//| Get the approximate size of the FILE pointed to by fileptr.                                                 |
//+-------------------------------------------------------------------------------------------------------------+
//| PARAMETERS:                                                                                                 |
//| * fileptr is a FILE pointer to an open file / stream.                                                       |
//+-------------------------------------------------------------------------------------------------------------+
//| INVARIANTS:                                                                                                 |
//| * fileptr must be a valid FILE descriptor.                                                                  |
//+-------------------------------------------------------------------------------------------------------------+
//| RETURN VALUE:                                                                                               |
//| This function will return a size_t containing the approximate size of the specified file. If the file       |
//| size cannot be estimated, BIFROST_IO_DEFAULT_SIZE is returned instead.                                      |
//+-------------------------------------------------------------------------------------------------------------+
static size_t bifrost_sizehint_(FILE *fileptr) {
	long position = ftell(fileptr);
	long sizehint = (fseek(fileptr, 0, SEEK_END) == 0) ? ftell(fileptr) : -1;

	if (sizehint != -1 && position != -1) {
		(void)fseek(fileptr, position, SEEK_SET);
	}

	return (sizehint == -1) ? BIFROST_IO_DEFAULT_SIZE : ((size_t)sizehint + 32);
}

//+-------------------------------------------------------------------------------------------------------------+
//| Reads the contents of an open file / stream into the provided buffer until an EOF is detected or until      |
//| an error that is not EINTR is detected, updating the number of bytes read, and allocating more memory       |
//| for the buffer as needed.                                                                                   |
//|                                                                                                             |
//| Note that the provided buffer is not null terminated after reading into it, and that the number of bytes    |
//| read, buflen, is not set to 0 before reading, allowing the caller to specify if the provided buffer is      |
//| overwritten or appended to.                                                                                 |
//+-------------------------------------------------------------------------------------------------------------+
//| PARAMETERS:                                                                                                 |
//| * buffer is the user provided buffer to read into.                                                          |
//| * buflen is the total number of bytes read into buffer.                                                     |
//| * bufcap is the total amount of memory in bytes allocated to buffer.                                        |
//| * fileptr is the FILE pointer of a file / stream opened for reading.                                        |
//| * flag is the specifier for enabling extra features:                                                        |
//|   BIFROST_IO_SIZEHINT:                                                                                      |
//|   Estimate the size of the provided file / stream before performing the initial memory (re)allocation.      |
//|                                                                                                             |
//|   BIFROST_IO_NOBUFFER:                                                                                      |
//|   Disable stream buffering for fileptr. Note that per the requirements of setvbuf(), this flag must be      |
//|   set before any IO occurs on the provided stream / file.                                                   |
//+-------------------------------------------------------------------------------------------------------------+
//| INVARIANTS:                                                                                                 |
//| * buffer must be a pointer to a valid string pointer.                                                       |
//| * fileptr must be a valid FILE pointer of a file / stream opened for reading.                               |
//| * buflen, bufcap must be non-NULL pointers. Additionally bufcap must be >= 0 >= buflen.                     |
//+-------------------------------------------------------------------------------------------------------------+
//| RETURN VALUE:                                                                                               |
//| This function will return 0 on success. On detected errors, errno is set accordingly and -1 is returned.    |
//+-------------------------------------------------------------------------------------------------------------+
int bifrost_freadall(char **buffer, size_t *buflen, size_t *bufcap, FILE *fileptr, int flag) {
	if ((flag & BIFROST_IO_NOBUFFER) == BIFROST_IO_NOBUFFER) {
		(void)setvbuf(fileptr, NULL, _IONBF, 0);
	}

	if ((flag & BIFROST_IO_SIZEHINT) == BIFROST_IO_SIZEHINT) {
		size_t newcap = bifrost_sizehint_(fileptr);

		if (newcap > *bufcap) {
			errno = 0;
			BIFROST_EXPAND_BUFFER(*buffer, *bufcap, newcap);

			if (errno != 0) {
				return -1;
			}
		}
	}

	while (1) {
		if (*buflen == *bufcap) {
			size_t newcap = (*bufcap == 0) ? BIFROST_IO_DEFAULT_SIZE : *bufcap + (*bufcap / 2);

			errno = 0;
			BIFROST_EXPAND_BUFFER(*buffer, *bufcap, newcap);

			if (errno != 0) {
				return -1;
			}
		}

		size_t readlen = fread(*buffer + *buflen, sizeof(char), *bufcap - *buflen, fileptr);

		if (readlen > 0) {
			*buflen += readlen;
			continue;
		}

		if (errno == EINTR) {
			errno = 0;
			continue;
		}

		return (ferror(fileptr) == 0) ? 0 : -1;
	}
}
