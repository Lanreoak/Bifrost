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

#include <Apollo.h>
#include <Bifrost.h>
#include <errno.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>

//+=============================================================================================================+
//| Version guards.                                                                                             |
//+=============================================================================================================+
#if (APOLLO_VERSION != 20260510L)
	#error "Only libApollo version 2026.05.10 is currently supported."
#endif

#if (BIFROST_VERSION != 20260510L)
	#error "Only libBifrost version 2026.05.10 is currently supported."
#endif

//+=============================================================================================================+
//| Program information.                                                                                        |
//+=============================================================================================================+
#define PROGRAM "Cake"
#define VERSION "2026.05.10"

//+=============================================================================================================+
//| The directory to store all the compiled objects into.                                                       |
//+=============================================================================================================+
#define BUILD_DIR "Build"

//+=============================================================================================================+
//| The filename of the static lib .a file to create.                                                           |
//+=============================================================================================================+
#define STATIC_LIB BUILD_DIR "/libBifrost.a"

//+=============================================================================================================+
//| Compiler.                                                                                                   |
//+=============================================================================================================+
#define COMPILER "/usr/bin/gcc"
// #define COMPILER "/usr/bin/clang", "-fsanitize=memory,undefined"
// #define COMPILER "/usr/bin/x86_64-w64-mingw32-gcc", "-static"
// #define COMPILER "/usr/local/bin/aarch64-linux-android/aarch64-linux-android35-clang"

//+=============================================================================================================+
//| Archive.                                                                                                    |
//+=============================================================================================================+
#define ARCHIVE "/usr/bin/ar"

//+=============================================================================================================+
//| Compiler flags.                                                                                             |
//+=============================================================================================================+
#define FLAGS													\
	"-ggdb",												\
	"-O3",													\
	"-std=c99",												\
	"-Wall",												\
	"-Wextra",												\
	"-Wpedantic",												\
	"-Wswitch-enum",											\
	"-Wvla",												\
	"-Wshadow",												\
	"-Winline",												\
	"-IInclude"

//+=============================================================================================================+
//| Usage information.                                                                                          |
//+=============================================================================================================+
static const char Help[] = {
	PROGRAM " - Build tool for libBifrost.\n\n"
	"Usage:\n"
	"    " PROGRAM " [OPTION]\n\n"
	"Options:\n"
	"    -h, --help\n"
	"          Display this help message and exit.\n\n"
	"    -t, --test\n"
	"          Build libBifrost and the test binaries specified in TestFiles[].\n\n"
	"    -V, --version\n"
	"          Display the version and license information of this program and exit.\n\n"
	"Send your bug reports to /dev/null.\n"
};

//+=============================================================================================================+
//| Version information.                                                                                        |
//+=============================================================================================================+
static const char Version[] = {
	PROGRAM " " VERSION "\n"
	"Copyright (C) 2026, Kolade Ayomide.\n"
	"License GPLv3+: GNU GPL version 3 or later <https://www.gnu.org/licenses/gpl.html>.\n"
	"This is free software: you are free to change and redistribute it.\n"
	"There is NO WARRANTY, to the extent permitted by law.\n\n"
	"Written by Kolade Ayomide.\n"
};

//+=============================================================================================================+
//| Dynamic array of command line arguments.                                                                    |
//+=============================================================================================================+
struct Array {
	//+=====================================================================================================+
	//| The array.                                                                                          |
	//+=====================================================================================================+
	char **Ptr;

	//+=====================================================================================================+
	//| The amount of objects in Ptr.                                                                       |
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
struct UserOpt {
	//+=====================================================================================================+
	//| '--test' / '-t'.                                                                                    |
	//+=====================================================================================================+
	int BuildTest;
};

//+=============================================================================================================+
//| Source files.                                                                                               |
//+=============================================================================================================+
struct SrcBin {
	//+=====================================================================================================+
	//| The source file.                                                                                    |
	//+=====================================================================================================+
	const char *Src;

