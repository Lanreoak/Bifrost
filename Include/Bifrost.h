//+=============================================================================================================+
//| Copyright (C) 2025-2026 Kolade Ayomide                                                                      |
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
//| `https://www.gnu.org/licenses'.                                                                             |
//+=============================================================================================================+

//+=============================================================================================================+
//| INCLUDE GUARD.                                                                                              |
//+=============================================================================================================+
#if !defined (BIFROST_VERSION)

#include <stdio.h>
#include <unistd.h>

//+=============================================================================================================+
//| Release information. YYYYMMDD.                                                                              |
//+=============================================================================================================+
#define BIFROST_VERSION (20261208L)

//+=============================================================================================================+
//| Compiler attribute for format-string type checking.                                                         |
//+=============================================================================================================+
#define BIFROST_PRINTATTR__(FmtInd__, VarInd__) __attribute__((format(printf, FmtInd__, VarInd__)))

//+=============================================================================================================+
//| Default buffer size.                                                                                        |
//+=============================================================================================================+
#define BIFROST_BUFSIZE (8192)

//+=============================================================================================================+
//| Filepath component seperator.                                                                               |
//+=============================================================================================================+
#define BIFROST_PATHSEP "/"

//+=============================================================================================================+
//| Flags for IO functions.                                                                                     |
//+=============================================================================================================+
#if 1
	//+=====================================================================================================+
	//| Estimate the size of the specified file before reading from it.                                     |
	//+=====================================================================================================+
	#define BIFROST_IO_SIZEHINT (1U << 0)

	//+=====================================================================================================+
	//| Perform an explicit fsync(2) on the specified file after writing into it.                           |
	//+=====================================================================================================+
	#define BIFROST_IO_SYNCDATA (1U << 1)

	//+=====================================================================================================+
	//| Escape every control character encountered while writing into the specified file.                   |
	//+=====================================================================================================+
	#define BIFROST_IO_DBGPRINT (1U << 2)

	//+=====================================================================================================+
	//| Preserve the contents of the provided BifrostHeap structure.                                        |
	//+=====================================================================================================+
	#define BIFROST_IO_PROTHEAP (1U << 3)

	//+=====================================================================================================+
	//| Return on the first newline character encountered.                                                  |
	//+=====================================================================================================+
	#define BIFROST_IO_READLINE (1U << 4)
#endif

//+=============================================================================================================+
//| Flags for alloc functions.                                                                                  |
//+=============================================================================================================+
#if 1
	//+=====================================================================================================+
	//| Zero the specified memory range before (de)allocating it.                                           |
	//+=====================================================================================================+
	#define BIFROST_MEM_ZEROED (1U << 0)

	//+=====================================================================================================+
	//| (Re)allocate memory using realloc(3) instead of malloc(3).                                          |
	//+=====================================================================================================+
	#define BIFROST_MEM_RALLOC (1U << 1)
#endif

//+=============================================================================================================+
//| Flags for path functions.                                                                                   |
//+=============================================================================================================+
#if 1
	//+=====================================================================================================+
	//| Create the specified directory and all its missing dirname components.                              |
	//+=====================================================================================================+
	#define BIFROST_PATH_CREATEALL (1U << 0)

	//+=====================================================================================================+
	//| Delete the specified directory and all its contents.                                                |
	//+=====================================================================================================+
	#define BIFROST_PATH_DELETEALL (1U << 1)
#endif

//+=============================================================================================================+
//| Standard IO stream creation flags.                                                                          |
//+=============================================================================================================+
#if 1
	//+=====================================================================================================+
	//| Create and redirect the specified standard stream to an anonymous non-blocking pipe.                |
	//+=====================================================================================================+
	#define BIFROST_STDIO_ASPIPE (1U << 0)

	//+=====================================================================================================+
	//| Inherit the specified standard stream from the parent process.                                      |
	//+=====================================================================================================+
	#define BIFROST_STDIO_PARENT (1U << 1)

	//+=====================================================================================================+
	//| Redirect the specified standard stream to the user provided file descriptor.                        |
	//+=====================================================================================================+
	#define BIFROST_STDIO_USERFD (1U << 2)
#endif

//+=============================================================================================================+
//| Directory entries.                                                                                          |
//+=============================================================================================================+
struct BifrostDirent {
	//+=====================================================================================================+
	//| Inode number.                                                                                       |
	//+=====================================================================================================+
	unsigned long long int d_ino;

	//+=====================================================================================================+
	//| Unused.                                                                                             |
	//+=====================================================================================================+
	long long int d_off;

	//+=====================================================================================================+
	//| The size of this structure.                                                                         |
	//+=====================================================================================================+
	unsigned short int d_reclen;

	//+=====================================================================================================+
	//| Filetype.                                                                                           |
	//+=====================================================================================================+
	unsigned char d_type;

	//+=====================================================================================================+
	//| Null terminated filetype.                                                                           |
	//+=====================================================================================================+
	char d_name[];
};

//+=============================================================================================================+
//| Dynamically allocated memory.                                                                               |
//+=============================================================================================================+
struct BifrostHeap {
	//+=====================================================================================================+
	//| The allocated memory.                                                                               |
	//+=====================================================================================================+
	char *Ptr;

	//+=====================================================================================================+
	//| The amount of bytes stored in Ptr.                                                                  |
	//+=====================================================================================================+
	size_t Len;

	//+=====================================================================================================+
	//| The amount of bytes Ptr can store.                                                                  |
	//+=====================================================================================================+
	size_t Cap;
};

//+=============================================================================================================+
//| String slice.                                                                                               |
//+=============================================================================================================+
struct BifrostSlice {
	//+=====================================================================================================+
	//| The string slice.                                                                                   |
	//+=====================================================================================================+
	char *Ptr;

	//+=====================================================================================================+
	//| The amount of bytes stored in Ptr.                                                                  |
	//+=====================================================================================================+
	size_t Len;
};

