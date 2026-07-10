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
#include <string.h>

#if defined(_WIN32)
	#define BIFROST_CAST__(Var__) ((unsigned int)(Var__))
#else
	#define BIFROST_CAST__(Var__) (Var__)
#endif

//+=============================================================================================================+
//| Base 16 digits.                                                                                             |
//+=============================================================================================================+
#define BIFROST_HEXDIGITS__ "0123456789ABCDEF"

//+=============================================================================================================+
//| Commit the changes made on the specified file descriptor to the underlying storage device.                  |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * File:                                                                                                     |
//|   The file descriptor of the opened file. File must refer to a file already opened for reading or writing.  |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and on errors, this function will return a negative number that     |
//| corresponds to the detected error, i.e., -errno.                                                            |
//+=============================================================================================================+
static inline int BifrostFsync__(int File) {
#if defined(_WIN32)
	return (_commit(File) < 0) ? -errno : 0;
#else
	return (fsync(File) < 0) ? -errno : 0;
#endif
}

//+=============================================================================================================+
//| Writes the contents of Ptr into the specified File until Len bytes have been written or an error that is    |
//| not EINTR is detected.                                                                                      |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Ptr:                                                                                                      |
//|   The string containing the data to write into the file.                                                    |
//|                                                                                                             |
//| * Len:                                                                                                      |
//|   The amount of data to write from Ptr. Len must be < PTRDIFF_MAX.                                          |
//|                                                                                                             |
//| * File:                                                                                                     |
//|   The FILE stream to write into. File must be passed in as a non-NULL pointer to a FILE stream already      |
//|   opened for writing. The file cursor is not positioned at the start of the FILE before writing.            |
//|                                                                                                             |
//| * Flag:                                                                                                     |
//|   BIFROST_IO_NOBUFFER                                                                                       |
//|   Perform an explicit fflush(3) and setvbuf(3) with _IONBF on the specified FILE before writing into it.    |
//|                                                                                                             |
//|   BIFROST_IO_FLUSHBUF                                                                                       |
//|   Perform an explicit fflush(3) on the specified FILE after writing into it.                                |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and on errors, this function will return a negative number that     |
//| corresponds to the detected error, i.e., -errno.                                                            |
//+=============================================================================================================+
static int BifrostFwrite__(const char *Ptr, size_t Len, FILE *File, int Flag) {
	if ((Flag & BIFROST_IO_NOBUFFER) == BIFROST_IO_NOBUFFER) {
		if (fflush(File) != 0 || setvbuf(File, NULL, _IONBF, 0) != 0) {
			return -errno;
		}
	}

	for (size_t WriteLen = 0; Len != 0; /* ( x _ x) */) {
		errno = 0, WriteLen = fwrite(Ptr, 1, Len, File);

		if (errno != 0 && errno != EINTR) {
			return -errno;
		}

		if (WriteLen > 0) {
			Ptr += WriteLen, Len -= WriteLen;
		}
	}

	return ((Flag & BIFROST_IO_FLUSHBUF) == BIFROST_IO_FLUSHBUF && fflush(File) != 0) ? -errno : 0;
}

