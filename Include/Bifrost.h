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

#include <stdint.h>
#include <stdio.h>
#include <unistd.h>

//+=============================================================================================================+
//| Release information. YYYYMMDD.                                                                              |
//+=============================================================================================================+
#define BIFROST_VERSION (20260601L)

//+=============================================================================================================+
//| Compiler attribute for format-string type checking.                                                         |
//+=============================================================================================================+
#if defined(__MINGW_PRINTF_FORMAT)
	#define BIFROST_PRINTATTR__(FmtInd__, VarInd__) __attribute__((format(__MINGW_PRINTF_FORMAT, FmtInd__, VarInd__)))
#else
	#define BIFROST_PRINTATTR__(FmtInd__, VarInd__) __attribute__((format(printf, FmtInd__, VarInd__)))
#endif

//+=============================================================================================================+
//| Default buffer size.                                                                                        |
//+=============================================================================================================+
#define BIFROST_BUFSIZE (8 * 1024)

//+=============================================================================================================+
//| Filepath component seperator.                                                                               |
//+=============================================================================================================+
#if defined(_WIN32)
	#define BIFROST_PATHSEP ('\\')
#else
	#define BIFROST_PATHSEP ('/')
#endif

//+=============================================================================================================+
//| IO flags.                                                                                                   |
//+=============================================================================================================+
enum {
	//+=====================================================================================================+
	//| Estimate the size of the specified file before reading from it.                                     |
	//+=====================================================================================================+
	BIFROST_IO_SIZEHINT = (1 << 0),

	//+=====================================================================================================+
	//| Perform an explicit fflush(3) and setvbuf(3) with _IONBF on the specified file before reading (or   |
	//| writing) from it.                                                                                   |
	//+=====================================================================================================+
	BIFROST_IO_NOBUFFER = (1 << 1),

	//+=====================================================================================================+
	//| Perform an explicit fsync(2) on the specified file after writing into it.                           |
	//+=====================================================================================================+
	BIFROST_IO_SYNCDATA = (1 << 2),

	//+=====================================================================================================+
	//| Perform an explicit fflush(3) on the specified file after writing into it.                          |
	//+=====================================================================================================+
	BIFROST_IO_FLUSHBUF = (1 << 3),

	//+=====================================================================================================+
	//| Escape every control character encountered while writing into the specified file.                   |
	//+=====================================================================================================+
	BIFROST_IO_DBGPRINT = (1 << 4),
};

//+=============================================================================================================+
//| Mem flags.                                                                                                  |
//+=============================================================================================================+
enum {
	//+=====================================================================================================+
	//| Zero the specified memory range before (de)allocating it.                                           |
	//+=====================================================================================================+
	BIFROST_MEM_ZEROED = (1 << 0),

	//+=====================================================================================================+
	//| (Re)allocate memory using realloc(3) instead of malloc(3).                                          |
	//+=====================================================================================================+
	BIFROST_MEM_RALLOC = (1 << 1),
};

//+=============================================================================================================+
//| Path flags.                                                                                                 |
//+=============================================================================================================+
enum {
	//+=====================================================================================================+
	//| Create all the missing parent directories before creating the specified file / directory.           |
	//+=====================================================================================================+
	BIFROST_PATH_CREATEALL = (1 << 0),

	//+=====================================================================================================+
	//| Delete all the contents of the specified directory.                                                 |
	//+=====================================================================================================+
	BIFROST_PATH_REMOVEALL = (1 << 1),
};

//+=============================================================================================================+
//| Dynamically allocated memory.                                                                               |
//+=============================================================================================================+
struct BifrostHeap {
	//+=====================================================================================================+
	//| The memory.                                                                                         |
	//+=====================================================================================================+
	char *Ptr;

	//+=====================================================================================================+
	//| The number of bytes stored in Ptr.                                                                  |
	//+=====================================================================================================+
	size_t Len;

