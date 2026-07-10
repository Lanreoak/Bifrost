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
#define BIFROST_VERSION (20260710L)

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
#define BIFROST_BUFSIZE (8192)

//+=============================================================================================================+
//| Filepath component seperator.                                                                               |
//+=============================================================================================================+
#if defined(_WIN32)
	#define BIFROST_PATHSEP "\\"
#else
	#define BIFROST_PATHSEP "/"
#endif

//+=============================================================================================================+
//| Enable proper IO operations on Microsoft's implementation of open(2).                                       |
//+=============================================================================================================+
#if defined(_WIN32)
	#define O_MSLOP (O_BINARY)
#else
	#define O_MSLOP (0)
#endif

//+=============================================================================================================+
//| Flags for IO functions.                                                                                     |
//+=============================================================================================================+
enum {
	//+=====================================================================================================+
	//| Estimate the size of the specified file before reading from it.                                     |
	//+=====================================================================================================+
	BIFROST_IO_SIZEHINT = (1U << 0),

	//+=====================================================================================================+
	//| Perform an explicit fflush(3) and setvbuf(3) with _IONBF on the specified file before reading (or   |
	//| writing) from it.                                                                                   |
	//+=====================================================================================================+
	BIFROST_IO_NOBUFFER = (1U << 1),

	//+=====================================================================================================+
	//| Perform an explicit fflush(3) on the specified file after writing into it.                          |
	//+=====================================================================================================+
	BIFROST_IO_FLUSHBUF = (1U << 2),

	//+=====================================================================================================+
	//| Perform an explicit fsync(2) on the specified file after writing into it.                           |
	//+=====================================================================================================+
	BIFROST_IO_SYNCDATA = (1U << 3),

	//+=====================================================================================================+
	//| Escape every control character encountered while writing into the specified file.                   |
	//+=====================================================================================================+
	BIFROST_IO_DBGPRINT = (1U << 4),

	//+=====================================================================================================+
	//| Preserve the contents of the provided BifrostHeap structure.                                        |
	//+=====================================================================================================+
	BIFROST_IO_PROTHEAP = (1U << 5),
};

//+=============================================================================================================+
//| Flags for alloc functions.                                                                                  |
//+=============================================================================================================+
enum {
	//+=====================================================================================================+
	//| Zero the specified memory range before (de)allocating it.                                           |
	//+=====================================================================================================+
	BIFROST_MEM_ZEROED = (1U << 0),

	//+=====================================================================================================+
	//| (Re)allocate memory using realloc(3) instead of malloc(3).                                          |
	//+=====================================================================================================+
	BIFROST_MEM_RALLOC = (1U << 1),
};

//+=============================================================================================================+
//| Platform constants.                                                                                         |
//+=============================================================================================================+
enum {
	//+=====================================================================================================+
	//| Android.                                                                                            |
	//+=====================================================================================================+
#if defined(__ANDROID__)
	BIFROST_OS_ANDROID = (1),
#else
	BIFROST_OS_ANDROID = (0),
#endif

	//+=====================================================================================================+
	//| Linux.                                                                                              |
	//+=====================================================================================================+
#if defined(__linux__)
	BIFROST_OS_LINUX = (1),
#else
	BIFROST_OS_LINUX = (0),
#endif

	//+=====================================================================================================+
	//| Windows.                                                                                            |
	//+=====================================================================================================+
#if defined(_WIN32)
	BIFROST_OS_WINDOWS = (1),
#else
	BIFROST_OS_WINDOWS = (0),
#endif
};

//+=============================================================================================================+
//| Flags for path functions.                                                                                   |
//+=============================================================================================================+
enum {
	//+=====================================================================================================+
	//| Create all the missing parent directories before creating the specified file / directory.           |
	//+=====================================================================================================+
	BIFROST_PATH_CREATEALL = (1U << 0),

	//+=====================================================================================================+
	//| Delete all the contents of the specified directory.                                                 |
	//+=====================================================================================================+
	BIFROST_PATH_REMOVEALL = (1U << 1),

