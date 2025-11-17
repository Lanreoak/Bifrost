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

//+-------------------------------------------------------------------------------------------------------------+
//| libbifrost version information.                                                                             |
//+-------------------------------------------------------------------------------------------------------------+
#define BIFROST_VERSION "2.0.0"
#define BIFROST_VERSION_MAJOR 2
#define BIFROST_VERSION_MINOR 0
#define BIFROST_VERSION_PATCH 0

//+-------------------------------------------------------------------------------------------------------------+
//| CONSTANTS.                                                                                                  |
//+-------------------------------------------------------------------------------------------------------------+
//| Initial buffer size to default to if file size estimation fails.                                            |
//+-------------------------------------------------------------------------------------------------------------+
#define BIFROST_IO_DEFAULT_SIZE 4096

//+-------------------------------------------------------------------------------------------------------------+
//| FLAGS.                                                                                                      |
//+-------------------------------------------------------------------------------------------------------------+
//| IO operations flag to estimate the size of a provided file before performing initial memory allocation.     |
//+-------------------------------------------------------------------------------------------------------------+
#define BIFROST_IO_SIZEHINT 0x100

//+-------------------------------------------------------------------------------------------------------------+
//| IO operations flag to disable file / stream buffering before reading / writing.                             |
//+-------------------------------------------------------------------------------------------------------------+
#define BIFROST_IO_NOBUFFER 0x200

//+-------------------------------------------------------------------------------------------------------------+
//| Macro for retrieving the size in bits of a specified type.                                                  |
//+--------------+----------------------------------------------------------------------------------------------+
//|  PARAMETERS  |                                                                                              |
//+--------------+----------------------------------------------------------------------------------------------+
//| > Type__ is the type to return the number of bits of.                                                       |
//+--------------+----------------------------------------------------------------------------------------------+
//|  INVARIANTS  |                                                                                              |
//+--------------+----------------------------------------------------------------------------------------------+
//| > Type__ must be a valid C type.                                                                            |
//+--------------+----------------------------------------------------------------------------------------------+
//| RETURN VALUE |                                                                                              |
//+--------------+----------------------------------------------------------------------------------------------+
//| This macro will return a size_t containing the size of the type in bits.                                    |
//+-------------------------------------------------------------------------------------------------------------+
#define BIFROST_TYPE_BITS(Type__) (sizeof(Type__) * CHAR_BIT)

//+-------------------------------------------------------------------------------------------------------------+
//| (Re)allocates more memory for the specified buffer.                                                         |
//+--------------+----------------------------------------------------------------------------------------------+
//|  PARAMETERS  |                                                                                              |
//+--------------+----------------------------------------------------------------------------------------------+
//| > Buffer__ is a pointer to the user provided buffer to (re)allocate.                                        |
//| > BufCap__ is the total amount of memory currently allocated to Buffer__.                                   |
//| > NewCap__ is the amount of memory to (re)allocate to Buffer__.                                             |
//+--------------+----------------------------------------------------------------------------------------------+
//|  INVARIANTS  |                                                                                              |
//+--------------+----------------------------------------------------------------------------------------------+
//| > BufCap__ must be < NewCap__.                                                                              |
//+--------------+----------------------------------------------------------------------------------------------+
//| RETURN VALUE |                                                                                              |
//+--------------+----------------------------------------------------------------------------------------------+
//| On detected errors, errno is set to indicate the detected error and should be checked accordingly.          |
//+-------------------------------------------------------------------------------------------------------------+
#define BIFROST_EXPAND_BUFFER(Buffer__, BufCap__, NewCap__) do {						\
	if (NewCap__ <= BufCap__) {										\
		errno = EINVAL;											\
	}													\
	else if ((NewCap__ * sizeof(*Buffer__)) <= BufCap__) {							\
		errno = ERANGE;											\
	}													\
	else {													\
		void *TmpBuf__ = realloc(Buffer__, NewCap__ * sizeof(*Buffer__));				\
														\
		if (TmpBuf__ != NULL) {										\
			Buffer__ = TmpBuf__;									\
			BufCap__ = NewCap__;									\
		}												\
	}													\
} while (0)