	//+=====================================================================================================+
	//| The amount of memory allocated to Ptr.                                                              |
	//+=====================================================================================================+
	size_t Cap;
};

//+=============================================================================================================+
//| String slice.                                                                                               |
//+=============================================================================================================+
struct BifrostSlice {
	//+=====================================================================================================+
	//| The string.                                                                                         |
	//+=====================================================================================================+
	char *Ptr;

	//+=====================================================================================================+
	//| The number of bytes stored in Ptr.                                                                  |
	//+=====================================================================================================+
	size_t Len;
};

//+=============================================================================================================+
//| Creates a new directory in the specified path.                                                              |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Path is the filepath of the directory to create.                                                          |
//| * Mode is the file permission bit to set when creating the directory.                                       |
//| * Flag                                                                                                      |
//|   BIFROST_PATH_CREATEALL                                                                                    |
//|   Create all the missing parent directories before creating the specified directory.                        |
//+=============================================================================================================+
//| FOREWARNING                                                                                                 |
//+=============================================================================================================+
//| * Heap, Path must be passed in as non-NULL pointers.                                                        |
//| * Path must be a non-empty, NUL terminated string.                                                          |
//| * Heap->Len must be 0 or < Heap->Cap. Additionally, Heap->Ptr is (re)allocated by this function and must    |
//|   be freed by the caller.                                                                                   |
//| * If BIFROST_PATH_CREATEALL is set in Flag:                                                                 |
//|   - Mode is used as the file permission bit for all missing parent directories.                             |
//| * The specified permissions bits in Mode are masked with the umask of the calling process by mkdir(2).      |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and on errors, this function will return a negative number that     |
//| corresponds to the detected error.                                                                          |
//+=============================================================================================================+
//| IMPLEMENTATION                                                                                              |
//+=============================================================================================================+
//| Refer to ../Source/Create.c.                                                                                |
//+=============================================================================================================+
int BifrostCreateDir(struct BifrostHeap *Heap, const char *Path, unsigned int Mode, int Flag);

//+=============================================================================================================+
//| Creates all the missing parent directories in the specified path.                                           |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Path is the input filepath.                                                                               |
//| * Mode is the file permission bit to set when creating the missing directories.                             |
//+=============================================================================================================+
//| FOREWARNING                                                                                                 |
//+=============================================================================================================+
//| * Heap, Path must be passed in as non-NULL pointers.                                                        |
//| * Path must be a non-empty, NUL terminated string.                                                          |
//| * Heap->Len must be 0 or < Heap->Cap. Additionally, Heap->Ptr is (re)allocated by this function and must    |
//|   be freed by the caller.                                                                                   |
//| * The basename of the filepath is not created by this function.                                             |
//| * The specified permissions bits in Mode are masked with the umask of the calling process by mkdir(2).      |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and on errors, this function will return a negative number that     |
//| corresponds to the detected error.                                                                          |
//+=============================================================================================================+
//| IMPLEMENTATION                                                                                              |
//+=============================================================================================================+
//| Refer to ../Source/Create.c.                                                                                |
//+=============================================================================================================+
int BifrostCreateDirName(struct BifrostHeap *Heap, const char *Path, unsigned int Mode);

//+=============================================================================================================+
//| Maps the specified Windows error code to the equivalent errno value.                                        |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * ErrNum is the error code to translate.                                                                    |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return the translated errno value.                                                       |
//+=============================================================================================================+
//| IMPLEMENTATION                                                                                              |
//+=============================================================================================================+
//| Refer to ../Source/Error.c.                                                                                 |
//+=============================================================================================================+
int BifrostMapError(unsigned int ErrNum);