//+=============================================================================================================+
//| Standard IO stream.                                                                                         |
//+=============================================================================================================+
struct BifrostStdio {
	//+=====================================================================================================+
	//| The file descriptor of the standard stream.                                                         |
	//+=====================================================================================================+
	int File;

	//+=====================================================================================================+
	//| The method of creation of the standard stream.                                                      |
	//+=====================================================================================================+
	unsigned int Flag;
};

//+=============================================================================================================+
//| String token.                                                                                               |
//+=============================================================================================================+
struct BifrostToken {
	//+=====================================================================================================+
	//| The string slice.                                                                                   |
	//+=====================================================================================================+
	char *Ptr;

	//+=====================================================================================================+
	//| The amount of bytes stored in Ptr.                                                                  |
	//+=====================================================================================================+
	size_t Len;

	//+=====================================================================================================+
	//| The index of the last found delimiter.                                                              |
	//+=====================================================================================================+
	size_t Ind;
};

//+=============================================================================================================+
//| Computes and returns an aligned length that can hold Cap elements of the specified TypeSize.                |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| - Cap:                                                                                                      |
//|   The amount of objects / elements required. Cap, (Cap * TypeSize) must be > 0 and < PTRDIFF_MAX.           |
//|                                                                                                             |
//| - TypeSize:                                                                                                 |
//|   The size of the type of the required object, i.e., sizeof(T). TypeSize must be > 0 and < PTRDIFF_MAX.     |
//|                                                                                                             |
//| - Align:                                                                                                    |
//|   The alignment of the required object, i.e., alignof(T). Align must be > 0 and < PTRDIFF_MAX.              |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return the computed length. Invalid function parameters are not handled by this          |
//| function.                                                                                                   |
//+=============================================================================================================+
//| IMPLEMENTATION                                                                                              |
//+=============================================================================================================+
//| Refer to ../Source/Memory.c.                                                                                |
//+=============================================================================================================+
size_t BifrostAlignLen(size_t Cap, size_t TypeSize, size_t Align);

//+=============================================================================================================+
//| Returns a suitably aligned pointer within the specified memory range.                                       |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| - Ptr:                                                                                                      |
//|   The pointer to the allocated memory. Ptr must be passed in as a non-NULL pointer to a memory range        |
//|   allocated using the result of BifrostAlignLen().                                                          |
//|                                                                                                             |
//| - Align:                                                                                                    |
//|   The alignment of the required object, i.e., alignof(T). Align must be > 0 and < PTRDIFF_MAX.              |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return the aligned pointer. Invalid function parameters are not handled by this          |
//| function.                                                                                                   |
//+=============================================================================================================+
//| IMPLEMENTATION                                                                                              |
//+=============================================================================================================+
//| Refer to ../Source/Memory.c.                                                                                |
//+=============================================================================================================+
void *BifrostAlignPtr(void *Ptr, size_t Align);

//+=============================================================================================================+
//| Appends the formatted output string to Heap.                                                                |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| - Heap:                                                                                                     |
//|   The memory to append the formatted string into. Heap must be passed in as a non-NULL pointer, Heap->Cap   |
//|   must be 0 or < PTRDIFF_MAX and Heap->Len must be 0 or < Heap->Cap. Additionally, Heap->Ptr is             |
//|   (re)allocated by this function and must be freed by the caller. Heap is NUL terminated on success.        |
//|                                                                                                             |
//| - Format:                                                                                                   |
//|   The printf style format string for parsing the variadic arguments. Format must be passed in a non-NULL    |
//|   pointer to a non-empty, NUL terminated string.                                                            |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and on errors, this function will return a negative number that     |
//| corresponds to the detected error, i.e., -errno.                                                            |
//+=============================================================================================================+
//| IMPLEMENTATION                                                                                              |
//+=============================================================================================================+
//| Refer to ../Source/Memory.c.                                                                                |
//+=============================================================================================================+
int BifrostHeapAppend(struct BifrostHeap *Heap, const char *Format, ...) BIFROST_PRINTATTR__(2, 3);

//+=============================================================================================================+
//| Overwrites (or appends) the formatted output string into Heap, and writes the contents of Heap into the     |
//| specified File, until Heap->Len bytes have been written, or an error that is not EINTR is detected.         |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| - Heap:                                                                                                     |
//|   The memory to store the formatted string. Heap must be passed in as a non-NULL pointer, Heap->Cap         |
//|   must be 0 or < PTRDIFF_MAX and Heap->Len must be 0 or < Heap->Cap. Additionally, Heap->Ptr is             |
//|   (re)allocated by this function and must be freed by the caller. Heap is NUL terminated on success.        |
//|                                                                                                             |
//| - File:                                                                                                     |
//|   The file descriptor of the file to write into. File must refer to a file already opened for writing.      |
//|   The file cursor is not positioned at the start of the file before writing.                                |
//|                                                                                                             |
//| - Flag:                                                                                                     |
//|   BIFROST_IO_SYNCDATA                                                                                       |
//|   Perform an explicit fsync(2) on the specified file descriptor after writing into it.                      |
//|                                                                                                             |
//|   BIFROST_IO_DBGPRINT                                                                                       |
//|   Escape every control character encountered while writing into the specified File.                         |
//|                                                                                                             |
//|   BIFROST_IO_PROTHEAP                                                                                       |
//|   Do not reset Heap->Len to 0 before writing data into Heap->Ptr. Heap is overwritten with the contents     |
//|   of the formatted output string if this flag is not set.                                                   |
//|                                                                                                             |
//| - Format:                                                                                                   |
//|   The printf style format string for parsing the variadic arguments. Format must be passed in a non-NULL    |
//|   pointer to a non-empty, NUL terminated string.                                                            |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and on errors, this function will return a negative number that     |
//| corresponds to the detected error, i.e., -errno.                                                            |
//+=============================================================================================================+
//| IMPLEMENTATION                                                                                              |
//+=============================================================================================================+
//| Refer to ../Source/Memory.c.                                                                                |
//+=============================================================================================================+
int BifrostHeapWrite(struct BifrostHeap *Heap, int File, unsigned int Flag, const char *Format, ...) BIFROST_PRINTATTR__(4, 5);

