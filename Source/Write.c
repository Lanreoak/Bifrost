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
#include <string.h>
#include <unistd.h>

#if defined(_WIN32)
	#define BIFROST_CAST(Var__) ((unsigned int)(Var__))
#else
	#define BIFROST_CAST(Var__) (Var__)
#endif

//+=============================================================================================================+
//| Sync / commit the changes of the specified file descriptor to the underlying storage device.                |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * File is the integer containing the file descriptor to the opened file.                                    |
//+=============================================================================================================+
//| PRECONDITIONS                                                                                               |
//+=============================================================================================================+
//| * File must refer to a file / stream that has already been opened.                                          |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and if an error is detected, this function will return a negative   |
//| number that corresponds to the detected error.                                                              |
//+=============================================================================================================+
static int BifrostFsync__(int File) {
	#if defined(_WIN32)
		return (_commit(File) == -1) ? -errno : 0;
	#else
		return (fsync(File) == -1) ? -errno : 0;
	#endif
}

//+=============================================================================================================+
//| Writes the contents of the provided buffer into the open FILE until Slice.Len bytes have been written or    |
//| until an error that is not EINTR is detected.                                                               |
//| Note that the file cursor is not positioned at the start of the file before writing into it.                |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Slice is the BifrostSlice containing the data to write into the file / stream.                            |
//| * File is the pointer to the opened FILE.                                                                   |
//| * Flag                                                                                                      |
//|   BIFROST_IO_NOBUFFER                                                                                       |
//|   Set the _IONBF flag on the provided FILE before writing into it.                                          |
//+=============================================================================================================+
//| PRECONDITIONS                                                                                               |
//+=============================================================================================================+
//| * Slice.Ptr must be an (optionally) non-empty and (optionally) NUL terminated string and Slice.Len must     |
//|   be the exact length of that string, excluding the terminating NUL byte.                                   |
//| * Slice.Len must be < SSIZE_MAX.                                                                            |
//| * Per the requirements of setvbuf(3), if the value of Flag is BIFROST_IO_NOBUFFER, no IO operation should   |
//|   have been performed on the FILE before calling this function.                                             |
//| * File must refer to a FILE already opened for writing.                                                     |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and if an error is detected, this function will return a negative   |
//| number that corresponds to the detected error.                                                              |
//+=============================================================================================================+
int BifrostFwrite(struct BifrostSlice Slice, FILE *File, int Flag) {
	if ((Flag & BIFROST_IO_NOBUFFER) == BIFROST_IO_NOBUFFER) {
		(void)setvbuf(File, NULL, _IONBF, 0);
	}

	while (Slice.Len != 0) {
		errno = 0;
		size_t WriteLen = fwrite(Slice.Ptr, sizeof(*Slice.Ptr), Slice.Len, File);

		if (errno != 0 && errno != EINTR) {
			return -errno;
		}

		if (WriteLen > 0) {
			Slice.Ptr += WriteLen;
			Slice.Len -= WriteLen;
		}
	}

	return 0;
}

//+=============================================================================================================+
//| Writes the contents of the provided buffer into the open file descriptor until Slice.Len bytes have been    |
//| written or until an error that is not EINTR is detected.                                                    |
//| Note that the file cursor is not positioned at the start of the file before writing into it.                |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Slice is the BifrostSlice containing the data to write into the file / stream.                            |
//| * File is the file descriptor of the opened file.                                                           |
//| * Flag                                                                                                      |
//|   BIFROST_IO_SYNCDATA                                                                                       |
//|   Perform an explicit flush to disk after writing to the provided file / stream.                            |
//+=============================================================================================================+
//| PRECONDITIONS                                                                                               |
//+=============================================================================================================+
//| * Slice.Ptr must be an (optionally) non-empty and (optionally) NUL terminated string and Slice.Len must     |
//|   be the exact length of that string, excluding the terminating NUL byte.                                   |
//| * Slice.Len must be < SSIZE_MAX.                                                                            |
//| * File must refer to a file / stream already opened for writing.                                            |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and if an error is detected, this function will return a negative   |
//| number that corresponds to the detected error.                                                              |
//+=============================================================================================================+
int BifrostWrite(struct BifrostSlice Slice, int File, int Flag) {
	while (Slice.Len != 0) {
		errno = 0;
		ssize_t WriteLen = write(File, Slice.Ptr, BIFROST_CAST(Slice.Len));

		if (errno != 0 && errno != EINTR) {
			return -errno;
		}

		if (WriteLen > 0) {
			Slice.Ptr += (size_t)WriteLen;
			Slice.Len -= (size_t)WriteLen;
		}
	}

	return (Slice.Len == 0 && (Flag & BIFROST_IO_SYNCDATA) == BIFROST_IO_SYNCDATA) ? BifrostFsync__(File) : 0;
}