//+=============================================================================================================+
//| Appends the formatted output string to Heap.                                                                |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Heap is the BifrostHeap structure to append the formatted string to.                                      |
//| * Fmt is the printf style format string to use for parsing the variadic arguments.                          |
//+=============================================================================================================+
//| FOREWARNING                                                                                                 |
//+=============================================================================================================+
//| * Heap, Fmt must be passed in as non-NULL pointers.                                                         |
//| * Fmt must contain a valid printf style format string.                                                      |
//| * Heap->Len must be 0 or < Heap->Cap. Additionally, Heap->Ptr is (re)allocated by this function and must    |
//|   be freed by the caller.                                                                                   |
//| * On success, this function adds a terminating NUL byte to Heap->Ptr[Heap->Len].                            |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and on errors, this function will return a negative number that     |
//| corresponds to the detected error.                                                                          |
//+=============================================================================================================+
//| IMPLEMENTATION                                                                                              |
//+=============================================================================================================+
//| Refer to ../Source/Heap.c.                                                                                  |
//+=============================================================================================================+
int BifrostHeapAppend(struct BifrostHeap *Heap, const char *Fmt, ...) BIFROST_PRINTATTR__(2, 3);

//+=============================================================================================================+
//| Overwrites Heap with the formatted output string and writes the contents of Heap->Ptr into File, until      |
//| Heap->Len bytes have been written, or an error that is not EINTR is detected.                               |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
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
//| * Fmt is the printf style format string to use for parsing the variadic arguments.                          |
//+=============================================================================================================+
//| FOREWARNING                                                                                                 |
//+=============================================================================================================+
//| * Heap, File, Fmt must be passed in as non-NULL pointers.                                                   |
//| * Fmt must contain a valid printf style format string.                                                      |
//| * Heap->Len must be 0 or < Heap->Cap. Additionally, Heap->Ptr is (re)allocated by this function and must    |
//|   be freed by the caller.                                                                                   |
//| * File must refer to a FILE already opened for writing.                                                     |
//| * The file cursor is not positioned at the start of File before writing into it.                            |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and on errors, this function will return a negative number that     |
//| corresponds to the detected error.                                                                          |
//+=============================================================================================================+
//| IMPLEMENTATION                                                                                              |
//+=============================================================================================================+
//| Refer to ../Source/Heap.c.                                                                                  |
//+=============================================================================================================+
int BifrostHeapFwrite(struct BifrostHeap *Heap, FILE *File, int Flag, const char *Fmt, ...) BIFROST_PRINTATTR__(4, 5);

//+=============================================================================================================+
//| Overwrites Heap with the formatted output string and writes the contents of Heap->Ptr into File, until      |
//| Heap->Len bytes have been written, or an error that is not EINTR is detected.                               |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * File is the file descriptor of the file to write into.                                                    |
//| * Flag                                                                                                      |
//|   BIFROST_IO_SYNCDATA                                                                                       |
//|   Perform an explicit fsync(2) on the specified file descriptor after writing into it.                      |
//|                                                                                                             |
//|   BIFROST_IO_DBGPRINT                                                                                       |
//|   Escape every control character encountered while writing into the specified File.                         |
//| * Fmt is the printf style format string to use for parsing the variadic arguments.                          |
//+=============================================================================================================+
//| FOREWARNING                                                                                                 |
//+=============================================================================================================+
//| * Heap, Fmt must be passed in as non-NULL pointers.                                                         |
//| * Fmt must contain a valid printf style format string.                                                      |
//| * Heap->Len must be 0 or < Heap->Cap. Additionally, Heap->Ptr is (re)allocated by this function and must    |
//|   be freed by the caller.                                                                                   |
//| * File must refer to a file already opened for writing.                                                     |
//| * The file cursor is not positioned at the start of File before writing into it.                            |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and on errors, this function will return a negative number that     |
//| corresponds to the detected error.                                                                          |
//+=============================================================================================================+
//| IMPLEMENTATION                                                                                              |
//+=============================================================================================================+
//| Refer to ../Source/Heap.c.                                                                                  |
//+=============================================================================================================+
int BifrostHeapWrite(struct BifrostHeap *Heap, int File, int Flag, const char *Fmt, ...) BIFROST_PRINTATTR__(4, 5);