	//+=====================================================================================================+
	//| Return an error if the specified file / directory already exists as a symbolic link.                |
	//+=====================================================================================================+
	BIFROST_PATH_NOSYMLINK = (1U << 2),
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
	//| The amount of bytes stored / used in Ptr.                                                           |
	//+=====================================================================================================+
	size_t Len;

	//+=====================================================================================================+
	//| The amount of memory (in bytes) allocated to Ptr.                                                   |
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
	//| The amount of bytes stored / used in Ptr.                                                           |
	//+=====================================================================================================+
	size_t Len;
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
	//| The amount of bytes stored / used in Ptr.                                                           |
	//+=====================================================================================================+
	size_t Len;

	//+=====================================================================================================+
	//| The index of the last found delimiter.                                                              |
	//+=====================================================================================================+
	size_t Ind;
};

//+=============================================================================================================+
//| Maps the specified Windows error code to the equivalent errno value.                                        |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Error:                                                                                                    |
//|   The Windows error code to translate.                                                                      |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return the translated errno value. Calling this function on a non-Windows operating      |
//| system will always yield ENOSYS.                                                                            |
//+=============================================================================================================+
//| IMPLEMENTATION                                                                                              |
//+=============================================================================================================+
//| Refer to ../Source/Error.c.                                                                                 |
//+=============================================================================================================+
int BifrostMapError(unsigned int Error);

//+=============================================================================================================+
//| Appends the formatted output string to Heap.                                                                |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Heap:                                                                                                     |
//|   The memory to append the formatted string into. Heap must be passed in as non-NULL pointer, Heap->Cap     |
//|   must be 0 or < PTRDIFF_MAX and Heap->Len must be 0 or < Heap->Cap. Additionally, Heap->Ptr is             |
//|   (re)allocated by this function and must be freed by the caller. Heap is NUL terminated on success.        |
//|                                                                                                             |
//| * Format:                                                                                                   |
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
//| Refer to ../Source/Heap.c.                                                                                  |
//+=============================================================================================================+
int BifrostHeapAppend(struct BifrostHeap *Heap, const char *Format, ...) BIFROST_PRINTATTR__(2, 3);

//+=============================================================================================================+
//| Overwrites (or appends) the formatted output string into Heap, and writes the contents of Heap into the     |
//| specified File, until Heap->Len bytes have been written, or an error that is not EINTR is detected.         |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Heap:                                                                                                     |
//|   The memory to ovewrite with the formatted string. Heap must be passed in as non-NULL pointer, Heap->Cap   |
//|   must be 0 or < PTRDIFF_MAX and Heap->Len must be 0 or < Heap->Cap. Additionally, Heap->Ptr is             |
//|   (re)allocated by this function and must be freed by the caller. Heap is NUL terminated on success.        |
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
//|                                                                                                             |
//|   BIFROST_IO_PROTHEAP                                                                                       |
//|   Do not reset Heap->Len to 0 before writing data into Heap->Ptr. Heap is overwritten with the contents     |
//|   of the formatted output string if this flag is not set.                                                   |
//|                                                                                                             |
//| * Format:                                                                                                   |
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
//| Refer to ../Source/Heap.c.                                                                                  |
//+=============================================================================================================+
int BifrostHeapFwrite(struct BifrostHeap *Heap, FILE *File, int Flag, const char *Format, ...) BIFROST_PRINTATTR__(4, 5);

//+=============================================================================================================+
//| Overwrites (or appends) the formatted output string into Heap, and writes the contents of Heap into the     |
//| specified File, until Heap->Len bytes have been written, or an error that is not EINTR is detected.         |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Heap:                                                                                                     |
//|   The memory to ovewrite with the formatted string. Heap must be passed in as non-NULL pointer, Heap->Cap   |
//|   must be 0 or < PTRDIFF_MAX and Heap->Len must be 0 or < Heap->Cap. Additionally, Heap->Ptr is             |
//|   (re)allocated by this function and must be freed by the caller. Heap is NUL terminated on success.        |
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
//|                                                                                                             |
//|   BIFROST_IO_PROTHEAP                                                                                       |
//|   Do not reset Heap->Len to 0 before writing data into Heap->Ptr. Heap is overwritten with the contents     |
//|   of the formatted output string if this flag is not set.                                                   |
//|                                                                                                             |
//| * Format:                                                                                                   |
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
//| Refer to ../Source/Heap.c.                                                                                  |
//+=============================================================================================================+
int BifrostHeapWrite(struct BifrostHeap *Heap, int File, int Flag, const char *Format, ...) BIFROST_PRINTATTR__(4, 5);

