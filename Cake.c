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

#if !defined(_POSIX_C_SOURCE)
	#define _POSIX_C_SOURCE (200809L)
#endif

#include <Apollo.h>
#include <Bifrost.h>
#include <errno.h>
#include <fcntl.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

//+=============================================================================================================+
//| Version guards.                                                                                             |
//+=============================================================================================================+
#if (APOLLO_VERSION != 20261003L)
	#error "Unsupported libApollo version detected."
#endif

#if (BIFROST_VERSION != 20261003L)
	#error "Unsupported libBifrost version detected."
#endif

//+=============================================================================================================+
//| Program information.                                                                                        |
//+=============================================================================================================+
#define CAKE "Cake"
#define CAKE_VERSION "2026.10.03"

//+=============================================================================================================+
//| Generic compiler flags.                                                                                     |
//+=============================================================================================================+
#define CAKE_CFLAGS												\
	"-std=c99",												\
	"-Wall",												\
	"-Wconversion",												\
	"-Wextra",												\
	"-Winline",												\
	"-Wpadded",												\
	"-Wpedantic",												\
	"-Wshadow",												\
	"-Wsign-conversion",											\
	"-Wswitch-enum",											\
	"-Wvla",												\
	"-DNDEBUG"

//+=============================================================================================================+
//| Usage information.                                                                                          |
//+=============================================================================================================+
static const char CakeHelp[] = {
	CAKE " - Simple build tool.\n\n"
	"Usage:\n"
	"    " CAKE " OPTION...\n\n"
	"Options:\n"
	"    -B, --build-test\n"
	"          Build the test binaries for the specified TARGET.\n\n"
	"    -f, --force-rebuild\n"
	"          Force recompilation of all registered files.\n\n"
	"    -h, --help\n"
	"          Display this help message and exit.\n\n"
	"    -j, --jobs [<JOBS>]\n"
	"          The maximum amount of JOBS to execute simultaneously. If the JOBS argument is\n"
	"          not specified, this program will spawn as many child processes at it needs.\n\n"
	"    -t, --target <TARGET>\n"
	"          Specify the build target. Where TARGET is either of;\n"
	"          aarch64-android -- Build static release binaries for aarch64 Android.\n"
	"          aarch64-linux   -- Build static release binaries for aarch64 Linux.\n"
	"          x86_64-linux    -- Build static release binaries for x86_64 Linux.\n\n"
	"    -V, --version\n"
	"          Display the version and license information of this program and exit.\n\n"
	"    -v, --verbose\n"
	"          Show what action is being performed. Note that error messages will always be\n"
	"          printed to the standard error stream, even when this option is not specified.\n\n"
	"Send your bug reports to /dev/null.\n"
};

//+=============================================================================================================+
//| Version information.                                                                                        |
//+=============================================================================================================+
static const char CakeInfo[] = {
	CAKE " " CAKE_VERSION "\n"
	"Copyright (C) 2026, Kolade Ayomide.\n"
	"License GPLv3+: GNU GPL version 3 or later <https://www.gnu.org/licenses/gpl.html>.\n"
	"This is free software: you are free to change and redistribute it.\n"
	"There is NO WARRANTY, to the extent permitted by law.\n\n"
	"Written by Kolade Ayomide.\n"
};

//+=============================================================================================================+
//| Exit codes.                                                                                                 |
//+=============================================================================================================+
enum {
	//+=====================================================================================================+
	//| No errors were detected.                                                                            |
	//+=====================================================================================================+
	CAKE_EXIT_SUCCESS = (0),

	//+=====================================================================================================+
	//| Generic error.                                                                                      |
	//+=====================================================================================================+
	CAKE_EXIT_FAILURE = (1),

	//+=====================================================================================================+
	//| Syntax error in command line arguments.                                                             |
	//+=====================================================================================================+
	CAKE_EXIT_CLERROR = (3),
};

//+=============================================================================================================+
//| Dynamic array of strings.                                                                                   |
//+=============================================================================================================+
struct CakeArray {
	//+=====================================================================================================+
	//| The array.                                                                                          |
	//+=====================================================================================================+
	char **Ptr;

	//+=====================================================================================================+
	//| The amount of strings in Ptr.                                                                       |
	//+=====================================================================================================+
	size_t Len;

	//+=====================================================================================================+
	//| The amount of memory allocated to Ptr.                                                              |
	//+=====================================================================================================+
	size_t Cap;
};

//+=============================================================================================================+
//| User options.                                                                                               |
//+=============================================================================================================+
struct CakeOpt {
	//+=====================================================================================================+
	//| '--jobs' / '-j'.                                                                                    |
	//+=====================================================================================================+
	struct { const char *Opt; const char *Arg; size_t Val; } Job;

	//+=====================================================================================================+
	//| '--target' / '-t'.                                                                                  |
	//+=====================================================================================================+
	struct { const char *Opt; const char *Arg; size_t Val; } Target;

	//+=====================================================================================================+
	//| '--force-rebuild' / '-f'.                                                                           |
	//+=====================================================================================================+
	unsigned short int Force;

	//+=====================================================================================================+
	//| '--help' / '-h'.                                                                                    |
	//+=====================================================================================================+
	unsigned short int Help;

	//+=====================================================================================================+
	//| '--version' / '-V'.                                                                                 |
	//+=====================================================================================================+
	unsigned short int Info;