//+=============================================================================================================+
//| (Re)allocates Ptr, handles overflows and updates Cap on success.                                            |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| - Ptr:                                                                                                      |
//|   The memory to (re)allocate. Ptr must be passed in as a non-NULL pointer. Ptr[0] must be a NULL pointer    |
//|   if the BIFROST_MEM_RALLOC flag is not set.                                                                |
//|                                                                                                             |
//| - Cap:                                                                                                      |
//|   The amount of memory currently allocated to Ptr. Cap must be passed in as a non-NULL pointer if the       |
//|   BIFROST_MEM_RALLOC flag is set.                                                                           |
//|                                                                                                             |
//| - TypeSize:                                                                                                 |
//|   The size of the type of the objects in Ptr, i.e., sizeof(Ptr[0][0]).                                      |
//|                                                                                                             |
//| - NewCap:                                                                                                   |
//|   The amount of memory to allocate to Ptr. NewCap must be > Cap[0] if the BIFROST_MEM_RALLOC flag is set.   |
//|                                                                                                             |
//| - Flag:                                                                                                     |
//|   BIFROST_MEM_ZEROED                                                                                        |
//|   Fill the newly allocated memory range with zeroes.                                                        |
//|                                                                                                             |
//|   BIFROST_MEM_RALLOC                                                                                        |
//|   (Re)allocate memory for Ptr using realloc(3) instead of malloc(3).                                        |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and on errors, this function will return a negative number that     |
//| corresponds to the detected error, i.e., -errno.                                                            |
//+=============================================================================================================+
//| IMPLEMENTATION                                                                                              |
//+=============================================================================================================+
//| Refer to ../Source/Memory.c.                                                                                |
//+=============================================================================================================+
int BifrostAlloc(void *Ptr, size_t *Cap, size_t TypeSize, size_t NewCap, unsigned int Flag);

//+=============================================================================================================+
//| Deallocates Ptr.                                                                                            |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| - Ptr:                                                                                                      |
//|   The memory to deallocate. Ptr must be passed in as a NULL pointer or a pointer to memory allocated        |
//|   using BifrostAlloc() or a function in the malloc(3) family.                                               |
//|                                                                                                             |
//| - Cap:                                                                                                      |
//|   The amount of memory currently allocated to Ptr.                                                          |
//|                                                                                                             |
//| - TypeSize:                                                                                                 |
//|   The size of the type of the objects in Ptr, i.e., sizeof(Ptr[0]).                                         |
//|                                                                                                             |
//| - Flag:                                                                                                     |
//|   BIFROST_MEM_ZEROED                                                                                        |
//|   Fill the memory range (Ptr[0]..Ptr[Cap - 1]) with zeroes before deallocating Ptr.                         |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function has no return value. Invalid function parameters are not handled by this function.            |
//+=============================================================================================================+
//| IMPLEMENTATION                                                                                              |
//+=============================================================================================================+
//| Refer to ../Source/Memory.c.                                                                                |
//+=============================================================================================================+
void BifrostFree(void *Ptr, size_t Cap, size_t TypeSize, unsigned int Flag);

//+=============================================================================================================+
//| Parses and converts the provides string into an (un)signed integer within the specified range.              |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| - Inp:                                                                                                      |
//|   The string containing the digits to parse. Inp must be passed in as a non-NULL pointer to a non-empty,    |
//|   NUL terminated string, without leading or trailing whitespaces.                                           |
//|                                                                                                             |
//| - Out:                                                                                                      |
//|   The integer to store the parsed digits into. Out must be passed in as a non-NULL pointer to an integer    |
//|   of type long long int or unsigned long long int.                                                          |
//|                                                                                                             |
//| - Min:                                                                                                      |
//|   The minimum valid value that Out[0] can contain.                                                          |
//|                                                                                                             |
//| - Max:                                                                                                      |
//|   The maximum valid value that Out[0] can contain.                                                          |
//|                                                                                                             |
//| - Base:                                                                                                     |
//|   The base / radix to parse the input digits as. Base must be a value between 2 and 36 inclusive.           |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and on errors, this function will return a negative number that     |
//| corresponds to the detected error, i.e., -errno.                                                            |
//+=============================================================================================================+
//| IMPLEMENTATION                                                                                              |
//+=============================================================================================================+
//| Refer to ../Source/ParseInt.c.                                                                              |
//+=============================================================================================================+
int BifrostParseInt(const char *Inp, void *Out, long long int Min, unsigned long long int Max, int Base);

//+=============================================================================================================+
//| Flattens and returns the basename of the provided filepath without accessing the filesystem.                |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| - Heap:                                                                                                     |
//|   The memory to store the filepath into. Heap must be passed in as a non-NULL pointer and Heap->Cap must    |
//|   be 0 or < PTRDIFF_MAX. Additionally, Heap->Ptr is (re)allocated by this function and must be freed by     |
//|   the caller. Heap is NUL terminated on success.                                                            |
//|                                                                                                             |
//| - Path:                                                                                                     |
//|   The filepath to process. Path must be passed in as a non-NULL pointer to a non-empty, NUL terminated      |
//|   string.                                                                                                   |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and on errors, this function will return a negative number that     |
//| corresponds to the detected error, i.e., -errno.                                                            |
//+=============================================================================================================+
//| IMPLEMENTATION                                                                                              |
//+=============================================================================================================+
//| Refer to ../Source/Path.c.                                                                                  |
//+=============================================================================================================+
int BifrostBasename(struct BifrostHeap *Heap, const char *Path);