//+=============================================================================================================+
//| Computes and returns an aligned length that can hold Cap elements of the specified TypeSize.                |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Cap:                                                                                                      |
//|   The amount of objects / elements required. Cap must be > 0 and < PTRDIFF_MAX.                             |
//|                                                                                                             |
//| * TypeSize:                                                                                                 |
//|   The size of the type of the required object, i.e., sizeof(T). TypeSize must be > 0 and < PTRDIFF_MAX.     |
//|                                                                                                             |
//| * Align:                                                                                                    |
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
//| * Ptr:                                                                                                      |
//|   The pointer to the allocated memory. Ptr must be passed in as a non-NULL pointer to a memory range        |
//|   allocated using the result of BifrostAlignLen().                                                          |
//|                                                                                                             |
//| * Align:                                                                                                    |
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
//| (Re)allocates Ptr, handles overflows and updates Cap on success.                                            |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Ptr:                                                                                                      |
//|   The memory to (re)allocate. Ptr must be passed in as a non-NULL pointer. Ptr[0] must be a NULL pointer    |
//|   if the BIFROST_MEM_RALLOC flag is not set.                                                                |
//|                                                                                                             |
//| * Cap:                                                                                                      |
//|   The amount of memory currently allocated to Ptr. Cap must be passed in as a non-NULL pointer if the       |
//|   BIFROST_MEM_RALLOC flag is set.                                                                           |
//|                                                                                                             |
//| * TypeSize:                                                                                                 |
//|   The size of the type of the objects in Ptr, i.e., sizeof(Ptr[0][0]).                                      |
//|                                                                                                             |
//| * NewCap:                                                                                                   |
//|   The amount of memory to allocate to Ptr. NewCap must be > Cap[0] if the BIFROST_MEM_RALLOC flag is set.   |
//|                                                                                                             |
//| * Flag:                                                                                                     |
//|   BIFROST_MEM_ZEROED                                                                                        |
//|   Fill the newly allocated memory range with zeroes.                                                        |
//|                                                                                                             |
//|   BIFROST_MEM_RALLOC                                                                                        |
//|   (Re)allocate Ptr using realloc(3) instead of malloc(3).                                                   |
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
int BifrostMemAlloc(void **Ptr, size_t *Cap, size_t TypeSize, size_t NewCap, int Flag);

//+=============================================================================================================+
//| Deallocates Ptr.                                                                                            |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Ptr:                                                                                                      |
//|   The memory to deallocate. Ptr must be passed in as a NULL pointer or a pointer to memory allocated        |
//|   using BifrostMemAlloc() or a function in the malloc(3) family.                                            |
//|                                                                                                             |
//| * Cap:                                                                                                      |
//|   The amount of memory currently allocated to Ptr.                                                          |
//|                                                                                                             |
//| * TypeSize:                                                                                                 |
//|   The size of the type of the objects in Ptr, i.e., sizeof(Ptr[0]).                                         |
//|                                                                                                             |
//| * Flag:                                                                                                     |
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
void BifrostMemFree(void *Ptr, size_t Cap, size_t TypeSize, int Flag);

