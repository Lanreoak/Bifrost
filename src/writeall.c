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
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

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
//| PARAMETERS                                                                                                  |
//+-------------------------------------------------------------------------------------------------------------+
//| * Buffer is the string containing the contents to write into the file / stream.                             |
//| * BufLen is the total number of bytes / characters stored in Buffer.                                        |
//| * FilePtr is the pointer to the opened FILE.                                                                |
//| * Flag                                                                                                      |
//|   BIFROST_IO_NOBUFFER                                                                                       |
//|   Disable stream buffering for FilePtr.                                                                     |
//+-------------------------------------------------------------------------------------------------------------+
//| PRECONDITIONS                                                                                               |
//+-------------------------------------------------------------------------------------------------------------+
//| * Buffer must be a non-NULL, non-empty, NUL terminated string, and BufLen must be the exact length of       |
//|   that string excluding the NUL terminator.                                                                 |
//| * FilePtr must refer to a file / stream already opened for writing.                                         |
//| * Per the requirements of setvbuf(), if the value of Flag is BIFROST_IO_NOBUFFER, no IO operation should    |
//|   have occured on the provided stream / file.                                                               |
//+-------------------------------------------------------------------------------------------------------------+
//| RETURN VALUE                                                                                                |
//+-------------------------------------------------------------------------------------------------------------+
//| This function will return 0 on success, and if an error is detected, errno is set accordingly and -1 is     |
//| returned instead.                                                                                           |
//+-------------------------------------------------------------------------------------------------------------+
int BifrostFwriteAll(const char *Buffer, size_t BufLen, FILE *FilePtr, int Flag) {
	if ((Flag & BIFROST_IO_NOBUFFER) == BIFROST_IO_NOBUFFER) {
		(void)setvbuf(FilePtr, NULL, _IONBF, 0);
	}

	while (1) {
		size_t WriteLen = fwrite(Buffer, sizeof(char), BufLen, FilePtr);

		if (WriteLen > 0 && WriteLen != BufLen) {
			Buffer += WriteLen;
			BufLen -= WriteLen;
			continue;
		}

		if (errno == EINTR) {
			errno = 0;
			continue;
		}

		return (ferror(FilePtr) == 0) ? 0 : -1;
	}
}

//+-------------------------------------------------------------------------------------------------------------+
//| Writes the contents of the provided buffer into the open file / stream until completion or until an error   |
//| that is not EINTR is detected, escaping every control character encountered.                                |
//|                                                                                                             |
//| Note that the cursor is not positioned at the start of the stream before writing, allowing the caller to    |
//| specify if the file is overwritten or appended to.                                                          |
//+-------------------------------------------------------------------------------------------------------------+
//| PARAMETERS                                                                                                  |
//+-------------------------------------------------------------------------------------------------------------+
//| * Buffer is the string containing the contents to write into the file / stream.                             |
//| * BufLen is the total number of bytes / characters stored in Buffer.                                        |
//| * FilePtr is the pointer to the opened FILE.                                                                |
//| * Flag                                                                                                      |
//|   BIFROST_IO_NOBUFFER                                                                                       |
//|   Disable stream buffering for FilePtr.                                                                     |
//+-------------------------------------------------------------------------------------------------------------+
//| PRECONDITIONS                                                                                               |
//+-------------------------------------------------------------------------------------------------------------+
//| * Buffer must be a non-NULL, non-empty, NUL terminated string, and BufLen must be the exact length of       |
//|   that string excluding the NUL terminator.                                                                 |
//| * FilePtr must refer to a file / stream already opened for writing.                                         |
//| * Per the requirements of setvbuf(), if the value of Flag is BIFROST_IO_NOBUFFER, no IO operation should    |
//|   have occured on the provided stream / file.                                                               |
//+-------------------------------------------------------------------------------------------------------------+
//| RETURN VALUE                                                                                                |
//+-------------------------------------------------------------------------------------------------------------+
//| This function will return 0 on success, and if an error is detected, errno is set accordingly and -1 is     |
//| returned instead.                                                                                           |
//+-------------------------------------------------------------------------------------------------------------+
int BifrostFwriteAllEscaped(const char *Buffer, size_t BufLen, FILE *FilePtr, int Flag) {
	if ((Flag & BIFROST_IO_NOBUFFER) == BIFROST_IO_NOBUFFER) {
		(void)setvbuf(FilePtr, NULL, _IONBF, 0);
	}

	char EscBuf[5] = { '\\', '\0', '\0', '\0', '\0' };

	const char *HexDigits = "0123456789ABCDEF";
	size_t TmpLen = 0;

	for (size_t Cursor = 0; Cursor != BufLen; Cursor += 1) {
		if (Buffer[Cursor] >= 32 && Buffer[Cursor] <= 126) {
			TmpLen += 1;
			continue;
		}

		if (BifrostFwriteAll(Buffer + (Cursor - TmpLen), TmpLen, FilePtr, 0) == -1) {
			return -1;
		}

		switch (Buffer[Cursor]) {
			case '\0': {
				EscBuf[1] = '0';
				EscBuf[2] = '\0';
				break;
			};
			case '\a': {
				EscBuf[1] = 'a';
				EscBuf[2] = '\0';
				break;
			};
			case '\b': {
				EscBuf[1] = 'b';
				EscBuf[2] = '\0';
				break;
			};
			case '\f': {
				EscBuf[1] = 'f';
				EscBuf[2] = '\0';
				break;
			};
			case '\n': {
				EscBuf[1] = 'n';
				EscBuf[2] = '\n';
				EscBuf[3] = '\0';
				break;
			};
			case '\r': {
				EscBuf[1] = 'r';
				EscBuf[2] = '\0';
				break;
			};
			case '\t': {
				EscBuf[1] = 't';
				EscBuf[2] = '\0';
				break;
			};
			case '\v': {
				EscBuf[1] = 'v';
				EscBuf[2] = '\0';
				break;
			};
			default: {
				unsigned char Char = (unsigned char)Buffer[Cursor];
				EscBuf[1] = 'x';
				EscBuf[2] = HexDigits[(Char >> 4) & 15];
				EscBuf[3] = HexDigits[Char & 15];
				break;
			};
		}

		if (BifrostFwriteAll(EscBuf, strlen(EscBuf), FilePtr, 0) == -1) {
			return -1;
		}

		TmpLen = 0;
	}

	return (TmpLen == BufLen) ? BifrostFwriteAll(Buffer, BufLen, FilePtr, 0) : 0;
}