//+=============================================================================================================+
//| Closes all open file descriptors and returns the specified error code.                                      |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| - Error:                                                                                                    |
//|   The error code to return from this function.                                                              |
//|                                                                                                             |
//| - Count:                                                                                                    |
//|   The amount of file descriptors passed in VarArg. Count must be the exact amount of variadic arguments     |
//|   passed to this function.                                                                                  |
//|                                                                                                             |
//| - VarArg:                                                                                                   |
//|   The file descriptors to close. VarArg must contain valid open file descriptors, -1 or AT_FDCWD.           |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return whatever value was provided for Error. Invalid function parameters are not        |
//| handled by this function.                                                                                   |
//+=============================================================================================================+
//| IMPLEMENTATION                                                                                              |
//+=============================================================================================================+
//| Refer to ../Source/Path.c.                                                                                  |
//+=============================================================================================================+
int BifrostClose(int Error, int Count, ... /* int */);

//+=============================================================================================================+
//| Creates a new directory in the specified filepath.                                                          |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| - Heap:                                                                                                     |
//|   The memory to use in this function. Heap must be passed in as a non-NULL pointer and Heap->Cap must be    |
//|   0 or < PTRDIFF_MAX. Additionally, Heap->Ptr is (re)allocated by this function and must be freed by the    |
//|   caller.                                                                                                   |
//|                                                                                                             |
//| - Path:                                                                                                     |
//|   The filepath of the directory to create. Path must be passed in as a non-NULL pointer to a non-empty,     |
//|   NUL terminated string.                                                                                    |
//|                                                                                                             |
//| - Mode:                                                                                                     |
//|   The file permission bits to set when creating the directory. Mode is only applied to the last dirname     |
//|   component of Path.                                                                                        |
//|                                                                                                             |
//| - Flag:                                                                                                     |
//|   BIFROST_PATH_CREATEALL                                                                                    |
//|   Create the specified directory and all its missing dirname components.                                    |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and on errors, this function will return a negative number that     |
//| corresponds to the detected error, i.e., -errno.                                                            |
//+=============================================================================================================+
//| IMPLEMENTATION                                                                                              |
//+=============================================================================================================+
//| Refer to ../Source/Path.c.                                                                                  |
//+=============================================================================================================+
int BifrostCreateDir(struct BifrostHeap *Heap, const char *Path, unsigned int Mode, unsigned int Flag);

//+=============================================================================================================+
//| Deletes the specified file / directory.                                                                     |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| - Heap:                                                                                                     |
//|   The memory to use in this function. Heap must be passed in as a non-NULL pointer and Heap->Cap must be    |
//|   0 or < PTRDIFF_MAX. Additionally, Heap->Ptr is (re)allocated by this function and must be freed by the    |
//|   caller.                                                                                                   |
//|                                                                                                             |
//| - Path:                                                                                                     |
//|   The filepath of the file / directory to delete. Path must be passed in as a non-NULL pointer to a         |
//|   non-empty, NUL terminated string.                                                                         |
//|                                                                                                             |
//| - Flag:                                                                                                     |
//|   BIFROST_PATH_DELETEALL                                                                                    |
//|   Delete the specified directory and all its contents (files, sub-directories...).                          |
//+=============================================================================================================+
//| This function will return 0 on success, and on errors, this function will return a negative number that     |
//| corresponds to the detected error, i.e., -errno.                                                            |
//+=============================================================================================================+
//| IMPLEMENTATION                                                                                              |
//+=============================================================================================================+
//| Refer to ../Source/Path.c.                                                                                  |
//+=============================================================================================================+
int BifrostDelete(struct BifrostHeap *Heap, const char *Path, unsigned int Flag);

//+=============================================================================================================+
//| Flattens and returns the dirname of the provided filepath without accessing the filesystem.                 |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| - Heap:                                                                                                     |
//|   The memory to store the filepath into. Heap must be passed in as a non-NULL pointer and Heap->Cap must    |
//|   be 0 or < PTRDIFF_MAX. Additionally, Heap->Ptr is (re)allocated by this function and must be freed by     |
//|   the caller. Heap is NUL terminated on success.                                                            |
//|                                                                                                             |
//| - Path:                                                                                                     |
//|   The filepath to process. Path must be passed in as a non-NULL pointer to a non-empty, NUL terminated      |
//|   string.                                                                                                   |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and on errors, this function will return a negative number that     |
//| corresponds to the detected error, i.e., -errno.                                                            |
//+=============================================================================================================+
//| IMPLEMENTATION                                                                                              |
//+=============================================================================================================+
//| Refer to ../Source/Path.c.                                                                                  |
//+=============================================================================================================+
int BifrostDirname(struct BifrostHeap *Heap, const char *Path);

//+=============================================================================================================+
//| Returns the absolute filepath to the current executable.                                                    |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| - Heap:                                                                                                     |
//|   The memory to store the filepath into. Heap must be passed in as a non-NULL pointer and Heap->Cap must    |
//|   be 0 or < PTRDIFF_MAX. Additionally, Heap->Ptr is (re)allocated by this function and must be freed by     |
//|   the caller. Heap is NUL terminated on success.                                                            |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and on errors, this function will return a negative number that     |
//| corresponds to the detected error, i.e., -errno.                                                            |
//+=============================================================================================================+
//| IMPLEMENTATION                                                                                              |
//+=============================================================================================================+
//| Refer to ../Source/Path.c.                                                                                  |
//+=============================================================================================================+
int BifrostExecPath(struct BifrostHeap *Heap);

//+=============================================================================================================+
//| Normalizes a filepath, removing current directory components (.) and multiple path seperators, without      |
//| accessing the filesystem. Note that this function does not perform any resolution or removal of parent      |
//| directory components (..).                                                                                  |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| - Heap:                                                                                                     |
//|   The memory to store the filepath into. Heap must be passed in as a non-NULL pointer and Heap->Cap must    |
//|   be 0 or < PTRDIFF_MAX. Additionally, Heap->Ptr is (re)allocated by this function and must be freed by     |
//|   the caller. Heap is NUL terminated on success.                                                            |
//|                                                                                                             |
//| - Path:                                                                                                     |
//|   The filepath to process. Path must be passed in as a non-NULL pointer to a non-empty, NUL terminated      |
//|   string.                                                                                                   |
//|                                                                                                             |
//| - Prefix:                                                                                                   |
//|   The variable to store the length of the filepath prefix into. Prefix can be passed in as NULL.            |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and on errors, this function will return a negative number that     |
//| corresponds to the detected error, i.e., -errno.                                                            |
//+=============================================================================================================+
//| IMPLEMENTATION                                                                                              |
//+=============================================================================================================+
//| Refer to ../Source/Path.c.                                                                                  |
//+=============================================================================================================+
int BifrostFlatten(struct BifrostHeap *Heap, const char *Path, size_t *Prefix);