//+=============================================================================================================+
//| Normalizes a filepath, eliminating parent directory components (..), current directory components (.),      |
//| and multiple path seperators, while being aware of filepath prefixes and their conventions.                 |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Heap:                                                                                                     |
//|   The memory to store the normalized filepath into. Heap must be passed in as non-NULL pointer and          |
//|   Heap->Cap must be 0 or < PTRDIFF_MAX. Additionally, Heap->Ptr is (re)allocated by this function and       |
//|   must be freed by the caller. Heap is NUL terminated on success.                                           |
//|                                                                                                             |
//| * Path:                                                                                                     |
//|   The filepath to normalize. Path must be passed in as a non-NULL pointer to a non-empty, NUL terminated    |
//|   string.                                                                                                   |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return the length of the filepath prefix on success, and on errors, this function will   |
//| return a negative number that corresponds to the detected error, i.e., -errno.                              |
//+=============================================================================================================+
//| IMPLEMENTATION                                                                                              |
//+=============================================================================================================+
//| Refer to ../Source/Normalize.c.                                                                             |
//+=============================================================================================================+
long long int BifrostNormalize(struct BifrostHeap *Heap, const char *Path);

//+=============================================================================================================+
//| Parses and converts the provides string into an (un)signed integer within the specified range.              |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Inp:                                                                                                      |
//|   The string containing the digits to parse. Inp must be passed in as a non-NULL pointer to a non-empty,    |
//|   NUL terminated string, without leading or trailing whitespaces.                                           |
//|                                                                                                             |
//| * Out:                                                                                                      |
//|   The integer to store the parsed digits into. Out must be passed in as a non-NULL pointer to an integer    |
//|   of type intmax_t or uintmax_t.                                                                            |
//|                                                                                                             |
//| * Min:                                                                                                      |
//|   The minimum valid value that Out[0] can contain.                                                          |
//|                                                                                                             |
//| * Max:                                                                                                      |
//|   The maximum valid value that Out[0] can contain.                                                          |
//|                                                                                                             |
//| * Base:                                                                                                     |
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
int BifrostParseInt(const char *Inp, void *Out, intmax_t Min, uintmax_t Max, int Base);

//+=============================================================================================================+
//| Creates a new directory in the specified path.                                                              |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Heap:                                                                                                     |
//|   The memory to use in this function. Heap must be passed in as non-NULL pointer and Heap->Cap must be      |
//|   0 or < PTRDIFF_MAX. Additionally, Heap->Ptr is (re)allocated by this function and must be freed by the    |
//|   caller. On success, Heap will contain the NUL-terminated normalized version of the input Path.            |
//|                                                                                                             |
//| * Path:                                                                                                     |
//|   The filepath of the directory to create. Path must be passed in as a non-NULL pointer to a non-empty,     |
//|   NUL terminated string.                                                                                    |
//|                                                                                                             |
//| * Mode:                                                                                                     |
//|   The file permission bits to set when creating the directory.                                              |
//|                                                                                                             |
//| * Flag:                                                                                                     |
//|   BIFROST_PATH_CREATEALL                                                                                    |
//|   Create all the missing parent directories before creating the specified directory. (0755 & ~umask(2))     |
//|   is used as the file permission bits for all created dirname directories.                                  |
//|                                                                                                             |
//|   BIFROST_PATH_NOSYMLINK                                                                                    |
//|   Return an error, -ENOTDIR, if Path already exists as a symbolic link. Ordinarily -EEXIST is returned      |
//|   if Path already exists as a directory or a symbolic link to one. Only the basename is considered, and     |
//|   symbolic links in the dirname components are still followed.                                              |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return the length of the filepath prefix on success, and on errors, this function will   |
//| return a negative number that corresponds to the detected error, i.e., -errno.                              |
//+=============================================================================================================+
//| IMPLEMENTATION                                                                                              |
//+=============================================================================================================+
//| Refer to ../Source/Path.c.                                                                                  |
//+=============================================================================================================+
long long int BifrostCreateDir(struct BifrostHeap *Heap, const char *Path, unsigned int Mode, int Flag);