	//+=====================================================================================================+
	//| '--build-test' / '-B'.                                                                              |
	//+=====================================================================================================+
	unsigned char Test;

	//+=====================================================================================================+
	//| '--verbose' / '-v'.                                                                                 |
	//+=====================================================================================================+
	unsigned char Verbose;
};

//+=============================================================================================================+
//| Source file info.                                                                                           |
//+=============================================================================================================+
struct CakeSource {
	//+=====================================================================================================+
	//| Source file.                                                                                        |
	//+=====================================================================================================+
	char *Src;

	//+=====================================================================================================+
	//| Compiler output.                                                                                    |
	//+=====================================================================================================+
	char *Bin;
};

//+=============================================================================================================+
//| Build target info.                                                                                          |
//+=============================================================================================================+
struct CakeTarget {
	//+=====================================================================================================+
	//| Command line options.                                                                               |
	//+=====================================================================================================+
	char **Flag;

	//+=====================================================================================================+
	//| Output directory.                                                                                   |
	//+=====================================================================================================+
	char *Path;

	//+=====================================================================================================+
	//| Target name.                                                                                        |
	//+=====================================================================================================+
	char *Name;
};

//+=============================================================================================================+
//| Include files -- The directories here will be -I <included> in the compilation of every target.             |
//+=============================================================================================================+
static char *CakeInc[] = {
	"Include",
	NULL,
};

//+=============================================================================================================+
//| Source files -- The files here will be compiled as object files.                                            |
//+=============================================================================================================+
static struct CakeSource CakeSrc[] = {
	{
		.Src = "Source/Memory.c",
		.Bin = "Memory.o",
	},
	{
		.Src = "Source/ParseInt.c",
		.Bin = "ParseInt.o",
	},
	{
		.Src = "Source/Path.c",
		.Bin = "Path.o",
	},
	{
		.Src = "Source/Proc.c",
		.Bin = "Proc.o",
	},
	{
		.Src = "Source/ReadWrite.c",
		.Bin = "ReadWrite.o",
	},
	{
		.Src = "Source/String.c",
		.Bin = "String.o",
	},
	{
		.Src = "Source/TestBin.c",
		.Bin = "TestBin.o",
	},
	{
		.Src = NULL,
		.Bin = NULL,
	},
};

//+=============================================================================================================+
//| Dependencies -- Object files or archive files to link against.                                              |
//+=============================================================================================================+
static char *CakeExt[] = {
	NULL,
};

//+=============================================================================================================+
//| Binary files -- The files here will be compiled as binaries linked against CakeSrc[..] and CakeExt[..].     |
//+=============================================================================================================+
static struct CakeSource CakeBin[] = {
	{
		.Src = NULL,
		.Bin = NULL,
	},
};

//+=============================================================================================================+
//| Test include files -- The directories here will added to CakeInc[] when compiling tests.                    |
//+=============================================================================================================+
static char *CakeTestInc[] = {
	NULL,
};

//+=============================================================================================================+
//| Test source files -- The files here will be added to CakeSrc[] when compiling tests.                        |
//+=============================================================================================================+
static struct CakeSource CakeTestSrc[] = {
	{
		.Src = NULL,
		.Bin = NULL,
	},
};

//+=============================================================================================================+
//| Test dependencies -- The files here will be added to CakeExt[] when compiling tests.                        |
//+=============================================================================================================+
static char *CakeTestExt[] = {
	NULL,
};

//+=============================================================================================================+
//| Test binary files -- The files here will be added to CakeBin[] when compiling tests.                        |
//+=============================================================================================================+
static struct CakeSource CakeTestBin[] = {
	{
		.Src = "Test/Source/Align.c",
		.Bin = "Align",
	},
	{
		.Src = "Test/Source/Char.c",
		.Bin = "Char",
	},
	{
		.Src = "Test/Source/Create.c",
		.Bin = "Create",
	},
	{
		.Src = "Test/Source/Dirname.c",
		.Bin = "Dirname",
	},
	{
		.Src = "Test/Source/HeapAppend.c",
		.Bin = "HeapAppend",
	},
	{
		.Src = "Test/Source/HeapWrite.c",
		.Bin = "HeapWrite",
	},
	{
		.Src = "Test/Source/Memory.c",
		.Bin = "Memory",
	},
	{
		.Src = "Test/Source/Open.c",
		.Bin = "Open",
	},
	{
		.Src = "Test/Source/Openat.c",
		.Bin = "Openat",
	},
	{
		.Src = "Test/Source/ParseInt.c",
		.Bin = "ParseInt",
	},
	{
		.Src = "Test/Source/Proc.c",
		.Bin = "Proc",
	},
	{
		.Src = "Test/Source/Read.c",
		.Bin = "Read",
	},
	{
		.Src = "Test/Source/Readline.c",
		.Bin = "Readline",
	},
	{
		.Src = "Test/Source/Remove.c",
		.Bin = "Remove",
	},
	{
		.Src = "Test/Source/String.c",
		.Bin = "String",
	},
	{
		.Src = "Test/Source/Write.c",
		.Bin = "Write",
	},
	{
		.Src = "Test/Utils/ReadlineTest.c",
		.Bin = "ReadlineTest",
	},
	{
		.Src = NULL,
		.Bin = NULL,
	},
};