//+-------------------------------------------------------------------------------------------------------------+
//| Parses and converts a string into an integer of the defined unsigned type.                                  |
//+--------------+----------------------------------------------------------------------------------------------+
//|  PARAMETERS  |                                                                                              |
//+--------------+----------------------------------------------------------------------------------------------+
//| > Type__ is the type of the Result__ parameter.                                                             |
//| > Buffer__ is the string containing the digits to parse.                                                    |
//| > Result__ is the variable to store the parsed integer into.                                                |
//| > Base__ is the base to parse the contained digits in.                                                      |
//+--------------+----------------------------------------------------------------------------------------------+
//|  INVARIANTS  |                                                                                              |
//+--------------+----------------------------------------------------------------------------------------------+
//| > Type__ must denote an unsigned integer that is the exact type of Result__.                                |
//| > Base__ must be a value between 2 and 36 inclusive.                                                        |
//+--------------+----------------------------------------------------------------------------------------------+
//| RETURN VALUE |                                                                                              |
//+--------------+----------------------------------------------------------------------------------------------+
//| On detected errors, errno is set to indicate the detected error and should be checked accordingly.          |
//+-------------------------------------------------------------------------------------------------------------+
#define BIFROST_PARSE_UNSIGNED_INT(Type__, Buffer__, Result__, Base__) do { 					\
	if (Buffer__[0] == ' ' || Base__ > 36 || Base__ < 2) {							\
		errno = EINVAL;											\
	}													\
	else {													\
		char *TmpStr__ = NULL;										\
														\
		errno = 0;											\
		uintmax_t TmpInt__ = strtoumax(Buffer__, &TmpStr__, Base__);					\
														\
		if (errno == 0) {										\
			if (TmpStr__ != NULL && TmpStr__[0] != '\0') {						\
				errno = EINVAL;									\
			}											\
			else if (TmpInt__ >= ((uintmax_t)1 << (uintmax_t)BIFROST_TYPE_BITS(Type__))) {		\
				errno = ERANGE;									\
			}											\
			else {											\
				Result__ = (Type__)TmpInt__;							\
			}											\
		}												\
	}													\
} while (0)

//+-------------------------------------------------------------------------------------------------------------+
//| Parses and converts a string into an integer of the defined signed type.                                    |
//+--------------+----------------------------------------------------------------------------------------------+
//|  PARAMETERS  |                                                                                              |
//+--------------+----------------------------------------------------------------------------------------------+
//| > Type__ is the type of the Result__ parameter.                                                             |
//| > Buffer__ is the string containing the digits to parse.                                                    |
//| > Result__ is the variable to store the parsed integer into.                                                |
//| > Base__ is the base to parse the contained digits in.                                                      |
//+--------------+----------------------------------------------------------------------------------------------+
//|  INVARIANTS  |                                                                                              |
//+--------------+----------------------------------------------------------------------------------------------+
//| > Type__ must denote a signed integer that is the exact type of Result__.                                   |
//| > Base__ must be a value between 2 and 36 inclusive.                                                        |
//+--------------+----------------------------------------------------------------------------------------------+
//| RETURN VALUE |                                                                                              |
//+--------------+----------------------------------------------------------------------------------------------+
//| On detected errors, errno is set to indicate the detected error and should be checked accordingly.          |
//+-------------------------------------------------------------------------------------------------------------+
#define BIFROST_PARSE_SIGNED_INT(Type__, Buffer__, Result__, Base__) do { 					\
	if (Buffer__[0] == ' ' || Base__ > 36 || Base__ < 2) {							\
		errno = EINVAL;											\
	}													\
	else {													\
		char *TmpStr__ = NULL;										\
														\
		errno = 0;											\
		intmax_t TmpInt__ = strtoimax(Buffer__, &TmpStr__, Base__);					\
														\
		if (errno == 0) {										\
			if (TmpStr__ != NULL && TmpStr__[0] != '\0') {						\
				errno = EINVAL;									\
			}											\
			else if (TmpInt__ < -((intmax_t)1 << (intmax_t)(BIFROST_TYPE_BITS(Type__) - 1))) {	\
				errno = ERANGE;									\
			}											\
			else if (TmpInt__ >= ((intmax_t)1 << (intmax_t)(BIFROST_TYPE_BITS(Type__) - 1))) {	\
				errno = ERANGE;									\
			}											\
			else {											\
				Result__ = (Type__)TmpInt__;							\
			}											\
		}												\
	}													\
} while (0)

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
//+---------------+---------------------------------------------------------------------------------------------+
//| DOCUMENTATION |                                                                                             |
//+---------------+---------------------------------------------------------------------------------------------+
//| Refer to src/runcommand.c for complete documentation.                                                       |
//+-------------------------------------------------------------------------------------------------------------+
int BifrostRunCommand(struct BifrostString *StdOut, struct BifrostString *StdErr, int *ExitCode, const char *Command, const char *InpStr);