//+=============================================================================================================+
//| Creates all the missing parent directories in the specified path.                                           |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Heap:                                                                                                     |
//|   The memory to use in this function. Heap must be passed in as non-NULL pointer and Heap->Cap must be      |
//|   0 or < PTRDIFF_MAX. Additionally, Heap->Ptr is (re)allocated by this function and must be freed by the    |
//|   caller. On success, Heap will contain the NUL-terminated normalized version of the input Path.            |
//|                                                                                                             |
//| * Path:                                                                                                     |
//|   The filepath of the directory to create. Path must be passed in as a non-NULL pointer to a non-empty,     |
//|   NUL terminated string. The basename of the filepath is not created by this function.                      |
//|                                                                                                             |
//| * Mode:                                                                                                     |
//|   The file permission bits to set when creating the directory. The specified permissions bits are only      |
//|   applied to the last dirname component. All leading components are created with (0755 & ~umask(2)).        |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return the length of the filepath prefix on success, and on errors, this function will   |
//| return a negative number that corresponds to the detected error, i.e., -errno.                              |
//+=============================================================================================================+
//| IMPLEMENTATION                                                                                              |
//+=============================================================================================================+
//| Refer to ../Source/Path.c.                                                                                  |
//+=============================================================================================================+
long long int BifrostCreateDirName(struct BifrostHeap *Heap, const char *Path, unsigned int Mode);

//+=============================================================================================================+
//| Extracts and returns the absolute filepath to the current executable.                                       |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Heap:                                                                                                     |
//|   The memory to store the executable filepath into. Heap must be passed in as non-NULL pointer and          |
//|   Heap->Cap must be 0 or < PTRDIFF_MAX. Additionally, Heap->Ptr is (re)allocated by this function and       |
//|   must be freed by the caller. Heap is NUL terminated on success.                                           |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return the length of the filepath prefix on success, and on errors, this function will   |
//| return a negative number that corresponds to the detected error, i.e., -errno.                              |
//+=============================================================================================================+
//| IMPLEMENTATION                                                                                              |
//+=============================================================================================================+
//| Refer to ../Source/Path.c.                                                                                  |
//+=============================================================================================================+
long long int BifrostExecPath(struct BifrostHeap *Heap);

//+=============================================================================================================+
//| Deletes the file / directory in the specified path.                                                         |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Heap:                                                                                                     |
//|   The memory to use in this function. Heap must be passed in as non-NULL pointer and Heap->Cap must be      |
//|   0 or < PTRDIFF_MAX. Additionally, Heap->Ptr is (re)allocated by this function and must be freed by the    |
//|   caller. On success, Heap will contain the NUL-terminated normalized version of the input Path.            |
//|                                                                                                             |
//| * Path:                                                                                                     |
//|   The filepath of the file / directory to delete. Path must be passed in as a non-NULL pointer to a         |
//|   non-empty, NUL terminated string.                                                                         |
//|                                                                                                             |
//| * Flag:                                                                                                     |
//|   BIFROST_PATH_REMOVEALL                                                                                    |
//|   Delete Path and all its contents (files, sub-directories...).                                             |
//+=============================================================================================================+
//| This function will return the length of the filepath prefix on success, and on errors, this function will   |
//| return a negative number that corresponds to the detected error, i.e., -errno.                              |
//+=============================================================================================================+
//| IMPLEMENTATION                                                                                              |
//+=============================================================================================================+
//| Refer to ../Source/Path.c.                                                                                  |
//+=============================================================================================================+
long long int BifrostRemove(struct BifrostHeap *Heap, const char *Path, int Flag);

//+=============================================================================================================+
//| Executes the specified program as a child process.                                                          |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Argv:                                                                                                     |
//|   The command line of the program to execute. Argv must be passed in as a non-NULL pointer to a NULL        |
//|   terminated array of NUL terminated strings.                                                               |
//|                                                                                                             |
//| * StdInp:                                                                                                   |
//|   The standard input file descriptor of the child process. If StdInp is passed in as NULL, the standard     |
//|   input stream of the parent process will be inherited by the child process.                                |
//|                                                                                                             |
//| * StdErr:                                                                                                   |
//|   The standard error file descriptor of the child process. If StdErr is passed in as NULL, the standard     |
//|   error stream of the parent process will be inherited by the child process.                                |
//|                                                                                                             |
//| * StdOut:                                                                                                   |
//|   The standard output file descriptor of the child process. If StdOut is passed in as NULL, the standard    |
//|   output stream of the parent process will be inherited by the child process.                               |
//|                                                                                                             |
//| * Pid:                                                                                                      |
//|   The process ID of the newly spawned child process. Pid must be passed in as a non-NULL pointer. The       |
//|   returned process ID must be waited on using BifrostProcWait().                                            |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and on errors, this function will return a negative number that     |
//| corresponds to the detected error, i.e., -errno.                                                            |
//+=============================================================================================================+
//| IMPLEMENTATION                                                                                              |
//+=============================================================================================================+
//| Refer to ../Source/Proc.c.                                                                                  |
//+=============================================================================================================+
int BifrostProcInit(char *Argv[], int *StdInp, int *StdErr, int *StdOut, long long int *Pid);

