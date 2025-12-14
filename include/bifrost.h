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

#ifndef BIFROST_H
#define BIFROST_H 1

#include <inttypes.h>
#include <stdio.h>

//+-------------------------------------------------------------------------------------------------------------+
//| libbifrost version information.                                                                             |
//+-------------------------------------------------------------------------------------------------------------+
#define BIFROST_VERSION "2.1.0"
#define BIFROST_VERSION_MAJOR 2
#define BIFROST_VERSION_MINOR 1
#define BIFROST_VERSION_PATCH 0

//+-------------------------------------------------------------------------------------------------------------+
//| CONSTANTS                                                                                                   |
//+-------------------------------------------------------------------------------------------------------------+
//| Initial buffer size to default to if file size estimation fails.                                            |
//+-------------------------------------------------------------------------------------------------------------+
#define BIFROST_IO_DEFAULT_SIZE 4096

//+-------------------------------------------------------------------------------------------------------------+
//| Estimated maximum number of bytes a specified path can contain.                                             |
//+-------------------------------------------------------------------------------------------------------------+
#define BIFROST_PATH_MAX 4096

//+-------------------------------------------------------------------------------------------------------------+
//| The specified file path is relative and has no prefix. e.g., this\path, this/path.                          |
//+-------------------------------------------------------------------------------------------------------------+
#define BIFROST_PATH_PREFIX_NONE 0x0

//+-------------------------------------------------------------------------------------------------------------+
//| The file path starts with a single path seperator. e.g. /this/path, \this\path.                             |
//+-------------------------------------------------------------------------------------------------------------+
#define BIFROST_PATH_PREFIX_ROOT 0x100

//+-------------------------------------------------------------------------------------------------------------+
//| The file path starts with double path seperator characters. e.g //server/share, \\server\share.             |
//+-------------------------------------------------------------------------------------------------------------+
#define BIFROST_PATH_PREFIX_UNC_ABSOLUTE 0x200

//+-------------------------------------------------------------------------------------------------------------+
//| The file path starts with a drive letter and a path seperator. e.g., C:\this\path, C:/this/path.            |
//+-------------------------------------------------------------------------------------------------------------+
#define BIFROST_PATH_PREFIX_DRIVE_ABSOLUTE 0x300

//+-------------------------------------------------------------------------------------------------------------+
//| The file path starts with only the drive letter. e.g., C:this/path, C:this\path.                            |
//+-------------------------------------------------------------------------------------------------------------+
#define BIFROST_PATH_PREFIX_DRIVE_RELATIVE 0x400

//+-------------------------------------------------------------------------------------------------------------+
//| The file path starts with \\?\ or \??\. e.g \\?\x:\this\path, \\?\X:/this/path.                             |
//+-------------------------------------------------------------------------------------------------------------+
#define BIFROST_PATH_PREFIX_ROOT_LOCAL 0x500

//+-------------------------------------------------------------------------------------------------------------+
//| The file path starts with \\.\. e.g. \\.\X:\this\path, \\.\X:/this\path.                                    |
//+-------------------------------------------------------------------------------------------------------------+
#define BIFROST_PATH_PREFIX_LOCAL_DEVICE 0x600

//+-------------------------------------------------------------------------------------------------------------+
//| Path component seperation character.                                                                        |
//+-------------------------------------------------------------------------------------------------------------+
#ifdef _WIN32
	#define BIFROST_PATH_SEPERATOR '\\'
#else
	#define BIFROST_PATH_SEPERATOR '/'
#endif

//+-------------------------------------------------------------------------------------------------------------+
//| FLAGS                                                                                                       |
//+-------------------------------------------------------------------------------------------------------------+
//| IO operations flag to estimate the size of a provided file before performing initial memory allocation.     |
//+-------------------------------------------------------------------------------------------------------------+
#define BIFROST_IO_SIZEHINT 0x100

//+-------------------------------------------------------------------------------------------------------------+
//| IO operations flag to disable file / stream buffering before reading / writing.                             |
//+-------------------------------------------------------------------------------------------------------------+
#define BIFROST_IO_NOBUFFER 0x200

//+-------------------------------------------------------------------------------------------------------------+
//| Path operations flag to create the missing parent directories in a specified path.                          |
//+-------------------------------------------------------------------------------------------------------------+
#define BIFROST_PATH_CREATE_PARENTS 0x2000

//+-------------------------------------------------------------------------------------------------------------+
//| Alloc operations flag to set the allocated memory range to 0.                                               |
//+-------------------------------------------------------------------------------------------------------------+
#define BIFROST_ALLOC_ZERO_RANGE 0x1500