//+=============================================================================================================+
//| Returns a suitably aligned pointer within the specified memory range.                                       |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Ptr is the pointer to the allocated memory.                                                               |
//| * Align is the required alignment.                                                                          |
//+=============================================================================================================+
//| FOREWARNING                                                                                                 |
//+=============================================================================================================+
//| * Ptr must be passed in as a non-NULL pointer.                                                              |
//| * Align must be > 0 and < UINTPTR_MAX.                                                                      |
//| * Ptr must have been allocated with enough memory to contain the required object.                           |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return a suitably aligned pointer on success, and on errors, this function will return   |
//| NULL.                                                                                                       |
//+=============================================================================================================+
//| IMPLEMENTATION                                                                                              |
//+=============================================================================================================+
//| Refer to ../Source/Memory.c.                                                                                |
//+=============================================================================================================+
void *BifrostAlignPtr(void *Ptr, size_t Align);

//+=============================================================================================================+
//| (Re)allocates *Ptr, handles integer overflows in allocation logic and updates *Cap on success.              |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Ptr is the memory to (re)allocate.                                                                        |
//| * Cap is the integer to store the amount of allocated memory into.                                          |
//| * Offset is the size of the type of the objects in *Ptr.                                                    |
//| * NewCap is the number of objects that *Ptr should be able to contain on success.                           |
//| * Flag                                                                                                      |
//|   BIFROST_MEM_ZEROED                                                                                        |
//|   Fill the newly allocated memory range with zeroes.                                                        |
//|                                                                                                             |
//|   BIFROST_MEM_RALLOC                                                                                        |
//|   (Re)allocate *Ptr using realloc(3) instead of malloc(3).                                                  |
//+=============================================================================================================+
//| FOREWARNING                                                                                                 |
//+=============================================================================================================+
//| * If BIFROST_MEM_RALLOC is set in Flag:                                                                     |
//|   - Ptr, Cap must be passed in as non-NULL pointers.                                                        |
//|   - *Cap must be < NewCap.                                                                                  |
//|   Else:                                                                                                     |
//|   - Ptr must be passed in as a non-NULL pointer, and *Ptr must be a NULL pointer.                           |
//|   - Cap can be optionally NULL, if the amount of allocated memory is not needed.                            |
//| * NewCap, Offset, (NewCap * Offset) must be > 0 and < PTRDIFF_MAX.                                          |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and on errors, this function will return a negative number that     |
//| corresponds to the detected error.                                                                          |
//+=============================================================================================================+
//| IMPLEMENTATION                                                                                              |
//+=============================================================================================================+
//| Refer to ../Source/Memory.c.                                                                                |
//+=============================================================================================================+
int BifrostMemAlloc(void **Ptr, size_t *Cap, size_t Offset, size_t NewCap, int Flag);

//+=============================================================================================================+
//| Deallocates Ptr.                                                                                            |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Ptr is the memory to deallocate.                                                                          |
//| * Cap is the total amount of memory already allocated to Ptr.                                               |
//| * Offset is the size of the type of the objects in *Ptr.                                                    |
//| * Flag                                                                                                      |
//|   BIFROST_MEM_ZEROED                                                                                        |
//|   Fill the allocated memory range with zeroes before deallocating it.                                       |
//+=============================================================================================================+
//| FOREWARNING                                                                                                 |
//+=============================================================================================================+
//| * If Ptr is a non-NULL pointer:                                                                             |
//|   - It must have been allocated by BifrostMemAlloc() or a function in the malloc(3) family.                 |
//|   - Cap must refer to the total amount of memory allocated to Ptr.                                          |
//| * Offset must be > 0 and < PTRDIFF_MAX.                                                                     |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function has no return value.                                                                          |
//+=============================================================================================================+
//| IMPLEMENTATION                                                                                              |
//+=============================================================================================================+
//| Refer to ../Source/Memory.c.                                                                                |
//+=============================================================================================================+
void BifrostMemFree(void *Ptr, size_t Cap, size_t Offset, int Flag);