//+=============================================================================================================+
//| Writes the contents of Ptr into the specified File until Len bytes have been written or an error that is    |
//| not EINTR is detected, while escaping every control character encountered.                                  |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Ptr:                                                                                                      |
//|   The string containing the data to write into the file.                                                    |
//|                                                                                                             |
//| * Len:                                                                                                      |
//|   The amount of data to write from Ptr. Len must be < PTRDIFF_MAX.                                          |
//|                                                                                                             |
//| * File:                                                                                                     |
//|   The FILE stream to write into. File must be passed in as a non-NULL pointer to a FILE stream already      |
//|   opened for writing. The file cursor is not positioned at the start of the FILE before writing.            |
//|                                                                                                             |
//| * Flag:                                                                                                     |
//|   BIFROST_IO_NOBUFFER                                                                                       |
//|   Perform an explicit fflush(3) and setvbuf(3) with _IONBF on the specified FILE before writing into it.    |
//|                                                                                                             |
//|   BIFROST_IO_FLUSHBUF                                                                                       |
//|   Perform an explicit fflush(3) on the specified FILE after writing into it.                                |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and on errors, this function will return a negative number that     |
//| corresponds to the detected error, i.e., -errno.                                                            |
//+=============================================================================================================+
static int BifrostFwriteEscaped__(const char *Ptr, size_t Len, FILE *File, int Flag) {
	int Error = 0;

	if ((Flag & BIFROST_IO_NOBUFFER) == BIFROST_IO_NOBUFFER) {
		if (fflush(File) != 0 || setvbuf(File, NULL, _IONBF, 0) != 0) {
			return -errno;
		}
	}

	if (Len == 0) {
		goto ExitFunction;
	}

	struct BifrostHeap Buf = { .Ptr = (char[BIFROST_BUFSIZE]) { 0 }, .Len = 0, .Cap = BIFROST_BUFSIZE };
	unsigned char Char = '\0';

	for (size_t Cursor = 0, ToPrint = 0; Cursor < Len + 1; Cursor += 1) {
		if (Cursor != Len && Ptr[Cursor] >= ' ' && Ptr[Cursor] <= '~') {
			ToPrint += 1;
			continue;
		}

		while (ToPrint > Buf.Cap - Buf.Len) {
			(void)memcpy(&Buf.Ptr[Buf.Len], &Ptr[Cursor - ToPrint], Buf.Cap - Buf.Len);

			if ((Error = BifrostFwrite__(Buf.Ptr, Buf.Cap, File, 0)) < 0) {
				return Error;
			}

			ToPrint -= (Buf.Cap - Buf.Len), Buf.Len = 0;
		}

		(void)memcpy(&Buf.Ptr[Buf.Len], &Ptr[Cursor - ToPrint], ToPrint);
		Buf.Len += ToPrint, ToPrint = 0;

		if (Cursor == Len) {
			if (Buf.Len != 0) {
				if ((Error = BifrostFwrite__(Buf.Ptr, Buf.Len, File, 0)) < 0) {
					return Error;
				}
			}
			
			goto ExitFunction;
		}

		if (Buf.Cap - Buf.Len < 4) {
			if ((Error = BifrostFwrite__(Buf.Ptr, Buf.Len, File, 0)) < 0) {
				return Error;
			}

			Buf.Len = 0;
		}

		switch (Char = (unsigned char)Ptr[Cursor]) {
			case '\0':
				Buf.Ptr[Buf.Len] = '\\', Buf.Ptr[Buf.Len + 1] = '0', Buf.Len += 2;
				break;

			case '\a':
				Buf.Ptr[Buf.Len] = '\\', Buf.Ptr[Buf.Len + 1] = 'a', Buf.Len += 2;
				break;

			case '\b':
				Buf.Ptr[Buf.Len] = '\\', Buf.Ptr[Buf.Len + 1] = 'b', Buf.Len += 2;
				break;

			case '\f':
				Buf.Ptr[Buf.Len] = '\\', Buf.Ptr[Buf.Len + 1] = 'f', Buf.Len += 2;
				break;

			case '\n':
				Buf.Ptr[Buf.Len] = '\\', Buf.Ptr[Buf.Len + 1] = 'n', Buf.Ptr[Buf.Len + 2] = '\n', Buf.Len += 3;
				break;

			case '\r':
				Buf.Ptr[Buf.Len] = '\\', Buf.Ptr[Buf.Len + 1] = 'r', Buf.Len += 2;
				break;

			case '\t':
				Buf.Ptr[Buf.Len] = '\\', Buf.Ptr[Buf.Len + 1] = 't', Buf.Len += 2;
				break;

			case '\v':
				Buf.Ptr[Buf.Len] = '\\', Buf.Ptr[Buf.Len + 1] = 'v', Buf.Len += 2;
				break;

			default:
				Buf.Ptr[Buf.Len] = '\\', Buf.Ptr[Buf.Len + 1] = 'x', Buf.Ptr[Buf.Len + 2] = BIFROST_HEXDIGITS__[(Char >> 4) & 15], Buf.Ptr[Buf.Len + 3] = BIFROST_HEXDIGITS__[Char & 15], Buf.Len += 4;
				break;
		}
	}

ExitFunction:
	return (Error == 0 && (Flag & BIFROST_IO_FLUSHBUF) == BIFROST_IO_FLUSHBUF && fflush(File) != 0) ? -errno : Error;
}

