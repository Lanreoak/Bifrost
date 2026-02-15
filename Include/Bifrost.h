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

//+=============================================================================================================+
//| INCLUDE GUARD.                                                                                              |
//+=============================================================================================================+
#if !defined(BIFROST_VERSION)

#include <inttypes.h>
#include <stdio.h>

//+=============================================================================================================+
//| Version information.                                                                                        |
//+=============================================================================================================+
#define BIFROST_VERSION "4.0.0"
#define BIFROST_VERSION_MAJOR (4)
#define BIFROST_VERSION_MINOR (0)
#define BIFROST_VERSION_PATCH (0)

//+=============================================================================================================+
//| Enable compile time format-string checks for printf like functions.                                         |
//+=============================================================================================================+
#if defined(__MINGW_PRINTF_FORMAT)
	#define BIFROST_PRINT_ATTR__(FmtInd__, VarInd__) __attribute__((format (__MINGW_PRINTF_FORMAT, FmtInd__, VarInd__)))
#else
	#define BIFROST_PRINT_ATTR__(FmtInd__, VarInd__) __attribute__((format (printf, FmtInd__, VarInd__)))
#endif

//+=============================================================================================================+
//| Miscellaneous constants.                                                                                    |
//+=============================================================================================================+
#if !defined(BIFROST_BUFSIZE)
	//+=====================================================================================================+
	//| Default size for stack buffer allocations.                                                          |
	//+=====================================================================================================+
	#define BIFROST_BUFSIZE (4096)

	//+=====================================================================================================+
	//| Filepath component seperator.                                                                       |
	//+=====================================================================================================+
	#if defined(_WIN32)
		#define BIFROST_PATHSEP ('\\')
	#else
		#define BIFROST_PATHSEP ('/')
	#endif
#endif

//+=============================================================================================================+
//| Pipe IO constants.                                                                                          |
//+=============================================================================================================+
#if !defined(BIFROST_PIPE_RDEND)
	//+=====================================================================================================+
	//| The read end of the pipe.                                                                           |
	//+=====================================================================================================+
	#define BIFROST_PIPE_RDEND (0)

	//+=====================================================================================================+
	//| The write end of the pipe.                                                                          |
	//+=====================================================================================================+
	#define BIFROST_PIPE_WREND (1)
#endif

//+=============================================================================================================+
//| IO constants.                                                                                               |
//+=============================================================================================================+
#if !defined(BIFROST_IO_SIZEHINT)
	//+=====================================================================================================+
	//| Estimate the size of the provided file before reading from it.                                      |
	//+=====================================================================================================+
	#define BIFROST_IO_SIZEHINT (1 << 0)

	//+=====================================================================================================+
	//| Disable buffering for the provided file before reading / writing from / into it.                    |
	//+=====================================================================================================+
	#define BIFROST_IO_NOBUFFER (1 << 1)

	//+=====================================================================================================+
	//| Perform an explicit flush to disk after writing into the provided file.                             |
	//+=====================================================================================================+
	#define BIFROST_IO_SYNCDATA (1 << 2)
#endif

//+=============================================================================================================+
//| Alloc constants.                                                                                            |
//+=============================================================================================================+
#if !defined(BIFROST_MEM_ERASE)
	//+=====================================================================================================+
	//| Memset the allocated memory range to 0.                                                             |
	//+=====================================================================================================+
	#define BIFROST_MEM_ERASE (1 << 0)
#endif

//+=============================================================================================================+
//| Path constants.                                                                                             |
//+=============================================================================================================+
#if !defined(BIFROST_PATH_CREATE)
	//+=====================================================================================================+
	//| Create missing parent directories before creating the specified file / directory.                   |
	//+=====================================================================================================+
	#define BIFROST_PATH_CREATE (1 << 0)

	//+=====================================================================================================+
	//| Follow symbolic links encountered while resolving the specified filepath.                           |
	//+=====================================================================================================+
	#define BIFROST_PATH_FOLLOW (1 << 1)
#endif

//+=============================================================================================================+
//| Calculates and returns the number of elements in the specified array.                                       |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Array__ is the array to return the size of.                                                               |
//+=============================================================================================================+
//| PRECONDITIONS                                                                                               |
//+=============================================================================================================+
//| * Array__ must be an argument without side effects.                                                         |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This macro will return a size_t containing the number of elements in the specified array.                   |
//+=============================================================================================================+
#define BIFROST_ARRLEN(Array__) (sizeof(Array__) / sizeof(Array__[0]))