//+=============================================================================================================+
//| Normalizes a filepath, eliminating parent directory components (..), current directory components (.),      |
//| and multiple path seperators, while being aware of filepath prefixes and their conventions.                 |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Heap is the BifrostHeap structure to store the normalized filepath into.                                  |
//| * Path is the filepath to normalize.                                                                        |
//+=============================================================================================================+
//| FOREWARNING                                                                                                 |
//+=============================================================================================================+
//| * Heap, Path must be passed in as non-NULL pointers.                                                        |
//| * Path must be a non-empty, NUL terminated string.                                                          |
//| * Heap->Len must be 0 or < Heap->Cap. Additionally, Heap->Ptr is (re)allocated by this function and must    |
//|   be freed by the caller.                                                                                   |
//| * On success, this function adds a terminating NUL byte to Heap->Ptr[Heap->Len].                            |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return the length of the filepath prefix on success, and on errors, this function will   |
//| return a negative number that corresponds to the detected error.                                            |
//+=============================================================================================================+
//| IMPLEMENTATION                                                                                              |
//+=============================================================================================================+
//| Refer to ../Source/Normalize.c.                                                                             |
//+=============================================================================================================+
ssize_t BifrostNormalize(struct BifrostHeap *Heap, const char *Path);

//+=============================================================================================================+
//| Parses and converts Inp into an (un)signed integer within the specified range.                              |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Inp is the string containing the digits to parse.                                                         |
//| * Out is the integer to store the parsed digits into.                                                       |
//| * Min is the minimum valid value that *Out can contain.                                                     |
//| * Max is the maximum valid value that *Out can contain.                                                     |
//| * Base is the base / radix to parse the Inp digits in.                                                      |
//+=============================================================================================================+
//| FOREWARNING                                                                                                 |
//+=============================================================================================================+
//| * Inp, Out must be passed in as non-NULL pointers.                                                          |
//| * Inp must be a non-empty, NUL terminated string without leading or trailing whitespaces.                   |
//| * *Out must be an integer of type intmax_t or uintmax_t.                                                    |
//| * Min must be < Max.                                                                                        |
//| * Base must be a value between 2 and 36 inclusive.                                                          |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and on errors, this function will return a negative number that     |
//| corresponds to the detected error.                                                                          |
//+=============================================================================================================+
//| IMPLEMENTATION                                                                                              |
//+=============================================================================================================+
//| Refer to ../Source/ParseInt.c.                                                                              |
//+=============================================================================================================+
int BifrostParseInt(const char *Inp, void *Out, intmax_t Min, uintmax_t Max, int Base);

//+=============================================================================================================+
//| Executes the specified program as a child process.                                                          |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Argv is the command line of the program to execute.                                                       |
//| * StdInp is the standard input file descriptor of the child process.                                        |
//| * StdErr is the standard error file descriptor of the child process.                                        |
//| * StdOut is the standard output file descriptor of the child process.                                       |
//+=============================================================================================================+
//| FOREWARNING                                                                                                 |
//+=============================================================================================================+
//| * Argv must be passed in as a non-NULL pointer.                                                             |
//| * Argv must be a NULL terminated array containing NUL terminated strings.                                   |
//| * If Std{ Inp, Err, Out } is passed in as NULL:                                                             |
//|   - The specified standard stream will be inherited from the parent process.                                |
//| * The process created by this function should be waited on using BifrostProcWait().                         |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return the PID of the child process on success, and on errors, this function will        |
//| return a negative number that corresponds to the detected error.                                            |
//+=============================================================================================================+
//| IMPLEMENTATION                                                                                              |
//+=============================================================================================================+
//| Refer to ../Source/Proc.c.                                                                                  |
//+=============================================================================================================+
intptr_t BifrostProcInit(char *const Argv[], int *StdInp, int *StdErr, int *StdOut);

