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
#include <sys/stat.h>
#include <unistd.h>

#if defined(_WIN32)
	#define BIFROST_CAST(Var__) ((unsigned int)(Var__))
#else
	#define BIFROST_CAST(Var__) (Var__)
#endif

//+=============================================================================================================+
//| Reads the contents of the FILE into the provided structure until either Len bytes have been read, an EOF    |
//| has been detected, or an error that is not EINTR has been detected.                                         |
//| Note that the file cursor is not positioned at the start of the file, String->Len is not set to 0 before    |
//| reading from the file, and that String->Ptr is NUL terminated by this function.                             |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * String is the pointer to the BifrostString structure to store the data read from the file.                |
//| * Len is the maximum number of bytes to read from the file. If this parameter is the special value 0,       |
//|   this function will attempt to read the entire file.                                                       |
//| * File is the pointer to the opened FILE.                                                                   |
//| * Flag                                                                                                      |
//|   BIFROST_IO_SIZEHINT                                                                                       |
//|   Estimate the size of the provided file and (re)allocate memory accordingly before reading from it.        |
//|                                                                                                             |
//|   BIFROST_IO_NOBUFFER                                                                                       |
//|   Set the _IONBF flag on the provided FILE before reading from it.                                          |
//+=============================================================================================================+
//| PRECONDITIONS                                                                                               |
//+=============================================================================================================+
//| * String, String->Ptr, File must non-NULL pointers.                                                         |
//| * String->Cap must be >= String->Len and < (PTRDIFF_MAX - 1).                                               |
//| * Per the requirements of BifrostRealloc(), (Len + 1) must be < (PTRDIFF_MAX - 1).                          |
//| * Per the requirements of setvbuf(3), if the value of Flag is BIFROST_IO_NOBUFFER, no IO operation should   |
//|   have been performed on the FILE before calling this function.                                             |
//| * File must refer to a FILE already opened for reading.                                                     |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and if an error is detected, this function will return a negative   |
//| number that corresponds to the detected error.                                                              |
//+=============================================================================================================+
int BifrostFread(struct BifrostString *String, size_t Len, FILE *File, int Flag) {
	if ((Flag & BIFROST_IO_NOBUFFER) == BIFROST_IO_NOBUFFER) {
		(void)setvbuf(File, NULL, _IONBF, 0);
	}

	if ((Flag & BIFROST_IO_SIZEHINT) == BIFROST_IO_SIZEHINT) {
		long Position = ftell(File);
		long SizeHint = (Position >= 0 && fseek(File, 0, SEEK_END) == 0) ? ftell(File) : -1;

		if (SizeHint >= 0 && fseek(File, Position, SEEK_SET) == -1) {
			return -errno;
		}

		size_t Cap = String->Len + 1;
		{
			if (SizeHint <= 0) {
				Cap += ((Len == 0) ? BIFROST_BUFSIZE : BIFROST_MIN(BIFROST_BUFSIZE, Len));
			}
			else {
				Cap += ((Len == 0) ? (size_t)SizeHint : BIFROST_MIN((size_t)SizeHint, Len));
			}
		};

		if (Cap > String->Cap) {
			int RetVal = BifrostRealloc((void **)&String->Ptr, &String->Cap, sizeof(*String->Ptr), Cap, 0);

			if (RetVal < 0) {
				return RetVal;
			}
		}
	}

	size_t TmpLen = Len;

	while (1) {
		if (String->Len == String->Cap) {
			size_t Cap = String->Cap + 1;
			{
				if (String->Cap == 0) {
					Cap += ((TmpLen == 0) ? BIFROST_BUFSIZE : BIFROST_MIN(BIFROST_BUFSIZE, Len));
				}
				else {
					Cap += ((TmpLen == 0) ? String->Cap / 2 : BIFROST_MIN(String->Cap / 2, Len));
				}
			};

			int RetVal = BifrostRealloc((void **)&String->Ptr, &String->Cap, sizeof(*String->Ptr), Cap, 0);

			if (RetVal < 0) {
				return RetVal;
			}
		}

		errno = 0;
		size_t ReadLen = fread(&String->Ptr[String->Len], sizeof(*String->Ptr), (TmpLen == 0) ? String->Cap - String->Len : BIFROST_MIN(String->Cap - String->Len, Len), File);

		if (errno != 0 && errno != EINTR) {
			return -errno;
		}

		if (ReadLen > 0) {
			String->Len += ReadLen;
			Len = (TmpLen == 0) ? 0 : Len - ReadLen;
		}

		if ((ReadLen == 0 && ferror(File) == 0) || (TmpLen != 0 && Len == 0)) {
			if (String->Len == String->Cap) {
				int RetVal = BifrostRealloc((void **)&String->Ptr, &String->Cap, sizeof(*String->Ptr), String->Len + 1, 0);

				if (RetVal < 0) {
					return RetVal;
				}
			}

			return (String->Ptr[String->Len] = '\0');
		}
	}
}