//+=============================================================================================================+
//| Build targets.                                                                                              |
//+=============================================================================================================+
static struct CakeTarget Targets[] = {
	{
		.Flag = (char *[]) { "/usr/local/bin/aarch64-linux-android/aarch64-linux-android30-clang", "-O3", CAKE_CFLAGS, "-flto", "-static", NULL },
		.Path = "Build/Android/aarch64",
		.Name = "aarch64-android",
	},
	{
		.Flag = (char *[]) { "/usr/bin/aarch64-linux-gnu-gcc", "-O3", CAKE_CFLAGS, "-flto", "-static", "-s", NULL },
		.Path = "Build/Linux/aarch64",
		.Name = "aarch64-linux",
	},
	{
		.Flag = (char *[]) { "/usr/bin/gcc", "-O3", CAKE_CFLAGS, "-flto", "-static", "-s", NULL },
		.Path = "Build/Linux/x86_64",
		.Name = "x86_64-linux",
	},
	{
		.Flag = (char *[]) { "/usr/bin/gcc", "-O0", CAKE_CFLAGS, "-ggdb", NULL },
		.Path = "Build/Linux/x86_64-Debug",
		.Name = "x86_64-linux-debug",
	},
	{
		.Flag = (char *[]) { "/usr/bin/clang", "-O0", CAKE_CFLAGS, "-fsanitize=memory,undefined", NULL },
		.Path = "Build/Linux/x86_64-Asan",
		.Name = "x86_64-linux-asan",
	},
};

//+=============================================================================================================+
//| Limits.                                                                                                     |
//+=============================================================================================================+
enum {
	//+=====================================================================================================+
	//| Targets[].                                                                                          |
	//+=====================================================================================================+
	CAKE_MAX_TARGET = (sizeof(Targets) / sizeof(Targets[0])),

	//+=====================================================================================================+
	//| CakeInc[].                                                                                          |
	//+=====================================================================================================+
	CAKE_MAX_INC = ((sizeof(CakeInc) / sizeof(CakeInc[0])) - 1),

	//+=====================================================================================================+
	//| CakeSrc[].                                                                                          |
	//+=====================================================================================================+
	CAKE_MAX_SRC = ((sizeof(CakeSrc) / sizeof(CakeSrc[0])) - 1),

	//+=====================================================================================================+
	//| CakeExt[].                                                                                          |
	//+=====================================================================================================+
	CAKE_MAX_EXT = ((sizeof(CakeExt) / sizeof(CakeExt[0])) - 1),

	//+=====================================================================================================+
	//| CakeBin[].                                                                                          |
	//+=====================================================================================================+
	CAKE_MAX_BIN = ((sizeof(CakeBin) / sizeof(CakeBin[0])) - 1),

	//+=====================================================================================================+
	//| CakeTestInc[].                                                                                      |
	//+=====================================================================================================+
	CAKE_MAX_TESTINC = ((sizeof(CakeTestInc) / sizeof(CakeTestInc[0])) - 1),

	//+=====================================================================================================+
	//| CakeTestSrc[].                                                                                      |
	//+=====================================================================================================+
	CAKE_MAX_TESTSRC = ((sizeof(CakeTestSrc) / sizeof(CakeTestSrc[0])) - 1),

	//+=====================================================================================================+
	//| CakeTestExt[].                                                                                      |
	//+=====================================================================================================+
	CAKE_MAX_TESTEXT = ((sizeof(CakeTestExt) / sizeof(CakeTestExt[0])) - 1),

	//+=====================================================================================================+
	//| CakeTestBin[].                                                                                      |
	//+=====================================================================================================+
	CAKE_MAX_TESTBIN = ((sizeof(CakeTestBin) / sizeof(CakeTestBin[0])) - 1),

	//+=====================================================================================================+
	//| Spawn limit.                                                                                        |
	//+=====================================================================================================+
	CAKE_MAX_JOBS = 1000,
};

//+=============================================================================================================+
//| Parse --target argument.                                                                                    |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| - Parsed:                                                                                                   |
//|   The integer to store the parsed digits into. Parsed must be passed in as a non-NULL pointer.              |
//|                                                                                                             |
//| - Ptr:                                                                                                      |
//|   The argument to parse. Ptr must be passed in as a non-NULL pointer to a modifiable, NULL terminated       |
//|   string.                                                                                                   |
//|                                                                                                             |
//| - Len:                                                                                                      |
//|   The amount of bytes to parse in Ptr.                                                                      |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and on errors, this function will return a negative number that     |
//| corresponds to the detected error, i.e., -errno.                                                            |
//+=============================================================================================================+
static int CakeParseTarget__(uintmax_t *Parsed, char *Ptr, size_t Len) {
	for (size_t Index = 0; Index < CAKE_MAX_TARGET; Index += 1) {
		if (Len == strlen(Targets[Index].Name) && memcmp(Ptr, Targets[Index].Name, Len) == 0) {
			return *Parsed = Index, 0;
		}
	}

	return -EINVAL;
}

