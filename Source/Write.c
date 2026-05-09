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
//| * File is the file descriptor of the opened file.                                                           |
//+=============================================================================================================+
//| FOREWARNING                                                                                                 |
//+=============================================================================================================+
//| * File must refer to a valid open file descriptor.                                                          |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and on errors, this function will return a negative number that     |
//| corresponds to the detected error.                                                                          |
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
//| * Ptr is the string containing the data to write into the file.                                             |
//| * Len is the amount of data to write from Ptr.                                                              |
//| * File is the FILE stream to write into.                                                                    |
//| * Flag                                                                                                      |
//|   BIFROST_IO_NOBUFFER                                                                                       |
//|   Perform an explicit fflush(3) and setvbuf(3) with _IONBF on the specified FILE before writing into it.    |
//|                                                                                                             |
//|   BIFROST_IO_FLUSHBUF                                                                                       |
//|   Perform an explicit fflush(3) on the specified FILE after writing into it.                                |
//+=============================================================================================================+
//| FOREWARNING                                                                                                 |
//+=============================================================================================================+
//| * File must be passed in as a non-NULL pointer.                                                             |
//| * Len must be < SSIZE_MAX.                                                                                  |
//| * File must refer to a FILE already opened for writing.                                                     |
//| * The file cursor is not positioned at the start of File before writing into it.                            |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and on errors, this function will return a negative number that     |
//| corresponds to the detected error.                                                                          |
//+=============================================================================================================+
static int BifrostFwrite__(const char *Ptr, size_t Len, FILE *File, int Flag) {
	if ((Flag & BIFROST_IO_NOBUFFER) == BIFROST_IO_NOBUFFER) {
		if (fflush(File) != 0 || setvbuf(File, NULL, _IONBF, 0) != 0) {
			return -errno;
		}
	}

	while (Len != 0) {
		errno = 0;
		size_t WriteLen = fwrite(Ptr, 1, Len, File);

		if (errno != 0 && errno != EINTR) {
			return -errno;
		}

		if (WriteLen > 0) {
			Ptr += WriteLen;
			Len -= WriteLen;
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
//| * Ptr is the string containing the data to write into the file.                                             |
//| * Len is the amount of data to write from Ptr.                                                              |
//| * File is the FILE stream to write into.                                                                    |
//| * Flag                                                                                                      |
//|   BIFROST_IO_NOBUFFER                                                                                       |
//|   Perform an explicit fflush(3) and setvbuf(3) with _IONBF on the specified FILE before writing into it.    |
//|                                                                                                             |
//|   BIFROST_IO_FLUSHBUF                                                                                       |
//|   Perform an explicit fflush(3) on the specified FILE after writing into it.                                |
//+=============================================================================================================+
//| FOREWARNING                                                                                                 |
//+=============================================================================================================+
//| * File must be passed in as a non-NULL pointer.                                                             |
//| * Len must be < SSIZE_MAX.                                                                                  |
//| * File must refer to a FILE already opened for writing.                                                     |
//| * The file cursor is not positioned at the start of File before writing into it.                            |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and on errors, this function will return a negative number that     |
//| corresponds to the detected error.                                                                          |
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

	struct BifrostSlice Escape = { .Ptr = (char[5]) { '\\', '\0', '\0', '\0', '\0' }, .Len = 0 };
	struct BifrostSlice Printable = { 0 };

	for (size_t Cursor = 0; Cursor < Len + 1; Cursor += 1) {
		if (Cursor != Len && Ptr[Cursor] >= 32 && Ptr[Cursor] <= 126) {
			Printable.Len += 1;
			continue;
		}

		Printable.Ptr = (char *)&Ptr[Cursor - Printable.Len];

		if (Cursor == Len) {
			if (Printable.Len != 0) {
				Error = BifrostFwrite__(Printable.Ptr, Printable.Len, File, 0);
			}

			goto ExitFunction;
		}

		unsigned char Char = (unsigned char)Ptr[Cursor];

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
				Escape.Ptr[2] = BIFROST_HEXDIGITS__[(Char >> 4) & 15];
				Escape.Ptr[3] = BIFROST_HEXDIGITS__[Char & 15];
				Escape.Ptr[4] = '\0';
				Escape.Len = 4;
				break;
		}

		if ((Error = BifrostFwrite__(Printable.Ptr, Printable.Len, File, 0)) < 0 || (Error = BifrostFwrite__(Escape.Ptr, Escape.Len, File, 0)) < 0) {
			goto ExitFunction;
		}

		Printable.Len = 0;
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
//| * Ptr is the string containing the data to write into the file.                                             |
//| * Len is the amount of data to write from Ptr.                                                              |
//| * File is the file descriptor of the file to write into.                                                    |
//| * Flag                                                                                                      |
//|   BIFROST_IO_SYNCDATA                                                                                       |
//|   Perform an explicit fsync(2) on the specified file descriptor after writing into it.                      |
//+=============================================================================================================+
//| FOREWARNING                                                                                                 |
//+=============================================================================================================+
//| * Len must be < SSIZE_MAX.                                                                                  |
//| * File must refer to a file descriptor already opened for writing.                                          |
//| * The file cursor is not positioned at the start of File before writing into it.                            |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and on errors, this function will return a negative number that     |
//| corresponds to the detected error.                                                                          |
//+=============================================================================================================+
static int BifrostWrite__(const char *Ptr, size_t Len, int File, int Flag) {
	while (Len != 0) {
		errno = 0;
		ssize_t WriteLen = write(File, Ptr, BIFROST_CAST__(Len));

		if (errno != 0 && errno != EINTR) {
			return -errno;
		}

		if (WriteLen > 0) {
			Ptr += (size_t)WriteLen;
			Len -= (size_t)WriteLen;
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
//| * Ptr is the string containing the data to write into the file.                                             |
//| * Len is the amount of data to write from Ptr.                                                              |
//| * File is the file descriptor of the file to write into.                                                    |
//| * Flag                                                                                                      |
//|   BIFROST_IO_SYNCDATA                                                                                       |
//|   Perform an explicit fsync(2) on the specified file descriptor after writing into it.                      |
//+=============================================================================================================+
//| FOREWARNING                                                                                                 |
//+=============================================================================================================+
//| * Len must be < SSIZE_MAX.                                                                                  |
//| * File must refer to a file descriptor already opened for writing.                                          |
//| * The file cursor is not positioned at the start of File before writing into it.                            |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and on errors, this function will return a negative number that     |
//| corresponds to the detected error.                                                                          |
//+=============================================================================================================+
static int BifrostWriteEscaped__(const char *Ptr, size_t Len, int File, int Flag) {
	int Error = 0;

	if (Len == 0) {
		goto ExitFunction;
	}

	struct BifrostSlice Escape = { .Ptr = (char[5]) { '\\', '\0', '\0', '\0', '\0' }, .Len = 0 };
	struct BifrostSlice Printable = { 0 };

	for (size_t Cursor = 0; Cursor < Len + 1; Cursor += 1) {
		if (Cursor != Len && Ptr[Cursor] >= 32 && Ptr[Cursor] <= 126) {
			Printable.Len += 1;
			continue;
		}

		Printable.Ptr = (char *)&Ptr[Cursor - Printable.Len];

		if (Cursor == Len) {
			if (Printable.Len != 0) {
				Error = BifrostWrite__(Printable.Ptr, Printable.Len, File, 0);
			}

			goto ExitFunction;
		}

		unsigned char Char = (unsigned char)Ptr[Cursor];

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
				Escape.Ptr[2] = BIFROST_HEXDIGITS__[(Char >> 4) & 15];
				Escape.Ptr[3] = BIFROST_HEXDIGITS__[Char & 15];
				Escape.Ptr[4] = '\0';
				Escape.Len = 4;
				break;
		}

		if ((Error = BifrostWrite__(Printable.Ptr, Printable.Len, File, 0)) < 0 || (Error = BifrostWrite__(Escape.Ptr, Escape.Len, File, 0)) < 0) {
			goto ExitFunction;
		}

		Printable.Len = 0;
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
//| * Ptr is the string containing the data to write into the file.                                             |
//| * Len is the amount of data to write from Ptr.                                                              |
//| * File is the FILE stream to write into.                                                                    |
//| * Flag                                                                                                      |
//|   BIFROST_IO_NOBUFFER                                                                                       |
//|   Perform an explicit fflush(3) and setvbuf(3) with _IONBF on the specified FILE before writing into it.    |
//|                                                                                                             |
//|   BIFROST_IO_FLUSHBUF                                                                                       |
//|   Perform an explicit fflush(3) on the specified FILE after writing into it.                                |
//|                                                                                                             |
//|   BIFROST_IO_DBGPRINT                                                                                       |
//|   Escape every control character encountered while writing into the specified FILE.                         |
//+=============================================================================================================+
//| FOREWARNING                                                                                                 |
//+=============================================================================================================+
//| * File must be passed in as a non-NULL pointer.                                                             |
//| * Len must be < SSIZE_MAX.                                                                                  |
//| * File must refer to a FILE already opened for writing.                                                     |
//| * The file cursor is not positioned at the start of File before writing into it.                            |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and on errors, this function will return a negative number that     |
//| corresponds to the detected error.                                                                          |
//+=============================================================================================================+
int BifrostFwrite(const char *Ptr, size_t Len, FILE *File, int Flag) {
	if (File == NULL || (Ptr == NULL && Len != 0)) {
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
//| * Ptr is the string containing the data to write into the file.                                             |
//| * Len is the amount of data to write from Ptr.                                                              |
//| * File is the file descriptor of the file to write into.                                                    |
//| * Flag                                                                                                      |
//|   BIFROST_IO_SYNCDATA                                                                                       |
//|   Perform an explicit fsync(2) on the specified file descriptor after writing into it.                      |
//|                                                                                                             |
//|   BIFROST_IO_DBGPRINT                                                                                       |
//|   Escape every control character encountered while writing into the specified File.                         |
//+=============================================================================================================+
//| FOREWARNING                                                                                                 |
//+=============================================================================================================+
//| * Len must be < SSIZE_MAX.                                                                                  |
//| * File must refer to a file descriptor already opened for writing.                                          |
//| * The file cursor is not positioned at the start of File before writing into it.                            |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and on errors, this function will return a negative number that     |
//| corresponds to the detected error.                                                                          |
//+=============================================================================================================+
int BifrostWrite(const char *Ptr, size_t Len, int File, int Flag) {
	if (File < 0 || (Ptr == NULL && Len != 0)) {
		return -EINVAL;
	}

	return ((Flag & BIFROST_IO_DBGPRINT) == BIFROST_IO_DBGPRINT) ? BifrostWriteEscaped__(Ptr, Len, File, Flag) : BifrostWrite__(Ptr, Len, File, Flag);
}