//+=============================================================================================================+
//| Reads the contents of the file descriptor into the provided structure until either Len bytes have been      |
//| read, an EOF has been detected or an error that is not EINTR has been detected.                             |
//| Note that the file cursor is not positioned at the start of the file, String->Len is not set to 0 before    |
//| reading from the file, and that String->Ptr is NUL terminated by this function.                             |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * String is the pointer to the BifrostString structure to store the data read from the file.                |
//| * Len is the maximum number of bytes to read from the file. If this parameter is the special value 0,       |
//|   this function will attempt to read the entire file.                                                       |
//| * File is the file descriptor of the opened file.                                                           |
//| * Flag                                                                                                      |
//|   BIFROST_IO_SIZEHINT                                                                                       |
//|   Estimate the size of the provided file and (re)allocate memory accordingly before reading from it.        |
//+=============================================================================================================+
//| PRECONDITIONS                                                                                               |
//+=============================================================================================================+
//| * String, String->Ptr must non-NULL pointers.                                                               |
//| * String->Cap must be >= String->Len and < (PTRDIFF_MAX - 1).                                               |
//| * Per the requirements of BifrostRealloc(), (Len + 1) must be < (PTRDIFF_MAX - 1).                          |
//| * File must refer to a file / stream already opened for reading.                                            |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and if an error is detected, this function will return a negative   |
//| number that corresponds to the detected error.                                                              |
//+=============================================================================================================+
int BifrostRead(struct BifrostString *String, size_t Len, int File, int Flag) {
	if ((Flag & BIFROST_IO_SIZEHINT) == BIFROST_IO_SIZEHINT) {
		struct stat StatBuf = { 0 };

		size_t Cap = String->Len + 1;
		{
			if (fstat(File, &StatBuf) == -1 || StatBuf.st_size == 0) {
				Cap += ((Len == 0) ? BIFROST_BUFSIZE : BIFROST_MIN(BIFROST_BUFSIZE, Len));
			}
			else {
				Cap += ((Len == 0) ? (size_t)StatBuf.st_size : BIFROST_MIN((size_t)StatBuf.st_size, Len));
			}
		};

		if (Cap > String->Cap) {
			int RetVal = BifrostRealloc((void **)&String->Ptr, &String->Cap, sizeof(*String->Ptr), Cap, 0);

			if (RetVal < 0) {
				return RetVal;
			}
		}
	}

	size_t TmpLen = Len;

	while (1) {
		if (String->Len == String->Cap) {
			size_t Cap = String->Cap + 1;
			{
				if (String->Cap == 0) {
					Cap += ((TmpLen == 0) ? BIFROST_BUFSIZE : BIFROST_MIN(BIFROST_BUFSIZE, Len));
				}
				else {
					Cap += ((TmpLen == 0) ? String->Cap / 2 : BIFROST_MIN(String->Cap / 2, Len));
				}
			};

			int RetVal = BifrostRealloc((void **)&String->Ptr, &String->Cap, sizeof(*String->Ptr), Cap, 0);

			if (RetVal < 0) {
				return RetVal;
			}
		}

		errno = 0;
		ssize_t ReadLen = read(File, &String->Ptr[String->Len], BIFROST_CAST((TmpLen == 0) ? String->Cap - String->Len : BIFROST_MIN(String->Cap - String->Len, Len)));

		if (errno != 0 && errno != EINTR) {
			return -errno;
		}

		if (ReadLen > 0) {
			String->Len += (size_t)ReadLen;
			Len = (TmpLen == 0) ? 0 : Len - (size_t)ReadLen;
		}

		if (ReadLen == 0 || (TmpLen != 0 && Len == 0)) {
			if (String->Len == String->Cap) {
				int RetVal = BifrostRealloc((void **)&String->Ptr, &String->Cap, sizeof(*String->Ptr), String->Len + 1, 0);

				if (RetVal < 0) {
					return RetVal;
				}
			}

			return (String->Ptr[String->Len] = '\0');
		}
	}
}