//+-------------------------------------------------------------------------------------------------------------+
//| Writes the contents of the provided buffer into the open file / stream until completion or until an error   |
//| that is not EINTR is detected.                                                                              |
//|                                                                                                             |
//| Note that the cursor is not positioned at the start of the stream before writing, allowing the caller to    |
//| specify if the file is overwritten or appended to.                                                          |
//+-------------------------------------------------------------------------------------------------------------+
//| PARAMETERS                                                                                                  |
//+-------------------------------------------------------------------------------------------------------------+
//| * Buffer is the string containing the contents to write into the file / stream.                             |
//| * BufLen is the total number of bytes / characters stored in Buffer.                                        |
//| * FileNo is the file descriptor of the opened FILE.                                                         |
//| * Flag                                                                                                      |
//|   RESERVED FOR FUTURE USE.                                                                                  |
//+-------------------------------------------------------------------------------------------------------------+
//| PRECONDITIONS                                                                                               |
//+-------------------------------------------------------------------------------------------------------------+
//| * Buffer must be a non-NULL, non-empty, NUL terminated string, and BufLen must be the exact length of       |
//|   that string excluding the NUL terminator.                                                                 |
//| * FileNo must refer to a file / stream already opened for writing.                                          |
//+-------------------------------------------------------------------------------------------------------------+
//| RETURN VALUE                                                                                                |
//+-------------------------------------------------------------------------------------------------------------+
//| This function will return 0 on success, and if an error is detected, errno is set accordingly and -1 is     |
//| returned instead.                                                                                           |
//+-------------------------------------------------------------------------------------------------------------+
int BifrostWriteAll(const char *Buffer, size_t BufLen, int FileNo, int Flag) {
	if (BufLen == 0) {
		return 0;
	}

	// Reserved for future use.
	(void)Flag;

	while (1) {
		ssize_t WriteLen = write(FileNo, Buffer, (BIFROST_CAST_TYPE)BufLen);

		if (WriteLen > 0 && (size_t)WriteLen != BufLen) {
			Buffer += (size_t)WriteLen;
			BufLen -= (size_t)WriteLen;
			continue;
		}

		if (WriteLen == -1 && errno == EINTR) {
			errno = 0;
			continue;
		}

		return (WriteLen == -1) ? -1 : 0;
	}
}
