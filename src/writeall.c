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
#include <unistd.h>

#include "bifrost.h"

#ifdef _WIN32
	#define BIFROST_CAST_TYPE unsigned int
#else
	#define BIFROST_CAST_TYPE size_t
#endif

//+-------------------------------------------------------------------------------------------------------------+
//| Writes the contents of the provided buffer into the open file / stream until completion or until an error   |
//| that is not EINTR is detected.                                                                              |
//|                                                                                                             |
//| Note that the cursor is not positioned at the start of the stream before writing, allowing the caller to    |
//| specify if the file is overwritten or appended to.                                                          |
//+-------------------------------------------------------------------------------------------------------------+
//| PARAMETERS:                                                                                                 |
//| * buffer is the user provided buffer to read from.                                                          |
//| * buflen is the total number of bytes to write into the file / stream.                                      |
//| * fileptr is the FILE pointer of a file / stream opened for writing.                                        |
//| * flag is the specifier for enabling extra features:                                                        |
//|   BIFROST_IO_NOBUFFER:                                                                                      |
//|   Disable stream buffering for fileptr. Note that per the requirements of setvbuf(), this flag must be      |
//|   set before any IO occurs on the provided stream / file.                                                   |
//+-------------------------------------------------------------------------------------------------------------+
//| INVARIANTS:                                                                                                 |
//| * buffer must be a non-NULL string pointer.                                                                 |
//| * fileptr must be a valid FILE pointer of a file / stream opened for writing.                               |
//| * buflen must be >= 0.                                                                                      |
//+-------------------------------------------------------------------------------------------------------------+
//| RETURN VALUE:                                                                                               |
//| This function will return 0 on success. On detected errors, errno is set accordingly and -1 is returned.    |
//+-------------------------------------------------------------------------------------------------------------+
int bifrost_fwriteall(const char *buffer, size_t buflen, FILE *fileptr, int flag) {
	if (buflen == 0) {
		return 0;
	}

	if ((flag & BIFROST_IO_NOBUFFER) == BIFROST_IO_NOBUFFER) {
		(void)setvbuf(fileptr, NULL, _IONBF, 0);
	}

	while (1) {
		size_t writelen = fwrite(buffer, sizeof(char), buflen, fileptr);

		if (writelen > 0) {
			buffer += writelen;
			buflen -= writelen;
			continue;
		}

		if (errno == EINTR) {
			errno = 0;
			continue;
		}

		return (ferror(fileptr) == 0) ? 0 : -1;
	}
}

//+-------------------------------------------------------------------------------------------------------------+
//| Writes the contents of the provided buffer into the open file / stream until completion or until an error   |
//| that is not EINTR is detected.                                                                              |
//|                                                                                                             |
//| Note that the cursor is not positioned at the start of the stream before writing, allowing the caller to    |
//| specify if the file is overwritten or appended to.                                                          |
//+-------------------------------------------------------------------------------------------------------------+
//| PARAMETERS:                                                                                                 |
//| * buffer is the user provided buffer to read from.                                                          |
//| * buflen is the total number of bytes to write into the file / stream.                                      |
//| * fileno is the file number of a file / stream opened for writing.                                          |
//+-------------------------------------------------------------------------------------------------------------+
//| INVARIANTS:                                                                                                 |
//| * buffer must be a non-NULL string pointer.                                                                 |
//| * fileno must be the number of a valid file descriptor opened for writing.                                  |
//| * buflen must be >= 0.                                                                                      |
//+-------------------------------------------------------------------------------------------------------------+
//| RETURN VALUE:                                                                                               |
//| This function will return 0 on success. On detected errors, errno is set accordingly and -1 is returned.    |
//+-------------------------------------------------------------------------------------------------------------+
int bifrost_writeall(const char *buffer, size_t buflen, int fileno) {
	if (buflen == 0) {
		return 0;
	}

	while (1) {
		ssize_t writelen = write(fileno, buffer, (BIFROST_CAST_TYPE)buflen);

		if (writelen > 0 && (size_t)writelen != buflen) {
			buffer += (size_t)writelen;
			buflen -= (size_t)writelen;
			continue;
		}

		if (writelen == -1 && errno == EINTR) {
			errno = 0;
			continue;
		}

		return (writelen == -1) ? -1 : 0;
	}
}