//+=============================================================================================================+
//| Writes the contents of the provided buffer into the open FILE until Slice.Len bytes have been written or    |
//| until an error that is not EINTR is detected, escaping every control character encountered.                 |
//| Note that the file cursor is not positioned at the start of the file before writing into it.                |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Slice is the BifrostSlice containing the data to write into the file / stream.                            |
//| * File is the pointer to the opened FILE.                                                                   |
//| * Flag                                                                                                      |
//|   BIFROST_IO_NOBUFFER                                                                                       |
//|   Set the _IONBF flag on the provided FILE before writing into it.                                          |
//+=============================================================================================================+
//| PRECONDITIONS                                                                                               |
//+=============================================================================================================+
//| * Slice.Ptr must be an (optionally) non-empty and (optionally) NUL terminated string and Slice.Len must     |
//|   be the exact length of that string, excluding the terminating NUL byte.                                   |
//| * Slice.Len must be < SSIZE_MAX.                                                                            |
//| * Per the requirements of setvbuf(3), if the value of Flag is BIFROST_IO_NOBUFFER, no IO operation should   |
//|   have been performed on the FILE before calling this function.                                             |
//| * File must refer to a FILE already opened for writing.                                                     |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and if an error is detected, this function will return a negative   |
//| number that corresponds to the detected error.                                                              |
//+=============================================================================================================+
int BifrostFwriteEscaped(struct BifrostSlice Slice, FILE *File, int Flag) {
	int RetVal = 0;

	if ((Flag & BIFROST_IO_NOBUFFER) == BIFROST_IO_NOBUFFER) {
		(void)setvbuf(File, NULL, _IONBF, 0);
	}

	if (Slice.Len == 0) {
		goto ExitFunction;
	}

	struct BifrostMutSlice Escape = { .Ptr = (char[5]) { '\\', '\0', '\0', '\0', '\0' }, .Len = 0 };
	struct BifrostSlice Printable = { 0 };

	for (size_t Cursor = 0; Cursor < Slice.Len + 1; Cursor += 1) {
		if (Cursor != Slice.Len && Slice.Ptr[Cursor] >= 32 && Slice.Ptr[Cursor] <= 126) {
			Printable.Len += 1;
			continue;
		}

		Printable.Ptr = &Slice.Ptr[Cursor - Printable.Len];

		if (Cursor == Slice.Len) {
			if (Printable.Len == Slice.Len) {
				RetVal = BifrostFwrite(Printable, File, 0);
			}

			goto ExitFunction;
		}

		unsigned char Char = (unsigned char)Slice.Ptr[Cursor];

		switch (Char) {
			case '\0':
				Escape.Ptr[1] = '0';
				Escape.Ptr[2] = '\0';
				Escape.Len = 2;
				break;

			case '\a':
				Escape.Ptr[1] = 'a';
				Escape.Ptr[2] = '\0';
				Escape.Len = 2;
				break;

			case '\b':
				Escape.Ptr[1] = 'b';
				Escape.Ptr[2] = '\0';
				Escape.Len = 2;
				break;

			case '\f':
				Escape.Ptr[1] = 'f';
				Escape.Ptr[2] = '\0';
				Escape.Len = 2;
				break;

			case '\n':
				Escape.Ptr[1] = 'n';
				Escape.Ptr[2] = '\n';
				Escape.Ptr[3] = '\0';
				Escape.Len = 3;
				break;

			case '\r':
				Escape.Ptr[1] = 'r';
				Escape.Ptr[2] = '\0';
				Escape.Len = 2;
				break;

			case '\t':
				Escape.Ptr[1] = 't';
				Escape.Ptr[2] = '\0';
				Escape.Len = 2;
				break;

			case '\v':
				Escape.Ptr[1] = 'v';
				Escape.Ptr[2] = '\0';
				Escape.Len = 2;
				break;

			default:
				Escape.Ptr[1] = 'x';
				Escape.Ptr[2] = BIFROST_HEXDIGITS[(Char >> 4) & 15];
				Escape.Ptr[3] = BIFROST_HEXDIGITS[Char & 15];
				Escape.Ptr[4] = '\0';
				Escape.Len = 4;
				break;
		}

		if ((RetVal = BifrostFwrite(Printable, File, 0)) < 0) {
			return RetVal;
		}

		if ((RetVal = BifrostFwrite((struct BifrostSlice) { Escape.Ptr, Escape.Len }, File, 0)) < 0) {
			return RetVal;
		}

		Printable.Len = 0;
	}

	ExitFunction:
		return RetVal;
}