//+-------------------------------------------------------------------------------------------------------------+
//| Macro for retrieving the number of elements in a specified array.                                           |
//+-------------------------------------------------------------------------------------------------------------+
//| PARAMETERS                                                                                                  |
//+-------------------------------------------------------------------------------------------------------------+
//| * Array__ is the array to return the size of.                                                               |
//+-------------------------------------------------------------------------------------------------------------+
//| PRECONDITIONS                                                                                               |
//+-------------------------------------------------------------------------------------------------------------+
//| * Array__ must have at least one element. i.e., Array__[0] and must be valid and non-NULL.                  |
//+-------------------------------------------------------------------------------------------------------------+
//| RETURN VALUE                                                                                                |
//+-------------------------------------------------------------------------------------------------------------+
//| This macro will return a size_t containing the number of elements in the specified array.                   |
//+-------------------------------------------------------------------------------------------------------------+
#define BIFROST_ARRAY_SIZE(Array__) (sizeof(Array__) / sizeof(Array__[0]))

//+-------------------------------------------------------------------------------------------------------------+
//| Structure for creating and managing writable, dynamic C strings.                                            |
//+-------------------------------------------------------------------------------------------------------------+
struct BifrostString {
	//+-----------------------------------------------------------------------------------------------------+
	//| The string.                                                                                         |
	//+-----------------------------------------------------------------------------------------------------+
	char *StrBuf;

	//+-----------------------------------------------------------------------------------------------------+
	//| The total number of bytes / characters stored in the string.                                        |
	//+-----------------------------------------------------------------------------------------------------+
	size_t StrLen;

	//+-----------------------------------------------------------------------------------------------------+
	//| The total amount of memory allocated for the string.                                                |
	//+-----------------------------------------------------------------------------------------------------+
	size_t StrCap;
};

//+-------------------------------------------------------------------------------------------------------------+
//| Executes the provided command as a child process, waits for it to finish and collects the results of its    |
//| standard output stream, standard error stream and exit code.                                                |
//+-------------------------------------------------------------------------------------------------------------+
//| DOCUMENTATION                                                                                               |
//+-------------------------------------------------------------------------------------------------------------+
//| Refer to src/runcommand.c for complete documentation.                                                       |
//+-------------------------------------------------------------------------------------------------------------+
int BifrostRunCommand(struct BifrostString *StdOut, struct BifrostString *StdErr, int *ExitCode, const char *Command, const char *InpStr, size_t InpStrLen);

//+-------------------------------------------------------------------------------------------------------------+
//| Executes the provided command as a child process, waits for it to finish then captures and compares the     |
//| contents of its standard streams and exit code with the provided values.                                    |
//+-------------------------------------------------------------------------------------------------------------+
//| DOCUMENTATION                                                                                               |
//+-------------------------------------------------------------------------------------------------------------+
//| Refer to src/runtest.c for complete documentation.                                                          |
//+-------------------------------------------------------------------------------------------------------------+
int BifrostRunTest(struct BifrostString *StdOut, struct BifrostString *StdErr, int *ExitCode, const char *Command, const char *InpStr, const char *OutStr, const char *ErrStr, int RetVal);

//+-------------------------------------------------------------------------------------------------------------+
//| Reads the contents of an open file / stream into the provided buffer until an EOF is detected or until      |
//| an error that is not EINTR is detected, updating the number of bytes read, and allocating more memory       |
//| for the buffer as needed.                                                                                   |
//+-------------------------------------------------------------------------------------------------------------+
//| DOCUMENTATION                                                                                               |
//+-------------------------------------------------------------------------------------------------------------+
//| Refer to src/readall.c for complete documentation.                                                          |
//+-------------------------------------------------------------------------------------------------------------+
int BifrostFreadAll(char **Buffer, size_t *BufLen, size_t *BufCap, FILE *FilePtr, int Flag);

//+-------------------------------------------------------------------------------------------------------------+
//| Reads the contents of an open file descriptor into the provided buffer until an EOF is detected or until    |
//| an error that is not EINTR is detected, updating the number of bytes read, and allocating more memory       |
//| for the buffer as needed.                                                                                   |
//+-------------------------------------------------------------------------------------------------------------+
//| DOCUMENTATION                                                                                               |
//+-------------------------------------------------------------------------------------------------------------+
//| Refer to src/readall.c for complete documentation.                                                          |
//+-------------------------------------------------------------------------------------------------------------+
int BifrostReadAll(char **Buffer, size_t *Buflen, size_t *BufCap, int FileNo, int Flag);