//+=============================================================================================================+
//| Appends the provided strings to Array, (re)allocating Array->Ptr as required.                               |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| - Array:                                                                                                    |
//|   The memory to append the strings into. Array must be passed in as a non-NULL pointer, Array->Cap must     |
//|   be 0 or < PTRDIFF_MAX and Array->Len must be 0 or < Array->Cap. Additionally, Array->Ptr is               |
//|   (re)allocated by this function and must be freed by the caller. Array is NULL terminated on success.      |
//|                                                                                                             |
//| - Args:                                                                                                     |
//|   The variable arguments list.                                                                              |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and on errors, this function will return a negative number that     |
//| corresponds to the detected error, i.e., -errno.                                                            |
//+=============================================================================================================+
static int CakeAppendStr__(struct CakeArray *Array, ... /* (char *) */) {
	va_list Args; size_t New = Array->Len + 1; for (va_start(Args, Array); va_arg(Args, char *) != NULL; New += 1) {} va_end(Args);

	if (New > Array->Cap) {
		int Error = BifrostMemAlloc(&Array->Ptr, &Array->Cap, sizeof(Array->Ptr[0]), (BIFROST_BUFSIZE > New * 2) ? BIFROST_BUFSIZE : New * 2, BIFROST_MEM_RALLOC);

		if (Error < 0) {
			return Error;
		}
	}

	for (va_start(Args, Array); (Array->Ptr[Array->Len] = va_arg(Args, char *)) != NULL; Array->Len += 1) {} return (va_end(Args)), 0;
}

//+=============================================================================================================+
//| Appends the strings in the provided string-arrays to Array, (re)allocating Array->Ptr as required.          |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| - Array:                                                                                                    |
//|   The memory to append the strings into. Array must be passed in as a non-NULL pointer, Array->Cap must     |
//|   be 0 or < PTRDIFF_MAX and Array->Len must be 0 or < Array->Cap. Additionally, Array->Ptr is               |
//|   (re)allocated by this function and must be freed by the caller. Array is NULL terminated on success.      |
//|                                                                                                             |
//| - Args:                                                                                                     |
//|   The variable arguments list.                                                                              |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and on errors, this function will return a negative number that     |
//| corresponds to the detected error, i.e., -errno.                                                            |
//+=============================================================================================================+
static int CakeAppendArr__(struct CakeArray *Array, ... /* (char *[]) */) {
	va_list Args; size_t New = 0; size_t Index = 0; char **Ptr = NULL; int Error = 0;

	for (va_start(Args, Array); (Ptr = va_arg(Args, char **)) != NULL; /* ( * .*) */) {
		for (Index = 0, New = Array->Len + 1; Ptr[Index] != NULL; New += 1, Index += 1);

		if (New > Array->Cap) {
			Error = BifrostMemAlloc(&Array->Ptr, &Array->Cap, sizeof(Array->Ptr[0]), (BIFROST_BUFSIZE > New * 2) ? BIFROST_BUFSIZE : New * 2, BIFROST_MEM_RALLOC);

			if (Error < 0) {
				return Error;
			}
		}

		for (Index = 0; (Array->Ptr[Array->Len] = Ptr[Index]) != NULL; Index += 1, Array->Len += 1);
	}

	return (va_end(Args)), 0;
}

//+=============================================================================================================+
//| Executes the specified program as a child process.                                                          |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| - Heap:                                                                                                     |
//|   The memory to use in this function. Heap must be passed in as a non-NULL pointer and Heap->Cap must be    |
//|   0 or < PTRDIFF_MAX. Additionally, Heap->Ptr is (re)allocated by this function and must be freed by the    |
//|   caller.                                                                                                   |
//|                                                                                                             |
//| - Array:                                                                                                    |
//|   The command line of the program to execute. Array must be passed in as a non-NULL pointer and Array->Ptr  |
//|   must contain a NULL terminated array of NUL terminated strings.                                           |
//|                                                                                                             |
//| - UserOpt:                                                                                                  |
//|   The structure containing the user specified options.                                                      |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return the Process ID of the child process on success, and on errors, this function      |
//| will return a negative number that corresponds to the detected error, i.e., -errno.                         |
//+=============================================================================================================+
static int CakeProcInit__(struct BifrostHeap *Heap, struct CakeArray *Array, struct CakeOpt *UserOpt) {
	if (UserOpt->Verbose == 1) {
		for (size_t Index = Heap->Len = 0; Index < Array->Len; Index += 1) {
			(void)BifrostHeapAppend(Heap, "%s%s%s", (Index == 0) ? "[INFO]: '" : "", Array->Ptr[Index], (Index + 1 == Array->Len) ? "'.\n" : " ");
		}

		(void)BifrostWrite(Heap->Ptr, Heap->Len, STDOUT_FILENO, 0);
	}

	return BifrostProcInit(Array->Ptr, NULL, NULL, &(struct BifrostStdio) { .Flag = BIFROST_STDIO_PARENT }, &(struct BifrostStdio) { .Flag = BIFROST_STDIO_PARENT }, &(struct BifrostStdio) { .Flag = BIFROST_STDIO_PARENT });
}

//+=============================================================================================================+
//| Waits on a child process spawned by CakeProcInit__().                                                       |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| - Pid:                                                                                                      |
//|   The process ID of the child process to wait for. Pid must refer to a valid child process spawned by       |
//|   CakeProcInit__().                                                                                         |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function has no return value. Invalid function parameters or execution failures will cause this        |
//| function to exit(3).                                                                                        |
//+=============================================================================================================+
static void CakeProcWait__(struct BifrostHeap *Heap, int Pid) {
	int Error = BifrostProcWait(Pid);

	if (Error < 0) {
		(void)BifrostHeapWrite(Heap, STDERR_FILENO, 0, "%s: Failed to wait for child process: %s.\n", CAKE, strerror(-Error));
		exit(EXIT_FAILURE);
	}

	if (Error != 0) {
		(void)BifrostHeapWrite(Heap, STDERR_FILENO, 0, "%s: Child process exited (error code %d).\n", CAKE, Error);
		exit(EXIT_FAILURE);
	}
}