//+=============================================================================================================+
//| Compares and returns the lesser of the two integers.                                                        |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * A__ and B__ are the integers to compare.                                                                  |
//+=============================================================================================================+
//| PRECONDITIONS                                                                                               |
//+=============================================================================================================+
//| * Neither A__ nor B__ must contain arguments with side effects.                                             |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This macro will return the lesser of the two input integers.                                                |
//+=============================================================================================================+
#define BIFROST_MIN(A__, B__) (((A__) < (B__)) ? (A__) : (B__))

//+=============================================================================================================+
//| Compares and returns the larger of the two integers.                                                        |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * A__ and B__ are the integers to compare.                                                                  |
//+=============================================================================================================+
//| PRECONDITIONS                                                                                               |
//+=============================================================================================================+
//| * Neither A__ nor B__ must contain arguments with side effects.                                             |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This macro will return the larger of the two input integers.                                                |
//+=============================================================================================================+
#define BIFROST_MAX(A__, B__) (((A__) > (B__)) ? (A__) : (B__))

//+=============================================================================================================+
//| Readonly C string slice / chunk.                                                                            |
//+=============================================================================================================+
struct BifrostSlice {
	//+=====================================================================================================+
	//| The string.                                                                                         |
	//+=====================================================================================================+
	const char *Ptr;

	//+=====================================================================================================+
	//| The total number of bytes stored in the string.                                                     |
	//+=====================================================================================================+
	size_t Len;
};

//+=============================================================================================================+
//| Modifiable C string slice / chunk.                                                                          |
//+=============================================================================================================+
struct BifrostMutSlice {
	//+=====================================================================================================+
	//| The string.                                                                                         |
	//+=====================================================================================================+
	char *Ptr;

	//+=====================================================================================================+
	//| The total number of bytes stored in the string.                                                     |
	//+=====================================================================================================+
	size_t Len;
};

//+=============================================================================================================+
//| Writable / modifiable, dynamic C string.                                                                    |
//+=============================================================================================================+
struct BifrostString {
	//+=====================================================================================================+
	//| The string.                                                                                         |
	//+=====================================================================================================+
	char *Ptr;

	//+=====================================================================================================+
	//| The total number of bytes stored in the string.                                                     |
	//+=====================================================================================================+
	size_t Len;

	//+=====================================================================================================+
	//| The total amount of memory allocated for the string.                                                |
	//+=====================================================================================================+
	size_t Cap;
};

//+=============================================================================================================+
//| The properties / results of a BifrostExec child process.                                                    |
//+=============================================================================================================+
struct BifrostProcess {
	//+=====================================================================================================+
	//| The standard output of the child process.                                                           |
	//+=====================================================================================================+
	struct BifrostString *StdOut;

	//+=====================================================================================================+
	//| The standard error of the child process.                                                            |
	//+=====================================================================================================+
	struct BifrostString *StdErr;

	//+=====================================================================================================+
	//| The exit code of the child process.                                                                 |
	//+=====================================================================================================+
	int RetVal;

	//+=====================================================================================================+
	//| The maximum amount of bytes to read from the output and error streams of the child process.         |
	//+=====================================================================================================+
	unsigned int Length;
};

//+=============================================================================================================+
//| Frees / deallocates the memory referred to by Ptr.                                                          |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Ptr is the pointer to the memory to deallocate.                                                           |
//| * Cap is the total amount of allocated memory.                                                              |
//| * Offset is the size of the type of the objects in *Ptr.                                                    |
//| * Flag                                                                                                      |
//|   BIFROST_MEM_ERASE                                                                                         |
//|   Memset the memory range referred to by Ptr to 0 before deallocating it.                                   |
//+=============================================================================================================+
//| PRECONDITIONS                                                                                               |
//+=============================================================================================================+
//| * Ptr must be a non-NULL pointer. Additionally, Cap must be the total amount of memory allocated to Ptr.    |
//| * Cap, (Cap * Offset) must be < than PTRDIFF_MAX.                                                           |
//| * Per the requirements of free(3), Ptr must have been allocated by a previous call to malloc(3).            |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function has no return value.                                                                          |
//+=============================================================================================================+
void BifrostFree(void *Ptr, size_t Cap, size_t Offset, int Flag);