//+=============================================================================================================+
//| Returns a string containing the filetype extracted from specified file permission bits.                     |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| - Mode:                                                                                                     |
//|   The file permission bits to extract the filetype from.                                                    |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return a const string containing the filetype of the file. The returned string must      |
//| not be passed to free(3) or any dealloction function.                                                       |
//+=============================================================================================================+
//| IMPLEMENTATION                                                                                              |
//+=============================================================================================================+
//| Refer to ../Source/Path.c.                                                                                  |
//+=============================================================================================================+
const char *BifrostFtype(unsigned int Mode);

//+=============================================================================================================+
//| Reads and returns directory entries from the specified file descriptor.                                     |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| - DirFd:                                                                                                    |
//|   The file descriptor of the directory to read from. DirFd must refer to a valid open file descriptor.      |
//|                                                                                                             |
//| - DirPtr:                                                                                                   |
//|   The memory to store the directory entries into. DirPtr must be passed in as a non-NULL pointer.           |
//|                                                                                                             |
//| - DirLen:                                                                                                   |
//|   The total amount of memory (in bytes) allocated to DirPtr.                                                |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return the amount (in bytes) of directory entries read on success, and on errors, this   |
//| function will return a negative number that corresponds to the detected error, i.e., -errno.                |
//+=============================================================================================================+
//| IMPLEMENTATION                                                                                              |
//+=============================================================================================================+
//| Refer to ../Source/Path.c.                                                                                  |
//+=============================================================================================================+
long long int BifrostGetdents(int DirFd, struct BifrostDirent *DirPtr, size_t DirLen);

//+=============================================================================================================+
//| Returns the filepath that corresponds to the specified file descriptor.                                     |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| - Heap:                                                                                                     |
//|   The memory to store the filepath into. Heap must be passed in as a non-NULL pointer and Heap->Cap must    |
//|   be 0 or < PTRDIFF_MAX. Additionally, Heap->Ptr is (re)allocated by this function and must be freed by     |
//|   the caller. Heap is NUL terminated on success.                                                            |
//|                                                                                                             |
//| - File:                                                                                                     |
//|   The file descriptor to search for. File must refer to a valid open file descriptor.                       |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and on errors, this function will return a negative number that     |
//| corresponds to the detected error, i.e., -errno.                                                            |
//+=============================================================================================================+
//| IMPLEMENTATION                                                                                              |
//+=============================================================================================================+
//| Refer to ../Source/Path.c.                                                                                  |
//+=============================================================================================================+
int BifrostGetPath(struct BifrostHeap *Heap, int File);

//+=============================================================================================================+
//| Opens and returns the file descriptor of the specified file / directory.                                    |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| - Heap:                                                                                                     |
//|   The memory to use in this function. Heap must be passed in as a non-NULL pointer and Heap->Cap must be    |
//|   0 or < PTRDIFF_MAX. Additionally, Heap->Ptr is (re)allocated by this function and must be freed by the    |
//|   caller.                                                                                                   |
//|                                                                                                             |
//| - Path:                                                                                                     |
//|   The filepath of the file / directory to open. Path must be passed in as a non-NULL pointer to a non-      |
//|   empty, NUL terminated string.                                                                             |
//|                                                                                                             |
//| - OpenFlag:                                                                                                 |
//|   The flags to pass to openat(2). OpenFlag is only applied to the last dirname component of Path.           |
//|                                                                                                             |
//| - OpenMode:                                                                                                 |
//|   The file permission bits to pass to openat(2). OpenMode is only applied to the last dirname component     |
//|   of Path.                                                                                                  |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return the open file descriptor on success, and on errors, this function will return a   |
//| negative number that corresponds to the detected error, i.e., -errno.                                       |
//+=============================================================================================================+
//| IMPLEMENTATION                                                                                              |
//+=============================================================================================================+
//| Refer to ../Source/Path.c.                                                                                  |
//+=============================================================================================================+
int BifrostOpen(struct BifrostHeap *Heap, const char *Path, int OpenFlag, int OpenMode);

//+=============================================================================================================+
//| Opens and returns the file descriptor of the specified file / directory relative to DirFd.                  |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| - Heap:                                                                                                     |
//|   The memory to use in this function. Heap must be passed in as a non-NULL pointer and Heap->Cap must be    |
//|   0 or < PTRDIFF_MAX. Additionally, Heap->Ptr is (re)allocated by this function and must be freed by the    |
//|   caller.                                                                                                   |
//|                                                                                                             |
//| - DirFd:                                                                                                    |
//|   The file descriptor of the directory to search for the specified file / directory. DirFd must refer to    |
//|   a valid file descriptor opened with the relevant open(2) flags.                                           |
//|                                                                                                             |
//| - Path:                                                                                                     |
//|   The filepath of the file / directory to open. Path must be passed in as a non-NULL pointer to a non-      |
//|   empty, NUL terminated string containing a relative filepath.                                              |
//|                                                                                                             |
//| - OpenFlag:                                                                                                 |
//|   The flags to pass to openat(2). OpenFlag is only applied to the last dirname component of Path.           |
//|                                                                                                             |
//| - OpenMode:                                                                                                 |
//|   The file permission bits to pass to openat(2). OpenMode is only applied to the last dirname component     |
//|   of Path.                                                                                                  |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return the open file descriptor on success, and on errors, this function will return a   |
//| negative number that corresponds to the detected error, i.e., -errno.                                       |
//+=============================================================================================================+
//| IMPLEMENTATION                                                                                              |
//+=============================================================================================================+
//| Refer to ../Source/Path.c.                                                                                  |
//+=============================================================================================================+
int BifrostOpenat(struct BifrostHeap *Heap, int DirFd, const char *Path, int OpenFlag, int OpenMode);

