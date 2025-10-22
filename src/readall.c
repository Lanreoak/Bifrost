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
#include <sys/stat.h>
#include <unistd.h>

#include "bifrost.h"

#ifdef _WIN32
	#define BIFROST_CAST_TYPE unsigned int
#else
	#define BIFROST_CAST_TYPE size_t
#endif

//+-------------------------------------------------------------------------------------------------------------+
//| Get the approximate size of an open file descriptor using the file number.                                  |
//+-------------------------------------------------------------------------------------------------------------+
//| PARAMETERS:                                                                                                 |
//| * fileno is the file number of an open file / stream.                                                       |
//+-------------------------------------------------------------------------------------------------------------+
//| INVARIANTS:                                                                                                 |
//| * fileno must be the number of a valid file descriptor.                                                     |
//+-------------------------------------------------------------------------------------------------------------+
//| RETURN VALUE:                                                                                               |
//| This function will return a size_t containing the approximate size of the specified file. If the file       |
//| size cannot be estimated, BIFROST_IO_DEFAULT_SIZE is returned instead.                                      |
//+-------------------------------------------------------------------------------------------------------------+
static size_t bifrost_sizehint_(int fileno) {
	struct stat statbuf = { 0 };
	return (fstat(fileno, &statbuf) == -1) ? BIFROST_IO_DEFAULT_SIZE : ((size_t)statbuf.st_size + 32);
}

//+-------------------------------------------------------------------------------------------------------------+
//| Reads the contents of an open file descriptor into the provided buffer until an EOF is detected or until    |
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
//| * fileno is the file number of a file / stream opened for reading.                                          |
//| * flag is the specifier for enabling extra features:                                                        |
//|   BIFROST_IO_SIZEHINT:                                                                                      |
//|   Estimate the size of the provided file / stream before performing the initial memory (re)allocation.      |
//+-------------------------------------------------------------------------------------------------------------+
//| INVARIANTS:                                                                                                 |
//| * buffer must be a pointer to a valid string pointer.                                                       |
//| * fileno must be the number of a valid file descriptor opened for reading.                                  |
//| * buflen, bufcap must be non-NULL pointers. Additionally bufcap must be >= 0 >= buflen.                     |
//+-------------------------------------------------------------------------------------------------------------+
//| RETURN VALUE:                                                                                               |
//| This function will return 0 on success. On detected errors, errno is set accordingly and -1 is returned.    |
//+-------------------------------------------------------------------------------------------------------------+
int bifrost_readall(char **buffer, size_t *buflen, size_t *bufcap, int fileno, int flag) {
	if ((flag & BIFROST_IO_SIZEHINT) == BIFROST_IO_SIZEHINT) {
		size_t newcap = bifrost_sizehint_(fileno);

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

		ssize_t readlen = read(fileno, *buffer + *buflen, (BIFROST_CAST_TYPE)(*bufcap - *buflen));

		if (readlen > 0) {
			*buflen += (size_t)readlen;
			continue;
		}

		if (readlen == -1 && errno == EINTR) {
			errno = 0;
			continue;
		}

		return (readlen == -1) ? -1 : 0;
	}
}