//+=============================================================================================================+
//| Compiles all the files provided for the specified target.                                                   |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| - Stack:                                                                                                    |
//|   The memory to use in this function. Stack must be passed in as an array of BifrostHeap structures in      |
//|   which the following are conserved: Stack[..] must be non-NULL, Stack[..].Cap must be 0 or < PTRDIFF_MAX   |
//|   and Stack[..].Ptr must be freed by the caller.                                                            |
//|                                                                                                             |
//| - Array:                                                                                                    |
//|   The memory to use in the function. Array must be passed in as a non-NULL pointer, Array->Cap must         |
//|   be 0 or < PTRDIFF_MAX and Array->Len must be 0 or < Array->Cap. Additionally, Array->Ptr is               |
//|   (re)allocated by this function and must be freed by the caller.                                           |
//|                                                                                                             |
//| - DirFd:                                                                                                    |
//|   The file descriptor of the build directory. DirFd must refer to a valid file descriptor opened with the   |
//|   the relevant open flags. DirFd must be closed by the caller.                                              |
//|                                                                                                             |
//| - Target:                                                                                                   |
//|   The structure containing the compile target.                                                              |
//|                                                                                                             |
//| - UserOpt:                                                                                                  |
//|   The structure containing the user specified options.                                                      |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return one of the CAKE_EXIT_* constants.                                                 |
//+=============================================================================================================+
static int CakeCompile__(struct BifrostHeap Stack[], struct CakeArray *Array, int DirFd, struct CakeTarget Target, struct CakeOpt UserOpt) {
	int Error = CakeAppendArr__((Array->Len = 0, Array), Target.Flag, (char **)NULL);

	if (Error < 0) {
		(void)BifrostHeapWrite(&Stack[0], STDERR_FILENO, 0, "%s: Failed to construct compiler arguments: %s.\n", CAKE, strerror(-Error));
		return CAKE_EXIT_FAILURE;
	}

	// Include files.
	{
		char **TmpArray[] = { CakeInc, CakeTestInc };

		for (size_t Outer = 0, Max = (UserOpt.Test == 0) ? 1 : 2; Outer < Max; Outer += 1) {
			for (size_t Inner = 0; TmpArray[Outer][Inner] != NULL; Inner += 1) {
				Error = CakeAppendStr__(Array, "-I", TmpArray[Outer][Inner], (char *)NULL);

				if (Error < 0) {
					(void)BifrostHeapWrite(&Stack[0], STDERR_FILENO, 0, "%s: Failed to append include flags: %s.\n", CAKE, strerror(-Error));
					return CAKE_EXIT_FAILURE;
				}
			}
		}
	}

	const char *Overview = "Overview.txt";

	// Source files.
	{
		int OutFd = BifrostOpenat(&Stack[0], DirFd, Overview, O_WRONLY | O_CREAT | O_TRUNC | O_NOFOLLOW, S_IRUSR | S_IWUSR | S_IRGRP | S_IROTH, 0);

		if (OutFd < 0) {
			(void)BifrostHeapWrite(&Stack[0], STDERR_FILENO, 0, "%s: Failed to open '%s' in '%s': %s.\n", CAKE, Overview, Target.Path, strerror(-Error));
			return CAKE_EXIT_FAILURE;
		}

		size_t ArrLen = Array->Len; size_t JobIndex = 0; int Proc[CAKE_MAX_JOBS] = { 0 }; int SrcFd = 0;

		struct stat DstStat = { 0 };
		struct stat SrcStat = { 0 };

		struct CakeSource *TmpArray[] = { CakeSrc, CakeTestSrc };

		for (size_t Outer = 0, Max = (UserOpt.Test == 0) ? 1 : 2; Outer < Max; Outer += 1) {
			for (size_t Inner = 0; TmpArray[Outer][Inner].Src != NULL; Inner += 1) {
				Error = BifrostHeapWrite((Stack[1].Len = 0, &Stack[1]), OutFd, 0, "%s%s%s ", Target.Path, BIFROST_PATHSEP, TmpArray[Outer][Inner].Bin);

				if (Error < 0) {
					(void)BifrostHeapWrite(&Stack[0], STDERR_FILENO, 0, "%s: Failed to write overview entry for '%s': %s.\n", CAKE, TmpArray[Outer][Inner].Src, strerror(-Error));
					return close(OutFd), CAKE_EXIT_FAILURE;
				}

				Stack[1].Ptr[Stack[1].Len -= 1] = '\0';

				if (fstatat(DirFd, TmpArray[Outer][Inner].Bin, &DstStat, AT_SYMLINK_NOFOLLOW) < 0) {
					if (errno == ENOENT) {
						goto ResumeCompilation;
					}

					(void)BifrostHeapWrite(&Stack[0], STDERR_FILENO, 0, "%s: Failed to stat target file '%s': %s.\n", CAKE, Stack[1].Ptr, strerror(errno));
					return close(OutFd), CAKE_EXIT_FAILURE;
				}

				SrcFd = BifrostOpen(&Stack[0], TmpArray[Outer][Inner].Src, O_RDONLY, 0, 0);

				if (SrcFd < 0) {
					(void)BifrostHeapWrite(&Stack[0], STDERR_FILENO, 0, "%s: Failed to open source file '%s': %s.\n", CAKE, TmpArray[Outer][Inner].Src, strerror(-SrcFd));
					return close(OutFd), CAKE_EXIT_FAILURE;
				}

				if (fstat(SrcFd, &SrcStat) < 0) {
					(void)BifrostHeapWrite(&Stack[0], STDERR_FILENO, 0, "%s: Failed to stat source file '%s': %s.\n", CAKE, TmpArray[Outer][Inner].Src, strerror(errno));
					return close(SrcFd), close(OutFd), CAKE_EXIT_FAILURE;
				}

				(void)close(SrcFd);

				if (SrcStat.st_mtime > DstStat.st_mtime) {
				ResumeCompilation:
					Error = CakeAppendStr__((Array->Len = ArrLen, Array), TmpArray[Outer][Inner].Src, "-o", Stack[1].Ptr, "-c", (char *)NULL);

					if (Error < 0) {
						(void)BifrostHeapWrite(&Stack[0], STDERR_FILENO, 0, "%s: Failed to append compiler output flags: %s.\n", CAKE, strerror(-Error));
						return close(OutFd), CAKE_EXIT_FAILURE;
					}

					if ((Proc[JobIndex] = CakeProcInit__(&Stack[0], Array, &UserOpt)) < 0) {
						(void)BifrostHeapWrite(&Stack[0], STDERR_FILENO, 0, "%s: Failed to spawn child process: %s.\n", CAKE, strerror(-Proc[JobIndex]));
						exit(CAKE_EXIT_FAILURE);
					}

					if ((JobIndex += 1) == UserOpt.Job.Val) {
						for (/*(*. * ) */; JobIndex > 0; CakeProcWait__(&Stack[0], Proc[JobIndex -= 1]));
					}
				}
			}
		}

		(void)close(OutFd), Array->Ptr[Array->Len = ArrLen] = NULL; for (/*(*. * ) */; JobIndex > 0; CakeProcWait__(&Stack[0], Proc[JobIndex -= 1]));
	}

	// Binary files.
	{
		Error = BifrostHeapAppend((Stack[1].Len = 0, &Stack[1]), "@%s%s%s", Target.Path, BIFROST_PATHSEP, Overview);

		if (Error < 0) {
			(void)BifrostHeapWrite(&Stack[0], STDERR_FILENO, 0, "%s: Failed to construct overview compiler flag: %s.\n", CAKE, strerror(-Error));
			return CAKE_EXIT_FAILURE;
		}

		size_t ArrLen = Array->Len; size_t JobIndex = 0; int Proc[CAKE_MAX_JOBS] = { 0 }; struct CakeSource *TmpArray[] = { CakeBin, CakeTestBin };

		for (size_t Outer = 0, Max = (UserOpt.Test == 0) ? 1 : 2; Outer < Max; Outer += 1) {
			for (size_t Inner = 0; TmpArray[Outer][Inner].Src != NULL; Inner += 1) {
				Error = BifrostHeapAppend((Stack[2].Len = 0, &Stack[2]), "%s%s%s", Target.Path, BIFROST_PATHSEP, TmpArray[Outer][Inner].Bin);

				if (Error < 0) {
					(void)BifrostHeapWrite(&Stack[0], STDERR_FILENO, 0, "%s: Failed to construct output path for '%s': %s.\n", CAKE, TmpArray[Outer][Inner].Src, strerror(-Error));
					return CAKE_EXIT_FAILURE;
				}

				Error = CakeAppendStr__((Array->Len = ArrLen, Array), TmpArray[Outer][Inner].Src, "-o", Stack[2].Ptr, "-Wl,--start-group", Stack[1].Ptr, (char *)NULL);

				if (Error == 0) {
					Error = CakeAppendArr__(Array, CakeExt, (UserOpt.Test == 1) ? CakeTestExt : (char *[]) { NULL }, (char *[]) { "-Wl,--end-group", NULL }, (char **)NULL);
				}

				if (Error < 0) {
					(void)BifrostHeapWrite(&Stack[0], STDERR_FILENO, 0, "%s: Failed to append linker flags: %s.\n", CAKE, strerror(-Error));
					return CAKE_EXIT_FAILURE;
				}

				if ((Proc[JobIndex] = CakeProcInit__(&Stack[0], Array, &UserOpt)) < 0) {
					(void)BifrostHeapWrite(&Stack[0], STDERR_FILENO, 0, "%s: Failed to spawn child process: %s.\n", CAKE, strerror(-Proc[JobIndex]));
					exit(CAKE_EXIT_FAILURE);
				}

				if ((JobIndex += 1) == UserOpt.Job.Val) {
					for (/*(*. * ) */; JobIndex > 0; CakeProcWait__(&Stack[0], Proc[JobIndex -= 1]));
				}
			}
		}

		Array->Ptr[Array->Len = ArrLen] = NULL; for (/*(*. * ) */; JobIndex > 0; CakeProcWait__(&Stack[0], Proc[JobIndex -= 1]));
	}

	return CAKE_EXIT_SUCCESS;
}