//+=============================================================================================================+
//| Waits on a child process spawned by BifrostProcInit().                                                      |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Pid:                                                                                                      |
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
int BifrostProcWait(long long int Pid);

//+=============================================================================================================+
//| Reads the contents of the specified File into Heap, until either Max bytes have been read, an EOF has       |
//| been detected, or an error that is not EINTR has been detected.                                             |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Heap:                                                                                                     |
//|   The memory to append the data read from the File into. Heap must be passed in as non-NULL pointer,        |
//|   Heap->Cap must be 0 or < PTRDIFF_MAX and Heap->Len must be 0 or < Heap->Cap. Additionally, Heap->Ptr is   |
//|   (re)allocated by this function and must be freed by the caller. Heap is NUL terminated on success.        |
//|                                                                                                             |
//| * Limit:                                                                                                    |
//|   The maximum number of bytes to read from the file. If this parameter is 0, this function will attempt     |
//|   to read the entire file into Heap.                                                                        |
//|                                                                                                             |
//| * File:                                                                                                     |
//|   The FILE stream to read from. File must be passed in as a non-NULL pointer to a FILE stream already       |
//|   opened for reading. The file cursor is not positioned at the start of the FILE before reading from it.    |
//|                                                                                                             |
//| * Flag:                                                                                                     |
//|   BIFROST_IO_SIZEHINT                                                                                       |
//|   Estimate the size of the specified FILE and (re)allocate memory accordingly before reading from it.       |
//|                                                                                                             |
//|   BIFROST_IO_NOBUFFER                                                                                       |
//|   Perform an explicit fflush(3) and setvbuf(3) with _IONBF on the specified FILE before reading from it.    |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and on errors, this function will return a negative number that     |
//| corresponds to the detected error, i.e., -errno.                                                            |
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
//| * Heap:                                                                                                     |
//|   The memory to append the data read from the File into. Heap must be passed in as non-NULL pointer,        |
//|   Heap->Cap must be 0 or < PTRDIFF_MAX and Heap->Len must be 0 or < Heap->Cap. Additionally, Heap->Ptr is   |
//|   (re)allocated by this function and must be freed by the caller. Heap is NUL terminated on success.        |
//|                                                                                                             |
//| * Limit:                                                                                                    |
//|   The maximum number of bytes to read from the file. If this parameter is 0, this function will attempt     |
//|   to read the entire file into Heap.                                                                        |
//|   this function will attempt to read the entire file.                                                       |
//|                                                                                                             |
//| * File:                                                                                                     |
//|   The file descriptor of the file to read from. File must refer to a file already opened for reading.       |
//|   The file cursor is not positioned at the start of the file before reading from it.                        |
//|                                                                                                             |
//| * Flag:                                                                                                     |
//|   BIFROST_IO_SIZEHINT                                                                                       |
//|   Estimate the size of the specified file and (re)allocate memory accordingly before reading from it.       |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and on errors, this function will return a negative number that     |
//| corresponds to the detected error, i.e., -errno.                                                            |
//+=============================================================================================================+
//| IMPLEMENTATION                                                                                              |
//+=============================================================================================================+
//| Refer to ../Source/Read.c.                                                                                  |
//+=============================================================================================================+
int BifrostRead(struct BifrostHeap *Heap, size_t Limit, int File, int Flag);