//+=============================================================================================================+
//| Waits on a child process spawned by BifrostProcInit().                                                      |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Pid is the child process to wait for.                                                                     |
//+=============================================================================================================+
//| FOREWARNING                                                                                                 |
//+=============================================================================================================+
//| * Pid must be a valid identifier to a process created by BifrostProcInit().                                 |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return the exit code of the child process on success, and on errors, this function       |
//| will return a negative number that corresponds to the detected error.                                       |
//+=============================================================================================================+
//| IMPLEMENTATION                                                                                              |
//+=============================================================================================================+
//| Refer to ../Source/Proc.c.                                                                                  |
//+=============================================================================================================+
int BifrostProcWait(intptr_t Pid);

//+=============================================================================================================+
//| Reads the contents of the specified File into Heap, until either Limit bytes have been read, an EOF has     |
//| been detected, or an error that is not EINTR has been detected.                                             |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Heap is the BifrostHeap structure to store the data read from the file into.                              |
//| * Limit is the maximum number of bytes to read from the file. If this parameter is the special value 0,     |
//|   this function will attempt to read the entire file.                                                       |
//| * File is the FILE stream to read from.                                                                     |
//| * Flag                                                                                                      |
//|   BIFROST_IO_SIZEHINT                                                                                       |
//|   Estimate the size of the specified file and (re)allocate memory accordingly before reading from it.       |
//|                                                                                                             |
//|   BIFROST_IO_NOBUFFER                                                                                       |
//|   Perform an explicit fflush(3) and setvbuf(3) with _IONBF on the specified FILE before reading from it.    |
//+=============================================================================================================+
//| FOREWARNING                                                                                                 |
//+=============================================================================================================+
//| * Heap, File must be passed in as non-NULL pointers.                                                        |
//| * Heap->Len must be 0 or < Heap->Cap. Additionally, Heap->Ptr is (re)allocated by this function and must    |
//|   be freed by the caller.                                                                                   |
//| * File must refer to a FILE already opened for reading.                                                     |
//| * The file cursor is not positioned at the start of File before reading from it.                            |
//| * Heap->Len is not set to 0 by this function before storing data in Heap->Ptr.                              |
//| * On success, this function adds a terminating NUL byte to Heap->Ptr[Heap->Len].                            |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and on errors, this function will return a negative number that     |
//| corresponds to the detected error.                                                                          |
//+=============================================================================================================+
//| IMPLEMENTATION                                                                                              |
//+=============================================================================================================+
//| Refer to ../Source/Read.c.                                                                                  |
//+=============================================================================================================+
int BifrostFread(struct BifrostHeap *Heap, size_t Limit, FILE *File, int Flag);

//+=============================================================================================================+
//| Reads the contents of the specified File into Heap, until either Limit bytes have been read, an EOF has     |
//| been detected, or an error that is not EINTR has been detected.                                             |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Heap is the BifrostHeap structure to store the data read from the file into.                              |
//| * Limit is the maximum number of bytes to read from the file. If this parameter is the special value 0,     |
//|   this function will attempt to read the entire file.                                                       |
//| * File is the file descriptor of the file to read from.                                                     |
//| * Flag                                                                                                      |
//|   BIFROST_IO_SIZEHINT                                                                                       |
//|   Estimate the size of the specified file and (re)allocate memory accordingly before reading from it.       |
//+=============================================================================================================+
//| FOREWARNING                                                                                                 |
//+=============================================================================================================+
//| * Heap must be passed in as a non-NULL pointer.                                                             |
//| * Heap->Len must be 0 or < Heap->Cap. Additionally, Heap->Ptr is (re)allocated by this function and must    |
//|   be freed by the caller.                                                                                   |
//| * File must refer to a File already opened for reading.                                                     |
//| * The file cursor is not positioned at the start of File before reading from it.                            |
//| * Heap->Len is not set to 0 by this function before storing data in Heap->Ptr.                              |
//| * On success, this function adds a terminating NUL byte to Heap->Ptr[Heap->Len].                            |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and on errors, this function will return a negative number that     |
//| corresponds to the detected error.                                                                          |
//+=============================================================================================================+
//| IMPLEMENTATION                                                                                              |
//+=============================================================================================================+
//| Refer to ../Source/Read.c.                                                                                  |
//+=============================================================================================================+
int BifrostRead(struct BifrostHeap *Heap, size_t Limit, int File, int Flag);