//+=============================================================================================================+
//| Main function / entry point for Cake.                                                                       |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| - Stack:                                                                                                    |
//|   The memory to use in this function. Stack must be passed in as an array of BifrostHeap structures in      |
//|   which the following are conserved: Stack[..] must be non-NULL, Stack[..].Cap must be 0 or < PTRDIFF_MAX   |
//|   and Stack[..].Ptr must be freed by the caller.                                                            |
//|                                                                                                             |
//| - Argv:                                                                                                     |
//|   The array containing the command line arguments to parse. Argv must be passed in as a non-NULL pointer    |
//|   to a NULL terminated array of modifiable, NUL terminated strings.                                         |
//|                                                                                                             |
//| - Argc:                                                                                                     |
//|   The total number of objects stored in Argv.                                                               |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return one of the CAKE_EXIT_* constants.                                                 |
//+=============================================================================================================+
static int CakeMain__(struct BifrostHeap Stack[], int Argc, char *Argv[]) {
	struct ApolloOpt OptList[] = {
		{
			.LngOpt = "--build-test",
			.ShtOpt = "-B",
			.Ident  = 'B',
			.HasArg = APOLLO_ARG_NOOPTARG,
		},
		{
			.LngOpt = "--force-rebuild",
			.ShtOpt = "-f",
			.Ident  = 'f',
			.HasArg = APOLLO_ARG_NOOPTARG,
		},
		{
			.LngOpt = "--help",
			.ShtOpt = "-h",
			.Ident  = 'h',
			.HasArg = APOLLO_ARG_NOOPTARG,
		},
		{
			.LngOpt = "--jobs",
			.ShtOpt = "-j",
			.Ident  = 'j',
			.HasArg = APOLLO_ARG_OPTIONAL,
		},
		{
			.LngOpt = "--target",
			.ShtOpt = "-t",
			.Ident  = 't',
			.HasArg = APOLLO_ARG_REQUIRED,
		},
		{
			.LngOpt = "--verbose",
			.ShtOpt = "-v",
			.Ident  = 'v',
			.HasArg = APOLLO_ARG_NOOPTARG,
		},
		{
			.LngOpt = "--version",
			.ShtOpt = "-V",
			.Ident  = 'V',
			.HasArg = APOLLO_ARG_NOOPTARG,
		},
	};

	struct ApolloOptRes OptRes = { 0 };
	int Error = 0;

	struct CakeOpt UserOpt = { 0 };

	for (uintmax_t Parsed = 0; /* (* ~ *) */; /* ( * .*) */) {
		switch (ApolloParseOpt(&OptRes, Argv, Argc, OptList, sizeof(OptList) / sizeof(OptList[0]), 0)) {
			case 0:
				break;

			case APOLLO_EXIT_NOFAILURE:
				goto ResumeFunction;

			case APOLLO_EXIT_INVLNGOPT:
				(void)BifrostHeapWrite(&Stack[0], STDERR_FILENO, 0, "%s: Unrecognized option '%s'.\n", CAKE, OptRes.Option);
				return CAKE_EXIT_CLERROR;

			case APOLLO_EXIT_INVSHTOPT:
				(void)BifrostHeapWrite(&Stack[0], STDERR_FILENO, 0, "%s: Invalid option -- '%s'.\n", CAKE, &OptRes.Option[1]);
				return CAKE_EXIT_CLERROR;

			case APOLLO_EXIT_MISOPTARG:
				(void)BifrostHeapWrite(&Stack[0], STDERR_FILENO, 0, "%s: An argument is required for '%s' but none was supplied.\n", CAKE, OptRes.Option);
				return CAKE_EXIT_CLERROR;

			case APOLLO_EXIT_INVOPTARG:
				(void)BifrostHeapWrite(&Stack[0], STDERR_FILENO, 0, "%s: '%s' does not accept any arguments but '%s' was supplied.\n", CAKE, OptRes.Option, OptRes.OptArg);
				return CAKE_EXIT_CLERROR;

			default:
				(void)BifrostHeapWrite(&Stack[0], STDERR_FILENO, 0, "%s: Fatal error: API precondition violation detected.\n", CAKE);
				return CAKE_EXIT_FAILURE;
		}

		switch (OptRes.Ident) {
			case 'B':
				UserOpt.Test = 1;
				break;

			case 'f':
				UserOpt.Force = 1;
				break;

			case 'h':
				UserOpt.Help = 1;
				break;

			case 'j':
				if (UserOpt.Job.Opt != NULL && strcmp(UserOpt.Job.Arg, OptRes.OptArg) != 0) {
					(void)BifrostHeapWrite(&Stack[0], STDERR_FILENO, 0, "%s: Cannot proceed: '%s:%s' conflicts with previous directive '%s:%s'.\n", CAKE, OptRes.Option, OptRes.OptArg, UserOpt.Job.Opt, UserOpt.Job.Arg);
					return CAKE_EXIT_FAILURE;
				}

				if (OptRes.OptArg[0] == '\0' || (Error = BifrostParseInt(OptRes.OptArg, &Parsed, 1, CAKE_MAX_JOBS, 10)) == 0) {
					UserOpt.Job.Opt = OptRes.Option, UserOpt.Job.Arg = OptRes.OptArg, UserOpt.Job.Val = (OptRes.OptArg[0] == '\0') ? CAKE_MAX_JOBS : (size_t)Parsed;
					break;
				}

				(void)BifrostHeapWrite(&Stack[0], STDERR_FILENO, 0, "%s: Failed to parse directive '%s:%s': %s.\n", CAKE, OptRes.Option, OptRes.OptArg, strerror(-Error));
				return CAKE_EXIT_FAILURE;

			case 't':
				if (UserOpt.Target.Opt != NULL && strcmp(UserOpt.Target.Arg, OptRes.OptArg) != 0) {
					(void)BifrostHeapWrite(&Stack[0], STDERR_FILENO, 0, "%s: Cannot proceed: '%s:%s' conflicts with previous directive '%s:%s'.\n", CAKE, OptRes.Option, OptRes.OptArg, UserOpt.Target.Opt, UserOpt.Target.Arg);
					return CAKE_EXIT_FAILURE;
				}

				Error = CakeParseTarget__(&Parsed, OptRes.OptArg, strlen(OptRes.OptArg));

				if (Error == 0) {
					UserOpt.Target.Opt = OptRes.Option, UserOpt.Target.Arg = OptRes.OptArg, UserOpt.Target.Val = (size_t)Parsed;
					break;
				}

				(void)BifrostHeapWrite(&Stack[0], STDERR_FILENO, 0, "%s: Failed to parse directive '%s:%s': %s.\n", CAKE, OptRes.Option, OptRes.OptArg, strerror(-Error));
				return CAKE_EXIT_FAILURE;

			case 'V':
				UserOpt.Info = 1;
				break;

			case 'v':
				UserOpt.Verbose = 1;
				break;

			default:
				(void)BifrostHeapWrite(&Stack[0], STDERR_FILENO, 0, "%s: Fatal error: Unhandled registered option '%s'.\n", CAKE, OptRes.Option);
				return CAKE_EXIT_FAILURE;
		}
	}

ResumeFunction:
	if (UserOpt.Help == 1) {
		(void)BifrostWrite(CakeHelp, sizeof(CakeHelp) - 1, STDOUT_FILENO, 0);
		return CAKE_EXIT_SUCCESS;
	}

	if (UserOpt.Info == 1) {
		(void)BifrostWrite(CakeInfo, sizeof(CakeInfo) - 1, STDOUT_FILENO, 0);
		return CAKE_EXIT_SUCCESS;
	}

	if (UserOpt.Job.Arg == NULL) {
		(void)BifrostHeapWrite(&Stack[0], STDERR_FILENO, 0, "%s: Cannot proceed. The '--job' option was not specified.\n", CAKE);
		return CAKE_EXIT_FAILURE;
	}

	if (UserOpt.Target.Arg == NULL) {
		(void)BifrostHeapWrite(&Stack[0], STDERR_FILENO, 0, "%s: Cannot proceed. The '--target' option was not specified.\n", CAKE);
		return CAKE_EXIT_FAILURE;
	}

	struct CakeTarget Target = Targets[UserOpt.Target.Val];

	if (UserOpt.Force == 1) {
		Error = BifrostRemove(&Stack[0], Target.Path, BIFROST_PATH_REMOVEALL);

		if (Error < 0 && Error != -ENOENT) {
			(void)BifrostHeapWrite(&Stack[0], STDERR_FILENO, 0, "%s: Failed to remove build directory '%s': %s.\n", CAKE, Target.Path, strerror(-Error));
			return CAKE_EXIT_FAILURE;
		}
	}

	Error = BifrostCreateDir(&Stack[0], Target.Path, S_IRWXU | S_IRGRP | S_IXGRP | S_IROTH | S_IXOTH, BIFROST_PATH_CREATEALL);

	if (Error < 0 && Error != -EEXIST) {
		(void)BifrostHeapWrite(&Stack[0], STDERR_FILENO, 0, "%s: Failed to create build directory '%s': %s.\n", CAKE, Target.Path, strerror(-Error));
		return CAKE_EXIT_FAILURE;
	}

	int DirFd = BifrostOpen(&Stack[0], Target.Path, O_RDONLY | O_DIRECTORY | O_NONBLOCK, 0, 0);

	if (DirFd < 0) {
		(void)BifrostHeapWrite(&Stack[0], STDERR_FILENO, 0, "%s: Failed to open build directory '%s': %s.\n", CAKE, Target.Path, strerror(-DirFd));
		return CAKE_EXIT_FAILURE;
	}

	struct CakeArray Array = { 0 }; return Error = CakeCompile__(Stack, &Array, DirFd, Target, UserOpt), close(DirFd), BifrostMemFree(Array.Ptr, Array.Cap, sizeof(Array.Ptr[0]), 0), Error;
}

int main(int Argc, char *Argv[]) {
	struct BifrostHeap Stack[] = {
		{
			.Ptr = NULL,
			.Len = 0,
			.Cap = 0,
		},
		{
			.Ptr = NULL,
			.Len = 0,
			.Cap = 0,
		},
		{
			.Ptr = NULL,
			.Len = 0,
			.Cap = 0,
		},
	};

	Argc = CakeMain__(Stack, Argc, Argv);

	for (size_t Index = 0; Index < sizeof(Stack) / sizeof(Stack[0]); Index += 1) {
		BifrostMemFree(Stack[Index].Ptr, Stack[Index].Cap, 1, BIFROST_MEM_ZEROED);
	}

	return Argc;
}