//+=============================================================================================================+
//| Allocates memory to *Ptr, handles integer overflows in allocation logic and updates *Cap on success         |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Ptr is the pointer to the pointer of the memory to allocate.                                              |
//| * Cap is the pointer to the integer to store the amount of allocated memory.                                |
//| * Offset is the size of the type of the objects in *Ptr.                                                    |
//| * NewCap is the number of objects that *Ptr should be able to contain on success.                           |
//| * Flag                                                                                                      |
//|   BIFROST_MEM_ERASE                                                                                         |
//|   Memset the newly allocated memory range to 0.                                                             |
//+=============================================================================================================+
//| PRECONDITIONS                                                                                               |
//+=============================================================================================================+
//| * Ptr, Cap must be non-NULL pointers. Additionally *Ptr must be a NULL pointer.                             |
//| * NewCap, Offset must be > 0.                                                                               |
//| * Per the requirements of malloc(3), NewCap, (NewCap * Offset) must be < than PTRDIFF_MAX.                  |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and if an error is detected, this function will return a negative   |
//| number that corresponds to the detected error.                                                              |
//+=============================================================================================================+
int BifrostMalloc(void **Ptr, size_t *Cap, size_t Offset, size_t NewCap, int Flag);

//+=============================================================================================================+
//| Securely fills the memory referred to by Ptr with Byte.                                                     |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Ptr is the pointer to the memory to fill.                                                                 |
//| * Byte is the value to fill Ptr with.                                                                       |
//| * Len is the range / amount of memory to fill with Byte.                                                    |
//+=============================================================================================================+
//| PRECONDITIONS                                                                                               |
//+=============================================================================================================+
//| * Ptr must be a non-NULL pointer.                                                                           |
//| * Len must be a size within the memory range referred to by Ptr.                                            |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function has no return value.                                                                          |
//+=============================================================================================================+
void BifrostMemSet(void *Ptr, unsigned char Byte, size_t Len);

//+=============================================================================================================+
//| (Re)allocates memory to *Ptr, handles integer overflows in allocation logic and updates *Cap on success     |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Ptr is the pointer to the pointer of the memory to (re)allocate.                                          |
//| * Cap is the pointer to the integer containing the amount of memory currently allocated to *Ptr.            |
//| * Offset is the size of the type of the objects in *Ptr.                                                    |
//| * NewCap is the number of objects that *Ptr should be able to contain on success.                           |
//| * Flag                                                                                                      |
//|   BIFROST_MEM_ERASE                                                                                         |
//|   Memset the newly allocated memory range to 0.                                                             |
//+=============================================================================================================+
//| PRECONDITIONS                                                                                               |
//+=============================================================================================================+
//| * Ptr, Cap must be non-NULL pointers.                                                                       |
//| * NewCap, Offset must be > 0.                                                                               |
//| * Per the requirements of realloc(3), NewCap, (NewCap * Offset) must be < than PTRDIFF_MAX.                 |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and if an error is detected, this function will return a negative   |
//| number that corresponds to the detected error.                                                              |
//+=============================================================================================================+
int BifrostRealloc(void **Ptr, size_t *Cap, size_t Offset, size_t NewCap, int Flag);

//+=============================================================================================================+
//| Creates a new directory in the specified path. Note that by default, this function does not follow any      |
//| symbolic links encountered while resolving the filepath.                                                    |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Path is the BifrostSlice containing the filepath of the directory to create.                              |
//| * Mode is the file permission bit to set when creating the directory.                                       |
//| * Flag                                                                                                      |
//|   BIFROST_PATH_CREATE                                                                                       |
//|   Create all the missing parent directories before creating the specified directory.                        |
//|                                                                                                             |
//|   BIFROST_PATH_FOLLOW                                                                                       |
//|   Follow symbolic links encountered while resolving the filepath to the specified directory.                |
//+=============================================================================================================+
//| PRECONDITIONS                                                                                               |
//+=============================================================================================================+
//| * Path.Ptr must be a non-empty, (optionally) NUL terminated string and Path.Len must be the exact lenth     |
//|   of that string, excluding the terminating NUL byte.                                                       |
//| * Per the requirements of BifrostMalloc(), (Path.Len + 1) must be < (PTRDIFF_MAX - 1).                      |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and if an error is detected, this function will return a negative   |
//| number that corresponds to the detected error.                                                              |
//+=============================================================================================================+
int BifrostCreateDir(struct BifrostSlice Path, unsigned int Mode, int Flag);