//+=============================================================================================================+
//| Writes the contents of the provided buffer into the open file descriptor until Slice.Len bytes have been    |
//| written or until an error that is not EINTR is detected, escaping every control character encountered.      |
//| Note that the file cursor is not positioned at the start of the file before writing into it.                |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Slice is the BifrostSlice containing the data to write into the file / stream.                            |
//| * File is the file descriptor of the opened file.                                                           |
//| * Flag                                                                                                      |
//|   BIFROST_IO_SYNCDATA                                                                                       |
//|   Perform an explicit flush to disk after writing to the provided file / stream.                            |
//+=============================================================================================================+
//| PRECONDITIONS                                                                                               |
//+=============================================================================================================+
//| * Slice.Ptr must be an (optionally) non-empty and (optionally) NUL terminated string and Slice.Len must     |
//|   be the exact length of that string, excluding the terminating NUL byte.                                   |
//| * Slice.Len must be < SSIZE_MAX.                                                                            |
//| * File must refer to a file / stream already opened for writing.                                            |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and if an error is detected, this function will return a negative   |
//| number that corresponds to the detected error.                                                              |
//+=============================================================================================================+
int BifrostWriteEscaped(struct BifrostSlice Slice, int File, int Flag) {
	int RetVal = 0;

	if (Slice.Len == 0) {
		goto ExitFunction;
	}

	struct BifrostMutSlice Escape = { .Ptr = (char[5]) { '\\', '\0', '\0', '\0', '\0' }, .Len = 0 };
	struct BifrostSlice Printable = { 0 };

	for (size_t Cursor = 0; Cursor < Slice.Len + 1; Cursor += 1) {
		if (Cursor != Slice.Len && Slice.Ptr[Cursor] >= 32 && Slice.Ptr[Cursor] <= 126) {
			Printable.Len += 1;
			continue;
		}

		Printable.Ptr = &Slice.Ptr[Cursor - Printable.Len];

		if (Cursor == Slice.Len) {
			if (Printable.Len == Slice.Len) {
				RetVal = BifrostWrite(Printable, File, 0);
			}

			goto ExitFunction;
		}

		unsigned char Char = (unsigned char)Slice.Ptr[Cursor];

		switch (Char) {
			case '\0':
				Escape.Ptr[1] = '0';
				Escape.Ptr[2] = '\0';
				Escape.Len = 2;
				break;

			case '\a':
				Escape.Ptr[1] = 'a';
				Escape.Ptr[2] = '\0';
				Escape.Len = 2;
				break;

			case '\b':
				Escape.Ptr[1] = 'b';
				Escape.Ptr[2] = '\0';
				Escape.Len = 2;
				break;

			case '\f':
				Escape.Ptr[1] = 'f';
				Escape.Ptr[2] = '\0';
				Escape.Len = 2;
				break;

			case '\n':
				Escape.Ptr[1] = 'n';
				Escape.Ptr[2] = '\n';
				Escape.Ptr[3] = '\0';
				Escape.Len = 3;
				break;

			case '\r':
				Escape.Ptr[1] = 'r';
				Escape.Ptr[2] = '\0';
				Escape.Len = 2;
				break;

			case '\t':
				Escape.Ptr[1] = 't';
				Escape.Ptr[2] = '\0';
				Escape.Len = 2;
				break;

			case '\v':
				Escape.Ptr[1] = 'v';
				Escape.Ptr[2] = '\0';
				Escape.Len = 2;
				break;

			default:
				Escape.Ptr[1] = 'x';
				Escape.Ptr[2] = BIFROST_HEXDIGITS[(Char >> 4) & 15];
				Escape.Ptr[3] = BIFROST_HEXDIGITS[Char & 15];
				Escape.Ptr[4] = '\0';
				Escape.Len = 4;
				break;
		}

		if ((RetVal = BifrostWrite(Printable, File, 0)) < 0) {
			return RetVal;
		}

		if ((RetVal = BifrostWrite((struct BifrostSlice) { Escape.Ptr, Escape.Len }, File, 0)) < 0) {
			return RetVal;
		}

		Printable.Len = 0;
	}

	ExitFunction:
		return (RetVal == 0 && (Flag & BIFROST_IO_SYNCDATA) == BIFROST_IO_SYNCDATA) ? BifrostFsync__(File) : RetVal;
}