//+=============================================================================================================+
//| Checks if C is an ASCII alphanumeric character.                                                             |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * C:                                                                                                        |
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
//| * C:                                                                                                        |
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
//| * C:                                                                                                        |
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
//| * C:                                                                                                        |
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
//| * C:                                                                                                        |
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
//| * C:                                                                                                        |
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
//| * C:                                                                                                        |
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
//| * C:                                                                                                        |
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
//| Parses the provided string from the left, splitting it by the specified delimiter.                          |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Token:                                                                                                    |
//|   The structure to store the string slice of the parsed token into. Token must be passed in as a non-NULL   |
//|   pointer and Token must be zero-intialized before the calling this function.                               |
//|                                                                                                             |
//| * Ptr:                                                                                                      |
//|   The string to parse through. Ptr must be passed in as a non-NULL pointer.                                 |
//|                                                                                                             |
//| * Len:                                                                                                      |
//|   The amount of bytes to parse in Ptr.                                                                      |
//|                                                                                                             |
//| * Delim:                                                                                                    |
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
//| Parses the provided string from the right, splitting it by the specified delimiter.                         |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Token:                                                                                                    |
//|   The structure to store the string slice of the parsed token into. Token must be passed in as a non-NULL   |
//|   pointer and Token must be zero-intialized before the calling this function.                               |
//|                                                                                                             |
//| * Ptr:                                                                                                      |
//|   The string to parse through. Ptr must be passed in as a non-NULL pointer.                                 |
//|                                                                                                             |
//| * Len:                                                                                                      |
//|   The amount of bytes to parse in Ptr.                                                                      |
//|                                                                                                             |
//| * Delim:                                                                                                    |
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
int BifrostSplitReversed(struct BifrostToken *Token, char *Ptr, size_t Len, const char *Delim);

//+=============================================================================================================+
//| Executes the specified program as a child process, waits for it to finish then collects and compares the    |
//| results of its standard streams and exit code with the specified values.                                    |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Heap:                                                                                                     |
//|   The memory to use in this function. Heap must be passed in as non-NULL pointer and Heap->Cap must be      |
//|   0 or < PTRDIFF_MAX. Additionally, Heap->Ptr is (re)allocated by this function and must be freed by the    |
//|   caller.                                                                                                   |
//|                                                                                                             |
//| * Argv:                                                                                                     |
//|   The command line of the program to execute. Argv must be passed in as a non-NULL pointer to a NULL        |
//|   terminated array of NUL terminated strings.                                                               |
//|                                                                                                             |
//| * InpPtr:                                                                                                   |
//|   The argument to pass to the standard input of the spawned child process. InpPtr must be passed in as      |
//|   a non-NULL pointer to a NUL terminated string.                                                            |
//|                                                                                                             |
//| * ExpErr:                                                                                                   |
//|   The result expected from the standard error stream of the spawned child process. ExpErr must be passed    |
//|   in as a non-NULL pointer to a NUL terminated string.                                                      |
//|                                                                                                             |
//| * ExpOut:                                                                                                   |
//|   The result expected from the standard output stream of the spawned child process. ExpOut must be passed   |
//|   in as a non-NULL pointer to a NUL terminated string.                                                      |
//|                                                                                                             |
//| * ExpRet:                                                                                                   |
//|   The exit code expected from the spawned child process.                                                    |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function has no return value. Invalid function parameters will cause this function to abort(3).        |
//+=============================================================================================================+
//| IMPLEMENTATION                                                                                              |
//+=============================================================================================================+
//| Refer to ../Source/TestBin.c.                                                                               |
//+=============================================================================================================+
void BifrostTestBin(struct BifrostHeap *Heap, char *Argv[], const char *InpPtr, const char *ExpErr, const char *ExpOut, int ExpRet);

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
//| IMPLEMENTATION                                                                                              |
//+=============================================================================================================+
//| Refer to ../Source/Write.c.                                                                                 |
//+=============================================================================================================+
int BifrostWrite(const char *Ptr, size_t Len, int File, int Flag);

//+=============================================================================================================+
//| INCLUDE GUARD.                                                                                              |
//+=============================================================================================================+
#endif