//+=============================================================================================================+
//| Maps the provided Windows error code to the equivalent errno value.                                         |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * ErrNum is the error code to translate.                                                                    |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return an errno value.                                                                   |
//+=============================================================================================================+
int BifrostMapError(unsigned int ErrNum);

//+=============================================================================================================+
//| Executes Command as a child process, waits for it to finish and collects the results of its standard        |
//| output stream, standard error stream and exit code. Note that this function will NUL terminate              |
//| Process->StdOut->Ptr and Process->StdErr->Ptr, if the leading structure (StdOut, StdErr) is non-NULL        |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Process is the pointer to the BifrostProcess structure containing the execution context of the child      |
//|   process. Process->StdOut and Process->StdErr can be passed as NULL if the contents of the standard        |
//|   output and standard error of the child process are not needed.                                            |
//| * Command is the program to run / execute in the child process.                                             |
//| * StdInp is the pointer to the BifrostSlice structure containing the arguments to pass to the standard      |
//|   input of the child process. This parameter can be NULL if interaction with the standard input stream      |
//|   is not needed.                                                                                            |
//+=============================================================================================================+
//| PRECONDITIONS                                                                                               |
//+=============================================================================================================+
//| * Process, Command must be non-NULL pointers.                                                               |
//| * Per the requirements of BifrostRealloc(), (Process->Length + 1) must be < (PTRDIFF_MAX - 1).              |
//| * Command must be a non-empty, NUL terminated string.                                                       |
//| * If StdInp is non-NULL, StdInp->Ptr must refer to a non-empty, (optionally) NUL terminated string and      |
//|   StdInp must be the length of that string, excluding the terminating NUL byte.                             |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and if an error is detected, this function will return a negative   |
//| number that corresponds to the detected error.                                                              |
//+=============================================================================================================+
int BifrostExec(struct BifrostProcess *Process, const char *Command, struct BifrostSlice *StdInp);

//+=============================================================================================================+
//| Executes Command as a child process, waits for it to finish then collects and compares the results of its   |
//| standard streams and exit code with the provided values. Note that Process->{ StdOut, StdErr }->Len is      |
//| reset to 0 before executing the child process.                                                              |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Process is the pointer to the BifrostProcess structure containing the execution context of the child      |
//|   process.                                                                                                  |
//| * Command is the program to run / execute in the child process.                                             |
//| * InpPtr is the string containing the arguments to pass to the standard input of the child process. This    |
//|   parameter can be NULL if interaction with the standard input stream is not needed.                        |
//| * ExpOut is the result expected from the standard output stream of the child process.                       |
//| * ExpErr is the result expected from the standard error stream of the child process.                        |
//| * ExpRet is the exit code expected from the child process.                                                  |
//+=============================================================================================================+
//| PRECONDITIONS                                                                                               |
//+=============================================================================================================+
//| * Process, Process->StdOut, Process->StdErr, Command, ExpOut, ExpErr must be non-NULL pointers.             |
//| * If InpPtr is non-NULL, it must refer to a non-empty, NUL terminated string.                               |
//| * Command must be a non-empty, NUL terminated string.                                                       |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will print a message to the standard error stream and will return 0 on success or -1 on       |
//| test condition failures.                                                                                    |
//+=============================================================================================================+
int BifrostExecTest(struct BifrostProcess *Process, const char *Command, const char *InpPtr, const char *ExpOut, const char *ExpErr, int ExpRet);