	//+=====================================================================================================+
	//| The corresponding binary.                                                                           |
	//+=====================================================================================================+
	const char *Bin;
};

//+=============================================================================================================+
//| Source files.                                                                                               |
//+=============================================================================================================+
static struct SrcBin Library[] = {
	{
		.Src = "Source/Create.c",
		.Bin = BUILD_DIR "/Create.o"
	},
	{
		.Src = "Source/Error.c",
		.Bin = BUILD_DIR "/Error.o"
	},
	{
		.Src = "Source/Heap.c",
		.Bin = BUILD_DIR "/Heap.o"
	},
	{
		.Src = "Source/Memory.c",
		.Bin = BUILD_DIR "/Memory.o"
	},
	{
		.Src = "Source/Normalize.c",
		.Bin = BUILD_DIR "/Normalize.o"
	},
	{
		.Src = "Source/ParseInt.c",
		.Bin = BUILD_DIR "/ParseInt.o"
	},
	{
		.Src = "Source/Proc.c",
		.Bin = BUILD_DIR "/Proc.o"
	},
	{
		.Src = "Source/Read.c",
		.Bin = BUILD_DIR "/Read.o"
	},
	{
		.Src = "Source/Remove.c",
		.Bin = BUILD_DIR "/Remove.o"
	},
	{
		.Src = "Source/TestBin.c",
		.Bin = BUILD_DIR "/TestBin.o"
	},
	{
		.Src = "Source/Write.c",
		.Bin = BUILD_DIR "/Write.o"
	},
};

//+=============================================================================================================+
//| Test source files.                                                                                          |
//+=============================================================================================================+
static struct SrcBin TestFiles[] = {
	{
		.Src = "Test/Source/Create.c",
		.Bin = BUILD_DIR "/Create",
	},
	{
		.Src = "Test/Source/Error.c",
		.Bin = BUILD_DIR "/Error",
	},
	{
		.Src = "Test/Source/Fread.c",
		.Bin = BUILD_DIR "/Fread",
	},
	{
		.Src = "Test/Source/Fwrite.c",
		.Bin = BUILD_DIR "/Fwrite",
	},
	{
		.Src = "Test/Source/HeapAppend.c",
		.Bin = BUILD_DIR "/HeapAppend",
	},
	{
		.Src = "Test/Source/HeapFwrite.c",
		.Bin = BUILD_DIR "/HeapFwrite",
	},
	{
		.Src = "Test/Source/HeapWrite.c",
		.Bin = BUILD_DIR "/HeapWrite",
	},
	{
		.Src = "Test/Source/Memory.c",
		.Bin = BUILD_DIR "/Memory",
	},
	{
		.Src = "Test/Source/Normalize.c",
		.Bin = BUILD_DIR "/Normalize",
	},
	{
		.Src = "Test/Source/ParseInt.c",
		.Bin = BUILD_DIR "/ParseInt",
	},
	{
		.Src = "Test/Source/Proc.c",
		.Bin = BUILD_DIR "/Proc",
	},
	{
		.Src = "Test/Source/Read.c",
		.Bin = BUILD_DIR "/Read",
	},
	{
		.Src = "Test/Source/Remove.c",
		.Bin = BUILD_DIR "/Remove",
	},
	{
		.Src = "Test/Source/Write.c",
		.Bin = BUILD_DIR "/Write",
	},
};

static int ArrayAppend__(struct Array *Array, ...) {
	int Error = 0;

	va_list Args; va_start(Args, Array);
		size_t New = Array->Len + 1;

		while (va_arg(Args, char *) != NULL) {
			New += 1;
		}

		if ((New = BIFROST_MAX(New, BIFROST_BUFSIZE)) > Array->Cap) {
			Error = BifrostMemAlloc((void **)&Array->Ptr, &Array->Cap, sizeof(Array->Ptr[0]), BIFROST_MAX(New, Array->Cap * 2), BIFROST_MEM_RALLOC);
		}
	va_end(Args);

	if (Error == 0) {
		va_start(Args, Array);
			while ((Array->Ptr[Array->Len] = va_arg(Args, char *)) != NULL) {
				Array->Len += 1;
			}
		va_end(Args);
	}

	return Error;
}

static intptr_t RunProcess__(struct BifrostHeap *Heap, struct Array *Array) {
	intptr_t Error = 0;

	for (size_t Index = Heap->Len = 0; Index < Array->Len; Index += 1) {
		if ((Error = BifrostHeapAppend(Heap, "%s%s%s", (Index == 0) ? "[INFO]: '" : "", Array->Ptr[Index], (Index + 1 == Array->Len) ? "'\n" : " ")) < 0) {
			return Error;
		}

		if (Index + 1 == Array->Len) {
			(void)BifrostWrite(Heap->Ptr, Heap->Len, STDOUT_FILENO, 0);
		}
	}

	int StdInp = -1;
	return ((Error = BifrostProcInit(Array->Ptr, &StdInp, NULL, NULL)) < 0) ? Error : ((void)close(StdInp), Error);
}

static int EndProcess__(struct BifrostHeap *Heap, intptr_t Pid) {
	int Error = 0;

	if ((Error = BifrostProcWait(Pid)) < 0) {
		(void)BifrostHeapWrite(Heap, STDERR_FILENO, 0, "%s: Failed to wait for child process: %s\n", PROGRAM, strerror(-Error));
		return Error;
	}

	if (Error != 0) {
		(void)BifrostHeapWrite(Heap, STDERR_FILENO, 0, "%s: Child process exited (error code %d)\n", PROGRAM, Error);
	}

	return Error;
}

static int BuildStaticLib__(struct BifrostHeap *Heap, struct Array *Array) {
	intptr_t Procs[BIFROST_ARRLEN(Library)] = { 0 };
	intptr_t Error = 0;

	for (size_t Index = 0, FileCount = BIFROST_ARRLEN(Library); Index < FileCount; Index += 1) {
		Error = ArrayAppend__((Array->Len = 0, Array), COMPILER, FLAGS, "-c", Library[Index].Src, "-o", Library[Index].Bin, (char *)NULL);

		if (Error < 0 || (Error = RunProcess__(Heap, Array)) < 0) {
			(void)BifrostHeapWrite(Heap, STDERR_FILENO, 0, "%s: Failed to spawn child process: %s\n", PROGRAM, strerror((int)-Error));
			return Error;
		}

		Procs[Index] = Error;
	}

	for (size_t Index = 0, FileCount = BIFROST_ARRLEN(Library); Index < FileCount; Index += 1) {
		if ((Error = EndProcess__(Heap, Procs[Index])) != 0) {
			return Error;
		}
	}

	for (size_t Index = 0, FileCount = BIFROST_ARRLEN(Library); Index < FileCount; Index += 1) {
		Error = (Index == 0) ? ArrayAppend__((Array->Len = 0, Array), ARCHIVE, "rcs", STATIC_LIB, Library[Index].Bin, (char *)NULL) : ArrayAppend__(Array, Library[Index].Bin, (char *)NULL);

		if (Error < 0) {
			(void)BifrostHeapWrite(Heap, STDERR_FILENO, 0, "%s: Failed to build ar arguments: %s\n", PROGRAM, strerror((int)-Error));
			return Error;
		}
	}

	if ((Error = RunProcess__(Heap, Array)) < 0) {
		(void)BifrostHeapWrite(Heap, STDERR_FILENO, 0, "%s: Failed to spawn child process: %s\n", PROGRAM, strerror((int)-Error));
		return Error;
	}

	return EndProcess__(Heap, Error);
}

static int BuildBin__(struct BifrostHeap *Heap, struct Array *Array, intptr_t Procs[], struct SrcBin Files[], size_t FileCount) {
	intptr_t Error = 0;

	for (size_t Index = 0; Index < FileCount; Index += 1) {
		Error = ArrayAppend__((Array->Len = 0, Array), COMPILER, FLAGS, Files[Index].Src, "-o", Files[Index].Bin, STATIC_LIB, (char *)NULL);

		if (Error < 0 || (Error = RunProcess__(Heap, Array)) < 0) {
			(void)BifrostHeapWrite(Heap, STDERR_FILENO, 0, "%s: Failed to spawn child process: %s\n", PROGRAM, strerror((int)-Error));
			return Error;
		}

		Procs[Index] = Error;
	}

	for (size_t Index = 0; Index < FileCount; Index += 1) {
		if ((Error = EndProcess__(Heap, Procs[Index])) != 0) {
			return Error;
		}
	}

	return Error;
}

static int Build__(struct BifrostHeap *Heap, struct Array *Array, struct UserOpt UserOpt) {
	int Error = 0;

	if (((Error = BifrostRemove(Heap, BUILD_DIR, BIFROST_PATH_REMOVEALL)) < 0 && Error != -ENOENT) || (Error = BifrostCreateDir(Heap, BUILD_DIR, 0755, BIFROST_PATH_CREATEALL)) < 0) {
		(void)BifrostHeapWrite(Heap, STDERR_FILENO, 0, "%s: Failed to create build directory '%s': %s\n", PROGRAM, BUILD_DIR, strerror(-Error));
		return EXIT_FAILURE;
	}

	if ((Error = BuildStaticLib__(Heap, Array)) != 0) {
		return Error;
	}

	if (UserOpt.BuildTest == 1) {
		intptr_t Procs[BIFROST_ARRLEN(TestFiles)] = { 0 };

		if ((Error = BuildBin__(Heap, Array, Procs, TestFiles, BIFROST_ARRLEN(TestFiles))) != 0) {
			return Error;
		}
	}

	return EXIT_SUCCESS;
}

static int BuildMain__(struct BifrostHeap *Heap, int Argc, char *Argv[]) {
	struct ApolloOpt OptList[] = {
		{
			.LngOpt = "--help",
			.ShtOpt = "-h",
			.Ident  = 'h',
			.HasArg = APOLLO_ARG_NOOPTARG,
		},
		{
			.LngOpt = "--test",
			.ShtOpt = "-t",
			.Ident  = 't',
			.HasArg = APOLLO_ARG_NOOPTARG,
		},
		{
			.LngOpt = "--version",
			.ShtOpt = "-V",
			.Ident  = 'V',
			.HasArg = APOLLO_ARG_NOOPTARG,
		},
	};

	struct Apollo Apollo = { 0 };
	int Error = 0;

	struct UserOpt UserOpt = { 0 };

	while ((Error = ApolloParseOpt(Argc, Argv, &Apollo, OptList, APOLLO_ARRLEN(OptList), 0)) == 0) {
		switch (Apollo.Ident) {
			case 'h':
				return BifrostWrite(Help, BIFROST_ARRLEN(Help) - 1, STDOUT_FILENO, 0);

			case 't':
				UserOpt.BuildTest = 1;
				break;

			case 'V':
				return BifrostWrite(Version, BIFROST_ARRLEN(Version) - 1, STDOUT_FILENO, 0);

			default:
				(void)BifrostHeapWrite(Heap, STDERR_FILENO, 0, "%s: Fatal error: Unhandled Option '%s'\n", PROGRAM, Apollo.Option);
				return EXIT_FAILURE;
		}
	}

	switch (Error) {
		case APOLLO_EXIT_NOFAILURE:
			break;

		case APOLLO_EXIT_INVLNGOPT:
			(void)BifrostHeapWrite(Heap, STDERR_FILENO, 0, "%s: Unrecognized option '%s'\n", PROGRAM, Apollo.Option);
			return 2;

		case APOLLO_EXIT_INVSHTOPT:
			(void)BifrostHeapWrite(Heap, STDERR_FILENO, 0, "%s: Invalid option -- '%s'\n", PROGRAM, &Apollo.Option[1]);
			return 2;

		case APOLLO_EXIT_MISOPTARG:
			(void)BifrostHeapWrite(Heap, STDERR_FILENO, 0, "%s: An argument is required for '%s' but none was supplied\n", PROGRAM, Apollo.Option);
			return 2;

		case APOLLO_EXIT_INVOPTARG:
			(void)BifrostHeapWrite(Heap, STDERR_FILENO, 0, "%s: '%s' does not accept any arguments but '%s' was supplied\n", PROGRAM, Apollo.Option, Apollo.OptArg);
			return 2;

		case APOLLO_EXIT_VIOLATION:
		default:
			(void)BifrostHeapWrite(Heap, STDERR_FILENO, 0, "%s: Fatal error: API precondition violation\n", PROGRAM);
			return 2;
	}

	if (Apollo.PosLen != 0) {
		(void)BifrostHeapWrite(Heap, STDERR_FILENO, 0, "%s: Unexpected argument '%s'\n", PROGRAM, Apollo.PosArg[0]);
		return EXIT_FAILURE;
	}

	struct Array Array = { 0 };
		Error = Build__(Heap, &Array, UserOpt);
	return (BifrostMemFree(Array.Ptr, Array.Cap, sizeof(Array.Ptr[0]), 0), Error);
}

int main(int Argc, char *Argv[]) {
	struct BifrostHeap Heap = { 0 };
		int Error = BuildMain__(&Heap, Argc, Argv);
	return (BifrostMemFree(Heap.Ptr, Heap.Cap, 1, BIFROST_MEM_ZEROED), Error);
}