//+=============================================================================================================+
//| Reads and returns the target filepath of the specified symbolic link.                                       |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| - Heap:                                                                                                     |
//|   The memory to store the filepath into. Heap must be passed in as a non-NULL pointer and Heap->Cap must    |
//|   be 0 or < PTRDIFF_MAX. Additionally, Heap->Ptr is (re)allocated by this function and must be freed by     |
//|   the caller. Heap is NUL terminated on success.                                                            |
//|                                                                                                             |
//| - Path:                                                                                                     |
//|   The filepath of the file to read. Path must be passed in as a non-NULL pointer to a non-empty, NUL        |
//|   terminated string.                                                                                        |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and on errors, this function will return a negative number that     |
//| corresponds to the detected error, i.e., -errno.                                                            |
//+=============================================================================================================+
//| IMPLEMENTATION                                                                                              |
//+=============================================================================================================+
//| Refer to ../Source/Path.c.                                                                                  |
//+=============================================================================================================+
int BifrostReadlink(struct BifrostHeap *Heap, const char *Path);

//+=============================================================================================================+
//| Reads and returns the target filepath of the specified symbolic link relative to DirFd.                     |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| - Heap:                                                                                                     |
//|   The memory to store the filepath into. Heap must be passed in as a non-NULL pointer and Heap->Cap must    |
//|   be 0 or < PTRDIFF_MAX. Additionally, Heap->Ptr is (re)allocated by this function and must be freed by     |
//|   the caller. Heap is NUL terminated on success.                                                            |
//|                                                                                                             |
//| - DirFd:                                                                                                    |
//|   The file descriptor of the directory to search for the specified file. DirFd must refer to a valid        |
//|   file descriptor opened with the relevant open(2) flags.                                                   |
//|                                                                                                             |
//| - Path:                                                                                                     |
//|   The filepath of the file to read. Path must be passed in as a non-NULL pointer to a non-empty, NUL        |
//|   terminated string containing a relative filepath.                                                         |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and on errors, this function will return a negative number that     |
//| corresponds to the detected error, i.e., -errno.                                                            |
//+=============================================================================================================+
//| IMPLEMENTATION                                                                                              |
//+=============================================================================================================+
//| Refer to ../Source/Path.c.                                                                                  |
//+=============================================================================================================+
int BifrostReadlinkat(struct BifrostHeap *Heap, int DirFd, const char *Path);

//+=============================================================================================================+
//| Executes the specified program as a child process.                                                          |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| - Argv:                                                                                                     |
//|   The command line of the program to execute. Argv must be passed in as a non-NULL pointer to a NULL        |
//|   terminated array of NUL terminated strings. Argv[0] must contain an absolute filepath.                    |
//|                                                                                                             |
//| - Envp:                                                                                                     |
//|   The environment of the program to execute. If Envp is passed in as NULL, the environment of the           |
//|   parent process will be inherited by the child process. If Envp is non-NULL, it must refer to a NULL       |
//|   terminated array of NUL terminated strings in the form `NAME=CONTENT'.                                    |
//|                                                                                                             |
//| - Cwd:                                                                                                      |
//|   The current working directory of the program to execute. If Cwd is passed in as NULL, the current         |
//|   working directory of the parent process will be inherited by the child process. If Cwd is non-NULL,       |
//|   it must refer to a non-empty, NUL terminated string.                                                      |
//|                                                                                                             |
//| - Stdinp:                                                                                                   |
//|   The standard input file descriptor of the child process. Stdinp must be passed in as a non-NULL           |
//|   pointer, and Stdinp->File must contain a valid file descriptor opened for reading if Stdinp->Flag is      |
//|   BIFROST_STDIO_USERFD.                                                                                     |
//|                                                                                                             |
//| - Stderr:                                                                                                   |
//|   The standard error file descriptor of the child process. Stderr must be passed in as a non-NULL           |
//|   pointer, and Stderr->File must contain a valid file descriptor opened for writing if Stderr->Flag is      |
//|   BIFROST_STDIO_USERFD.                                                                                     |
//|                                                                                                             |
//| - Stdout:                                                                                                   |
//|   The standard output file descriptor of the child process. Stdout must be passed in as a non-NULL          |
//|   pointer, and Stdout->File must contain a valid file descriptor opened for writing if Stdout->Flag is      |
//|   BIFROST_STDIO_USERFD.                                                                                     |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return the Process ID of the child process on success, and on errors, this function      |
//| will return a negative number that corresponds to the detected error, i.e., -errno.                         |
//+=============================================================================================================+
//| IMPLEMENTATION                                                                                              |
//+=============================================================================================================+
//| Refer to ../Source/Proc.c.                                                                                  |
//+=============================================================================================================+
int BifrostProcInit(char *Argv[], char *Envp[], const char *Cwd, struct BifrostStdio *Stdinp, struct BifrostStdio *Stderr, struct BifrostStdio *Stdout);

//+=============================================================================================================+
//| Waits on a child process spawned by BifrostProcInit().                                                      |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| - Pid:                                                                                                      |
//|   The process ID of the child process to wait for. Pid must refer to a valid child process spawned by       |
//|   BifrostProcInit().                                                                                        |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return the exit code of the child process on success, and on errors, this function       |
//| will return a negative number that corresponds to the detected error, i.e., -errno.                         |
//+=============================================================================================================+
//| IMPLEMENTATION                                                                                              |
//+=============================================================================================================+
//| Refer to ../Source/Proc.c.                                                                                  |
//+=============================================================================================================+
int BifrostProcWait(int Pid);