//+=============================================================================================================+
//| Parses and converts the provided string into an (un)signed integer within the specified range. Note that    |
//| unlike the strto family of functions, this function will error when provided with a string that starts or   |
//| ends with whitespace.                                                                                       |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * InpPtr is the string containing the digits to parse.                                                      |
//| * OutPtr is a pointer to the integer to store the parsed digits into.                                       |
//| * TypeMin is the minimum valid value that the intended integer type in OutPtr can / should contain.         |
//| * TypeMax is the maximum valid value that the intended integer type in OutPtr can / should contain.         |
//| * Base is the base / radix to parse the contained digits in.                                                |
//+=============================================================================================================+
//| PRECONDITIONS                                                                                               |
//+=============================================================================================================+
//| * InpPtr must be a non-NULL pointer to a non-empty, NUL terminated string.                                  |
//| * OutPtr must be a non-NULL pointer to an integer of type intmax_t or uintmax_t.                            |
//| * TypeMin must be < TypeMax.                                                                                |
//| * Per the requirements of the strto family of functions, Base must either be a value between 2 and 36       |
//|   inclusive, or the special value 0.                                                                        |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and if an error is detected, this function will return a negative   |
//| number that corresponds to the detected error.                                                              |
//+=============================================================================================================+
int BifrostParseInt(const char *InpPtr, void *OutPtr, intmax_t TypeMin, uintmax_t TypeMax, int Base);

//+=============================================================================================================+
//| Normalizes a filepath, eliminating parent directory components (..), current directory components (.),      |
//| and multiple path seperators, while being aware of filepath prefixes and their conventions.                 |
//| Note that String->Len is set to 0 before storing data in String->Ptr, and that String->Ptr is NUL           |
//| terminated by this function.                                                                                |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Path is the BifrostSlice structure containing the filepath to normalize.                                  |
//| * Prefix is the pointer to the integer to store the path prefix length into. This parameter should be       |
//|   NULL if the prefix information is not needed.                                                             |
//| * String is the BifrostString structure to store the normalized filepath into.                              |
//+=============================================================================================================+
//| PRECONDITIONS                                                                                               |
//+=============================================================================================================+
//| * String must be a non-NULL pointer.                                                                        |
//| * Path.Ptr must be a non-empty, (optionally) NUL terminated string, and Path.Len must be the exact length   |
//|   of that string, excluding the terminating NUL byte.                                                       |
//| * Per the requirements of BifrostRealloc(), (Path.Len + 1) must be < (PTRDIFF_MAX - 1).                     |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and if an error is detected, this function will return a negative   |
//| number that corresponds to the detected error.                                                              |
//+=============================================================================================================+
int BifrostNormPath(struct BifrostSlice Path, size_t *Prefix, struct BifrostString *String);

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
int BifrostFread(struct BifrostString *String, size_t Len, FILE *File, int Flag);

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
int BifrostRead(struct BifrostString *String, size_t Len, int File, int Flag);

//+=============================================================================================================+
//| Appends the specified string to the BifrostString structure, (re)allocating String->Ptr and updating        |
//| String->Len and String->Cap as required.                                                                    |
//| Note that this function adds a NUL terminating byte to String->Ptr.                                         |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * String is the pointer to the BifrostString structure to append the provided string to.                    |
//| * Format is the printf style format string to use for parsing the variadic arguments.                       |
//+=============================================================================================================+
//| PRECONDITIONS                                                                                               |
//+=============================================================================================================+
//| * String, Format must be non-NULL pointers. Additionally, Format must contain a valid printf format         |
//|   string.                                                                                                   |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and if an error is detected, this function will return a negative   |
//| number that corresponds to the detected error.                                                              |
//+=============================================================================================================+
int BifrostStringConcat(struct BifrostString *String, const char *Format, ...) BIFROST_PRINT_ATTR__(2, 3);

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
//| * Slice.Ptr must be a non-empty, (optionally) NUL terminated string and Slice.Len must be the exact lenth   |
//|   of that string, excluding the terminating NUL byte.                                                       |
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
int BifrostFwrite(struct BifrostSlice Slice, FILE *File, int Flag);

//+=============================================================================================================+
//| Writes the contents of the provided buffer into the open file descriptor until Len bytes have been          |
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
//| * Slice.Ptr must be a non-empty, (optionally) NUL terminated string and Slice.Len must be the exact lenth   |
//|   of that string, excluding the terminating NUL byte.                                                       |
//| * Slice.Len must be < SSIZE_MAX.                                                                            |
//| * File must refer to a file / stream already opened for writing.                                            |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and if an error is detected, this function will return a negative   |
//| number that corresponds to the detected error.                                                              |
//+=============================================================================================================+
int BifrostWrite(struct BifrostSlice Slice, int File, int Flag);

//+=============================================================================================================+
//| INCLUDE GUARD.                                                                                              |
//+=============================================================================================================+
#endif