//+-------------------------------------------------------------------------------------------------------------+
//| Executes the provided command as a child process, waits for it to finish then captures and compares the     |
//| contents of its standard streams and exit code with the provided values.                                    |
//+---------------+---------------------------------------------------------------------------------------------+
//| DOCUMENTATION |                                                                                             |
//+---------------+---------------------------------------------------------------------------------------------+
//| Refer to src/runtest.c for complete documentation.                                                          |
//+-------------------------------------------------------------------------------------------------------------+
int BifrostRunTest(struct BifrostString *StdOut, struct BifrostString *StdErr, int *ExitCode, const char *Command, const char *InpStr, const char *OutStr, const char *ErrStr, int RetVal);

//+-------------------------------------------------------------------------------------------------------------+
//| Reads the contents of an open file / stream into the provided buffer until an EOF is detected or until      |
//| an error that is not EINTR is detected, updating the number of bytes read, and allocating more memory       |
//| for the buffer as needed.                                                                                   |
//+---------------+---------------------------------------------------------------------------------------------+
//| DOCUMENTATION |                                                                                             |
//+---------------+---------------------------------------------------------------------------------------------+
//| Refer to src/readall.c for complete documentation.                                                          |
//+-------------------------------------------------------------------------------------------------------------+
int BifrostFreadAll(char **Buffer, size_t *BufLen, size_t *BufCap, FILE *FilePtr, int Flag);

//+-------------------------------------------------------------------------------------------------------------+
//| Reads the contents of an open file descriptor into the provided buffer until an EOF is detected or until    |
//| an error that is not EINTR is detected, updating the number of bytes read, and allocating more memory       |
//| for the buffer as needed.                                                                                   |
//+---------------+---------------------------------------------------------------------------------------------+
//| DOCUMENTATION |                                                                                             |
//+---------------+---------------------------------------------------------------------------------------------+
//| Refer to src/readall.c for complete documentation.                                                          |
//+-------------------------------------------------------------------------------------------------------------+
int BifrostReadAll(char **Buffer, size_t *Buflen, size_t *BufCap, int FileNo, int Flag);

//+-------------------------------------------------------------------------------------------------------------+
//| Writes the contents of the provided buffer into the open file / stream until completion or until an error   |
//| that is not EINTR is detected.                                                                              |
//+---------------+---------------------------------------------------------------------------------------------+
//| DOCUMENTATION |                                                                                             |
//+---------------+---------------------------------------------------------------------------------------------+
//| Refer to src/writeall.c for complete documentation.                                                         |
//+-------------------------------------------------------------------------------------------------------------+
int BifrostFwriteAll(const char *Buffer, size_t BufLen, FILE *FilePtr, int Flag);

//+-------------------------------------------------------------------------------------------------------------+
//| Writes the contents of the provided buffer into the open file / stream until completion or until an error   |
//| that is not EINTR is detected, escaping every control character encountered.                                |
//+---------------+---------------------------------------------------------------------------------------------+
//| DOCUMENTATION |                                                                                             |
//+---------------+---------------------------------------------------------------------------------------------+
//| Refer to src/writeall.c for complete documentation.                                                         |
//+-------------------------------------------------------------------------------------------------------------+
int BifrostFwriteAllEscaped(const char *Buffer, size_t BufLen, FILE *FilePtr, int Flag);

//+-------------------------------------------------------------------------------------------------------------+
//| Writes the contents of the provided buffer into the open file / stream until completion or until an error   |
//| that is not EINTR is detected.                                                                              |
//+---------------+---------------------------------------------------------------------------------------------+
//| DOCUMENTATION |                                                                                             |
//+---------------+---------------------------------------------------------------------------------------------+
//| Refer to src/writeall.c for complete documentation.                                                         |
//+-------------------------------------------------------------------------------------------------------------+
int BifrostWriteAll(const char *Buffer, size_t BufLen, int FileNo, int Flag);

//+-------------------------------------------------------------------------------------------------------------+
//| BIFROST_H.                                                                                                  |
//+-------------------------------------------------------------------------------------------------------------+
#endif