//+=============================================================================================================+
//| Reads the contents of the specified File into Heap, until either Limit bytes have been read, an EOF has     |
//| been detected, or an error that is not EINTR has been detected.                                             |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| - Heap:                                                                                                     |
//|   The memory to append the data read from the File into. Heap must be passed in as a non-NULL pointer,      |
//|   Heap->Cap must be 0 or < PTRDIFF_MAX and Heap->Len must be 0 or < Heap->Cap. Additionally, Heap->Ptr      |
//|   is (re)allocated by this function and must be freed by the caller. Heap is NUL terminated on success.     |
//|                                                                                                             |
//| - Limit:                                                                                                    |
//|   The maximum number of bytes to read from the file. If this parameter is 0, this function will attempt     |
//|   to read the entire file into Heap.                                                                        |
//|                                                                                                             |
//| - File:                                                                                                     |
//|   The file descriptor of the file to read from. File must refer to a file already opened for reading.       |
//|   The file cursor is not positioned at the start of the file before reading from it.                        |
//|                                                                                                             |
//| - Flag:                                                                                                     |
//|   BIFROST_IO_SIZEHINT                                                                                       |
//|   Estimate the size of the specified file and (re)allocate memory accordingly before reading from it. If    |
//|   Limit is specified as a non-zero value, whichever is smaller between Limit and the filesize will be       |
//|   preemptively allocated.                                                                                   |
//|                                                                                                             |
//|   BIFROST_IO_READLINE                                                                                       |
//|   Read up to Limit bytes or return on the first newline character encountered. The behavior of this flag    |
//|   on a file descriptor other than the standard input is undefined.                                          |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and on errors, this function will return a negative number that     |
//| corresponds to the detected error, i.e., -errno.                                                            |
//+=============================================================================================================+
//| IMPLEMENTATION                                                                                              |
//+=============================================================================================================+
//| Refer to ../Source/ReadWrite.c.                                                                             |
//+=============================================================================================================+
int BifrostRead(struct BifrostHeap *Heap, size_t Limit, int File, unsigned int Flag);

//+=============================================================================================================+
//| Writes the contents of Ptr into the specified File until Len bytes have been written or an error that is    |
//| not EINTR is detected.                                                                                      |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| - Ptr:                                                                                                      |
//|   The string containing the data to write into the file.                                                    |
//|                                                                                                             |
//| - Len:                                                                                                      |
//|   The amount of data to write from Ptr. Len must be < PTRDIFF_MAX.                                          |
//|                                                                                                             |
//| - File:                                                                                                     |
//|   The file descriptor of the file to write into. File must refer to a file already opened for writing.      |
//|   The file cursor is not positioned at the start of the file before writing.                                |
//|                                                                                                             |
//| - Flag:                                                                                                     |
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
//| IMPLEMENTATION                                                                                              |
//+=============================================================================================================+
//| Refer to ../Source/ReadWrite.c.                                                                             |
//+=============================================================================================================+
int BifrostWrite(const char *Ptr, size_t Len, int File, unsigned int Flag);

//+=============================================================================================================+
//| Checks if C is an ASCII alphanumeric character.                                                             |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| - C:                                                                                                        |
//|   The character to check.                                                                                   |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 if the character matches the checked class, and will return -1 if not.          |
//+=============================================================================================================+
//| IMPLEMENTATION                                                                                              |
//+=============================================================================================================+
//| Refer to ../Source/String.c.                                                                                |
//+=============================================================================================================+
int BifrostIsAlnum(char C);

//+=============================================================================================================+
//| Checks if C is an ASCII alphabetic character.                                                               |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| - C:                                                                                                        |
//|   The character to check.                                                                                   |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 if the character matches the checked class, and will return -1 if not.          |
//+=============================================================================================================+
//| IMPLEMENTATION                                                                                              |
//+=============================================================================================================+
//| Refer to ../Source/String.c.                                                                                |
//+=============================================================================================================+
int BifrostIsAlpha(char C);

//+=============================================================================================================+
//| Checks if C is a numeric digit, i.e., 0 through 9.                                                          |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| - C:                                                                                                        |
//|   The character to check.                                                                                   |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 if the character matches the checked class, and will return -1 if not.          |
//+=============================================================================================================+
//| IMPLEMENTATION                                                                                              |
//+=============================================================================================================+
//| Refer to ../Source/String.c.                                                                                |
//+=============================================================================================================+
int BifrostIsDigit(char C);

//+=============================================================================================================+
//| Checks if C is an ASCII lowercase character.                                                                |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| - C:                                                                                                        |
//|   The character to check.                                                                                   |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 if the character matches the checked class, and will return -1 if not.          |
//+=============================================================================================================+
//| IMPLEMENTATION                                                                                              |
//+=============================================================================================================+
//| Refer to ../Source/String.c.                                                                                |
//+=============================================================================================================+
int BifrostIsLower(char C);

//+=============================================================================================================+
//| Checks if C is an ASCII whitespace character, i.e., space ( ), form-feed(\f), newline (\n), carriage        |
//| return (\r), horizontal tab (\t) and vertical tab (\v).                                                     |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| - C:                                                                                                        |
//|   The character to check.                                                                                   |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 if the character matches the checked class, and will return -1 if not.          |
//+=============================================================================================================+
//| IMPLEMENTATION                                                                                              |
//+=============================================================================================================+
//| Refer to ../Source/String.c.                                                                                |
//+=============================================================================================================+
int BifrostIsSpace(char C);

//+=============================================================================================================+
//| Checks if C is an ASCII uppercase character.                                                                |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| - C:                                                                                                        |
//|   The character to check.                                                                                   |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 if the character matches the checked class, and will return -1 if not.          |
//+=============================================================================================================+
//| IMPLEMENTATION                                                                                              |
//+=============================================================================================================+
//| Refer to ../Source/String.c.                                                                                |
//+=============================================================================================================+
int BifrostIsUpper(char C);

//+=============================================================================================================+
//| Checks and converts C to its ASCII lowercase equivalent.                                                    |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| - C:                                                                                                        |
//|   The character to convert.                                                                                 |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will either return the converted character or the original one, if there is no lower case     |
//| equivalent.                                                                                                 |
//+=============================================================================================================+
//| IMPLEMENTATION                                                                                              |
//+=============================================================================================================+
//| Refer to ../Source/String.c.                                                                                |
//+=============================================================================================================+
char BifrostToLower(char C);