//+=============================================================================================================+
//| Deletes the file / directory in the specified path.                                                         |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Path is the filepath of the file / directory to delete.                                                   |
//| * Flag                                                                                                      |
//|   BIFROST_PATH_REMOVEALL                                                                                    |
//|   If Path is a directory, recursively delete all its contents.                                              |
//+=============================================================================================================+
//| FOREWARNING                                                                                                 |
//+=============================================================================================================+
//| * Heap, Path must be passed in as non-NULL pointers.                                                        |
//| * Path must be a non-empty, NUL terminated string.                                                          |
//| * Heap->Len must be 0 or < Heap->Cap. Additionally, Heap->Ptr is (re)allocated by this function and must    |
//|   be freed by the caller.                                                                                   |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and on errors, this function will return a negative number that     |
//| corresponds to the detected error.                                                                          |
//+=============================================================================================================+
//| IMPLEMENTATION                                                                                              |
//+=============================================================================================================+
//| Refer to ../Source/Remove.c.                                                                                |
//+=============================================================================================================+
int BifrostRemove(struct BifrostHeap *Heap, const char *Path, int Flags);

//+=============================================================================================================+
//| Executes the specified program as a child process, waits for it to finish then collects and compares the    |
//| results of its standard streams and exit code with the specified values.                                    |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Argv is the command line of the program to execute.                                                       |
//| * InpPtr is the argument to pass to the standard input of the child process.                                |
//| * ExpErr is the result expected from the standard error stream of the child process.                        |
//| * ExpOut is the result expected from the standard output stream of the child process.                       |
//| * ExpRet is the exit code expected from the child process.                                                  |
//+=============================================================================================================+
//| FOREWARNING                                                                                                 |
//+=============================================================================================================+
//| * Heap, Argv, InpPtr, ExpErr, ExpOut must be passed in as non-NULL pointers.                                |
//| * Argv must be a NULL terminated array containing NUL terminated strings.                                   |
//| * Heap->Len must be 0 or < Heap->Cap. Additionally, Heap->Ptr is (re)allocated by this function and must    |
//|   be freed by the caller.                                                                                   |
//| * Test results are printed to the standard error stream of the calling process.                             |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function has no return value.                                                                          |
//+=============================================================================================================+
//| IMPLEMENTATION                                                                                              |
//+=============================================================================================================+
//| Refer to ../Source/TestBin.c.                                                                               |
//+=============================================================================================================+
void BifrostTestBin(struct BifrostHeap *Heap, char *const Argv[], const char *InpPtr, const char *ExpErr, const char *ExpOut, int ExpRet);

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
//| IMPLEMENTATION                                                                                              |
//+=============================================================================================================+
//| Refer to ../Source/Write.c.                                                                                 |
//+=============================================================================================================+
int BifrostFwrite(const char *Ptr, size_t Len, FILE *File, int Flag);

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
//| IMPLEMENTATION                                                                                              |
//+=============================================================================================================+
//| Refer to ../Source/Write.c.                                                                                 |
//+=============================================================================================================+
int BifrostWrite(const char *Ptr, size_t Len, int File, int Flag);

//+=============================================================================================================+
//| INCLUDE GUARD.                                                                                              |
//+=============================================================================================================+
#endif