//+=============================================================================================================+
//| Writes the contents of Ptr into the specified File until Len bytes have been written or an error that is    |
//| not EINTR is detected.                                                                                      |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Ptr:                                                                                                      |
//|   The string containing the data to write into the file.                                                    |
//|                                                                                                             |
//| * Len:                                                                                                      |
//|   The amount of data to write from Ptr. Len must be < PTRDIFF_MAX.                                          |
//|                                                                                                             |
//| * File:                                                                                                     |
//|   The file descriptor of the file to write into. File must refer to a file already opened for writing.      |
//|   The file cursor is not positioned at the start of the file before writing.                                |
//|                                                                                                             |
//| * Flag:                                                                                                     |
//|   BIFROST_IO_SYNCDATA                                                                                       |
//|   Perform an explicit fsync(2) on the specified file descriptor after writing into it.                      |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and on errors, this function will return a negative number that     |
//| corresponds to the detected error, i.e., -errno.                                                            |
//+=============================================================================================================+
static int BifrostWrite__(const char *Ptr, size_t Len, int File, int Flag) {
	for (long long int WriteLen = 0; Len != 0; /* ( x _ x) */) {
		errno = 0, WriteLen = write(File, Ptr, BIFROST_CAST__(Len));

		if (errno != 0 && errno != EINTR) {
			return -errno;
		}

		if (WriteLen > 0) {
			Ptr += (size_t)WriteLen, Len -= (size_t)WriteLen;
		}
	}

	return ((Flag & BIFROST_IO_SYNCDATA) == BIFROST_IO_SYNCDATA) ? BifrostFsync__(File) : 0;
}

//+=============================================================================================================+
//| Writes the contents of Ptr into the specified File until Len bytes have been written or an error that is    |
//| not EINTR is detected, while escaping every control character encountered.                                  |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Ptr:                                                                                                      |
//|   The string containing the data to write into the file.                                                    |
//|                                                                                                             |
//| * Len:                                                                                                      |
//|   The amount of data to write from Ptr. Len must be < PTRDIFF_MAX.                                          |
//|                                                                                                             |
//| * File:                                                                                                     |
//|   The file descriptor of the file to write into. File must refer to a file already opened for writing.      |
//|   The file cursor is not positioned at the start of the file before writing.                                |
//|                                                                                                             |
//| * Flag                                                                                                      |
//|   BIFROST_IO_SYNCDATA                                                                                       |
//|   Perform an explicit fsync(2) on the specified file descriptor after writing into it.                      |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and on errors, this function will return a negative number that     |
//| corresponds to the detected error, i.e., -errno.                                                            |
//+=============================================================================================================+
static int BifrostWriteEscaped__(const char *Ptr, size_t Len, int File, int Flag) {
	int Error = 0;

	if (Len == 0) {
		goto ExitFunction;
	}

	struct BifrostHeap Buf = { .Ptr = (char[BIFROST_BUFSIZE]) { 0 }, .Len = 0, .Cap = BIFROST_BUFSIZE };
	unsigned char Char = '\0';

	for (size_t Cursor = 0, ToPrint = 0; Cursor < Len + 1; Cursor += 1) {
		if (Cursor != Len && Ptr[Cursor] >= ' ' && Ptr[Cursor] <= '~') {
			ToPrint += 1;
			continue;
		}

		while (ToPrint > Buf.Cap - Buf.Len) {
			(void)memcpy(&Buf.Ptr[Buf.Len], &Ptr[Cursor - ToPrint], Buf.Cap - Buf.Len);

			if ((Error = BifrostWrite__(Buf.Ptr, Buf.Cap, File, 0)) < 0) {
				return Error;
			}

			ToPrint -= (Buf.Cap - Buf.Len), Buf.Len = 0;
		}

		(void)memcpy(&Buf.Ptr[Buf.Len], &Ptr[Cursor - ToPrint], ToPrint);
		Buf.Len += ToPrint, ToPrint = 0;

		if (Cursor == Len) {
			if (Buf.Len != 0) {
				if ((Error = BifrostWrite__(Buf.Ptr, Buf.Len, File, 0)) < 0) {
					return Error;
				}
			}
			
			goto ExitFunction;
		}

		if (Buf.Cap - Buf.Len < 4) {
			if ((Error = BifrostWrite__(Buf.Ptr, Buf.Len, File, 0)) < 0) {
				return Error;
			}

			Buf.Len = 0;
		}

		switch (Char = (unsigned char)Ptr[Cursor]) {
			case '\0':
				Buf.Ptr[Buf.Len] = '\\', Buf.Ptr[Buf.Len + 1] = '0', Buf.Len += 2;
				break;

			case '\a':
				Buf.Ptr[Buf.Len] = '\\', Buf.Ptr[Buf.Len + 1] = 'a', Buf.Len += 2;
				break;

			case '\b':
				Buf.Ptr[Buf.Len] = '\\', Buf.Ptr[Buf.Len + 1] = 'b', Buf.Len += 2;
				break;

			case '\f':
				Buf.Ptr[Buf.Len] = '\\', Buf.Ptr[Buf.Len + 1] = 'f', Buf.Len += 2;
				break;

			case '\n':
				Buf.Ptr[Buf.Len] = '\\', Buf.Ptr[Buf.Len + 1] = 'n', Buf.Ptr[Buf.Len + 2] = '\n', Buf.Len += 3;
				break;

			case '\r':
				Buf.Ptr[Buf.Len] = '\\', Buf.Ptr[Buf.Len + 1] = 'r', Buf.Len += 2;
				break;

			case '\t':
				Buf.Ptr[Buf.Len] = '\\', Buf.Ptr[Buf.Len + 1] = 't', Buf.Len += 2;
				break;

			case '\v':
				Buf.Ptr[Buf.Len] = '\\', Buf.Ptr[Buf.Len + 1] = 'v', Buf.Len += 2;
				break;

			default:
				Buf.Ptr[Buf.Len] = '\\', Buf.Ptr[Buf.Len + 1] = 'x', Buf.Ptr[Buf.Len + 2] = BIFROST_HEXDIGITS__[(Char >> 4) & 15], Buf.Ptr[Buf.Len + 3] = BIFROST_HEXDIGITS__[Char & 15], Buf.Len += 4;
				break;
		}
	}

ExitFunction:
	return (Error == 0 && (Flag & BIFROST_IO_SYNCDATA) == BIFROST_IO_SYNCDATA) ? BifrostFsync__(File) : Error;
}