//+-------------------------------------------------------------------------------------------------------------+
//| Writes the contents of the provided buffer into the open file / stream until completion or until an error   |
//| that is not EINTR is detected.                                                                              |
//+-------------------------------------------------------------------------------------------------------------+
//| DOCUMENTATION                                                                                               |
//+-------------------------------------------------------------------------------------------------------------+
//| Refer to src/writeall.c for complete documentation.                                                         |
//+-------------------------------------------------------------------------------------------------------------+
int BifrostFwriteAll(const char *Buffer, size_t BufLen, FILE *FilePtr, int Flag);

//+-------------------------------------------------------------------------------------------------------------+
//| Writes the contents of the provided buffer into the open file / stream until completion or until an error   |
//| that is not EINTR is detected, escaping every control character encountered.                                |
//+-------------------------------------------------------------------------------------------------------------+
//| DOCUMENTATION                                                                                               |
//+-------------------------------------------------------------------------------------------------------------+
//| Refer to src/writeall.c for complete documentation.                                                         |
//+-------------------------------------------------------------------------------------------------------------+
int BifrostFwriteAllEscaped(const char *Buffer, size_t BufLen, FILE *FilePtr, int Flag);

//+-------------------------------------------------------------------------------------------------------------+
//| Writes the contents of the provided buffer into the open file / stream until completion or until an error   |
//| that is not EINTR is detected.                                                                              |
//+-------------------------------------------------------------------------------------------------------------+
//| DOCUMENTATION                                                                                               |
//+-------------------------------------------------------------------------------------------------------------+
//| Refer to src/writeall.c for complete documentation.                                                         |
//+-------------------------------------------------------------------------------------------------------------+
int BifrostWriteAll(const char *Buffer, size_t BufLen, int FileNo, int Flag);

//+-------------------------------------------------------------------------------------------------------------+
//| Creates a new directory in the specified path without following encountered symbolic links.                 |
//+-------------------------------------------------------------------------------------------------------------+
//| DOCUMENTATION                                                                                               |
//+-------------------------------------------------------------------------------------------------------------+
//| Refer to src/createdir.c for complete documentation.                                                        |
//+-------------------------------------------------------------------------------------------------------------+
int BifrostCreateDir(const char *PathBuf, size_t PathLen, unsigned int Mode, int Flag);

//+-------------------------------------------------------------------------------------------------------------+
//| (Re)allocates more memory for the specified buffer, handling integer overflows and updating the buffer      |
//| capacity on successful (re)allocations.                                                                     |
//+-------------------------------------------------------------------------------------------------------------+
//| DOCUMENTATION                                                                                               |
//+-------------------------------------------------------------------------------------------------------------+
//| Refer to src/realloc.c for complete documentation.                                                          |
//+-------------------------------------------------------------------------------------------------------------+
int BifrostRealloc(void **Buffer, size_t *BufCap, size_t BufElemSize, size_t NewCap, int Flag);

//+-------------------------------------------------------------------------------------------------------------+
//| Parses and converts a string into an unsigned integer within the specified range.                           |
//+-------------------------------------------------------------------------------------------------------------+
//| DOCUMENTATION                                                                                               |
//+-------------------------------------------------------------------------------------------------------------+
//| Refer to src/parseint.c for complete documentation.                                                         |
//+-------------------------------------------------------------------------------------------------------------+
int BifrostParseUInt(const char *InpPtr, uintmax_t *OutPtr, uintmax_t TypeMin, uintmax_t TypeMax, int Base);

//+-------------------------------------------------------------------------------------------------------------+
//| Parses and converts a string into a signed integer within the specified range.                              |
//+-------------------------------------------------------------------------------------------------------------+
//| DOCUMENTATION                                                                                               |
//+-------------------------------------------------------------------------------------------------------------+
//| Refer to src/parseint.c for complete documentation.                                                         |
//+-------------------------------------------------------------------------------------------------------------+
int BifrostParseSInt(const char *InpPtr, intmax_t *OutPtr, intmax_t TypeMin, intmax_t TypeMax, int Base);

//+-------------------------------------------------------------------------------------------------------------+
//| Normalize a file path, eliminating parent directory components (..), current directory components (.),      |
//| multiple path seperators...                                                                                 |
//+-------------------------------------------------------------------------------------------------------------+
//| DOCUMENTATION                                                                                               |
//+-------------------------------------------------------------------------------------------------------------+
//| Refer to src/normalizepath.c for complete documentation.                                                    |
//+-------------------------------------------------------------------------------------------------------------+
int BifrostNormalizePath(const char *PathBuf, size_t PathLen, char **RetBuf, size_t *RetLen, size_t *RetCap);

//+-------------------------------------------------------------------------------------------------------------+
//| BIFROST_H.                                                                                                  |
//+-------------------------------------------------------------------------------------------------------------+
#endif