//+=============================================================================================================+
//| Checks and converts C to its ASCII uppercase equivalent.                                                    |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| - C:                                                                                                        |
//|   The character to convert.                                                                                 |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will either return the converted character or the original one, if there is no upper case     |
//| equivalent.                                                                                                 |
//+=============================================================================================================+
//| IMPLEMENTATION                                                                                              |
//+=============================================================================================================+
//| Refer to ../Source/String.c.                                                                                |
//+=============================================================================================================+
char BifrostToUpper(char C);

//+=============================================================================================================+
//| Parses the provided string from the right, splitting it by the specified delimiter.                         |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| - Token:                                                                                                    |
//|   The structure to store the string slice of the parsed token into. Token must be passed in as a non-NULL   |
//|   pointer and Token must be zero-intialized before the calling this function.                               |
//|                                                                                                             |
//| - Ptr:                                                                                                      |
//|   The string to parse through. Ptr must be passed in as a non-NULL pointer.                                 |
//|                                                                                                             |
//| - Len:                                                                                                      |
//|   The amount of bytes to parse in Ptr.                                                                      |
//|                                                                                                             |
//| - Delim:                                                                                                    |
//|   The seperator to search for in Ptr. If Delim is passed in as NULL, this function will search for and      |
//|   and split Ptr by ASCII whitespace characters.                                                             |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return -1 if Len bytes have been parsed in Ptr, and will return 0 if not. Invalid        |
//| function parameters are not handled by this function.                                                       |
//+=============================================================================================================+
//| IMPLEMENTATION                                                                                              |
//+=============================================================================================================+
//| Refer to ../Source/String.c.                                                                                |
//+=============================================================================================================+
int BifrostRsplit(struct BifrostToken *Token, char *Ptr, size_t Len, const char *Delim);

//+=============================================================================================================+
//| Parses the provided string from the left, splitting it by the specified delimiter.                          |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| - Token:                                                                                                    |
//|   The structure to store the string slice of the parsed token into. Token must be passed in as a non-NULL   |
//|   pointer and Token must be zero-intialized before the calling this function.                               |
//|                                                                                                             |
//| - Ptr:                                                                                                      |
//|   The string to parse through. Ptr must be passed in as a non-NULL pointer.                                 |
//|                                                                                                             |
//| - Len:                                                                                                      |
//|   The amount of bytes to parse in Ptr.                                                                      |
//|                                                                                                             |
//| - Delim:                                                                                                    |
//|   The seperator to search for in Ptr. If Delim is passed in as NULL, this function will search for and      |
//|   and split Ptr by ASCII whitespace characters.                                                             |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return -1 if Len bytes have been parsed in Ptr, and will return 0 if not. Invalid        |
//| function parameters are not handled by this function.                                                       |
//+=============================================================================================================+
//| IMPLEMENTATION                                                                                              |
//+=============================================================================================================+
//| Refer to ../Source/String.c.                                                                                |
//+=============================================================================================================+
int BifrostSplit(struct BifrostToken *Token, char *Ptr, size_t Len, const char *Delim);

//+=============================================================================================================+
//| Executes the specified program as a child process, waits for it to finish then collects and compares the    |
//| results of its standard streams and exit code with the specified values.                                    |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| - Heap:                                                                                                     |
//|   The memory to use in this function. Heap must be passed in as a non-NULL pointer and Heap->Cap must be    |
//|   0 or < PTRDIFF_MAX. Additionally, Heap->Ptr is (re)allocated by this function and must be freed by the    |
//|   caller.                                                                                                   |
//|                                                                                                             |
//| - Argv:                                                                                                     |
//|   The command line of the program to execute. Argv must be passed in as a non-NULL pointer to a NULL        |
//|   terminated array of NUL terminated strings. Argv[0] must contain an absolute filepath.                    |
//|                                                                                                             |
//| - Envp:                                                                                                     |
//|   The environment of the program to execute. If Envp is passed in as NULL, the environment of the parent    |
//|   process will be inherited by the child process. If Envp is non-NULL, it must refer to a NULL terminated   |
//|   array of NUL terminated strings in the form `NAME=CONTENT'.                                               |
//|                                                                                                             |
//| - Cwd:                                                                                                      |
//|   The current working directory of the program to execute. If Cwd is passed in as NULL, the current         |
//|   working directory of the parent process will be inherited by the child process. If Cwd is non-NULL,       |
//|   it must refer to a non-empty, NUL terminated string.                                                      |
//|                                                                                                             |
//| - InpPtr:                                                                                                   |
//|   The argument to pass to the standard input of the spawned child process. InpPtr must be passed in as      |
//|   a non-NULL pointer to a NUL terminated string.                                                            |
//|                                                                                                             |
//| - ExpErr:                                                                                                   |
//|   The result expected from the standard error stream of the spawned child process. ExpErr must be passed    |
//|   in as a non-NULL pointer to a NUL terminated string.                                                      |
//|                                                                                                             |
//| - ExpOut:                                                                                                   |
//|   The result expected from the standard output stream of the spawned child process. ExpOut must be passed   |
//|   in as a non-NULL pointer to a NUL terminated string.                                                      |
//|                                                                                                             |
//| - ExpRet:                                                                                                   |
//|   The exit code expected from the spawned child process.                                                    |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function has no return value. Invalid function parameters or execution failures will cause this        |
//| function to _exit(2).                                                                                       |
//+=============================================================================================================+
//| IMPLEMENTATION                                                                                              |
//+=============================================================================================================+
//| Refer to ../Source/TestBin.c.                                                                               |
//+=============================================================================================================+
void BifrostTestBin(struct BifrostHeap *Heap, char *Argv[], char *Envp[], const char *Cwd, const char *InpPtr, const char *ExpErr, const char *ExpOut, int ExpRet);

//+=============================================================================================================+
//| INCLUDE GUARD.                                                                                              |
//+=============================================================================================================+
#endif