//+=============================================================================================================+
//| Writes the contents of Ptr into the specified File until Len bytes have been written or an error that is    |
//| not EINTR is detected.                                                                                      |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Ptr:                                                                                                      |
//|   The string containing the data to write into the file.                                                    |
//|                                                                                                             |
//| * Len:                                                                                                      |
//|   The amount of data to write from Ptr. Len must be < PTRDIFF_MAX.                                          |
//|                                                                                                             |
//| * File:                                                                                                     |
//|   The FILE stream to write into. File must be passed in as a non-NULL pointer to a FILE stream already      |
//|   opened for writing. The file cursor is not positioned at the start of the FILE before writing.            |
//|                                                                                                             |
//| * Flag:                                                                                                     |
//|   BIFROST_IO_NOBUFFER                                                                                       |
//|   Perform an explicit fflush(3) and setvbuf(3) with _IONBF on the specified FILE before writing into it.    |
//|                                                                                                             |
//|   BIFROST_IO_FLUSHBUF                                                                                       |
//|   Perform an explicit fflush(3) on the specified FILE after writing into it.                                |
//|                                                                                                             |
//|   BIFROST_IO_DBGPRINT                                                                                       |
//|   Escape every control character encountered while writing into the specified FILE.                         |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and on errors, this function will return a negative number that     |
//| corresponds to the detected error, i.e., -errno.                                                            |
//+=============================================================================================================+
int BifrostFwrite(const char *Ptr, size_t Len, FILE *File, int Flag) {
	if (File == NULL || Len >= PTRDIFF_MAX || (Ptr == NULL && Len != 0)) {
		return -EINVAL;
	}

	return ((Flag & BIFROST_IO_DBGPRINT) == BIFROST_IO_DBGPRINT) ? BifrostFwriteEscaped__(Ptr, Len, File, Flag) : BifrostFwrite__(Ptr, Len, File, Flag);
}

//+=============================================================================================================+
//| Writes the contents of Ptr into the specified File until Len bytes have been written or an error that is    |
//| not EINTR is detected.                                                                                      |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Ptr:                                                                                                      |
//|   The string containing the data to write into the file.                                                    |
//|                                                                                                             |
//| * Len:                                                                                                      |
//|   The amount of data to write from Ptr. Len must be < PTRDIFF_MAX.                                          |
//|                                                                                                             |
//| * File:                                                                                                     |
//|   The file descriptor of the file to write into. File must refer to a file already opened for writing.      |
//|   The file cursor is not positioned at the start of the file before writing.                                |
//|                                                                                                             |
//| * Flag:                                                                                                     |
//|   BIFROST_IO_SYNCDATA                                                                                       |
//|   Perform an explicit fsync(2) on the specified file descriptor after writing into it.                      |
//|                                                                                                             |
//|   BIFROST_IO_DBGPRINT                                                                                       |
//|   Escape every control character encountered while writing into the specified File.                         |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and on errors, this function will return a negative number that     |
//| corresponds to the detected error, i.e., -errno.                                                            |
//+=============================================================================================================+
int BifrostWrite(const char *Ptr, size_t Len, int File, int Flag) {
	if (File < 0 || Len >= PTRDIFF_MAX || (Ptr == NULL && Len != 0)) {
		return -EINVAL;
	}

	return ((Flag & BIFROST_IO_DBGPRINT) == BIFROST_IO_DBGPRINT) ? BifrostWriteEscaped__(Ptr, Len, File, Flag) : BifrostWrite__(Ptr, Len, File, Flag);
}
