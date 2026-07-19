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
#if (APOLLO_VERSION != 20260710L)
	#error "Only libApollo version 2026.07.10 is currently supported."
#endif

#if (BIFROST_VERSION != 20260719L)
	#error "Only libBifrost version 2026.07.19 is currently supported."
#endif

//+=============================================================================================================+
//| Program information.                                                                                        |
//+=============================================================================================================+
#define PROGRAM "Cake"
#define VERSION "2026.07.19"

//+=============================================================================================================+
//| Build directory.                                                                                            |
//+=============================================================================================================+
#define BUILD_DIR "Build"

//+=============================================================================================================+
//| Static lib.                                                                                                 |
//+=============================================================================================================+
#define STATIC_LIB BUILD_DIR "/libBifrost.a"

//+=============================================================================================================+
//| Compiler flags.                                                                                             |
//+=============================================================================================================+
#define FLAGS													\
	"-O3",													\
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
	"-IInclude",												\
	"-DNDEBUG"

//+=============================================================================================================+
//| Usage information.                                                                                          |
//+=============================================================================================================+
static const char Help[] = {
	PROGRAM " - Simple build tool.\n\n"
	"Usage:\n"
	"    " PROGRAM " OPTION...\n\n"
	"Options:\n"
	"    -b, --build-test\n"
	"          Build the test binaries.\n\n"
	"    -h, --help\n"
	"          Display this help message and exit.\n\n"
	"    -t, --target <TARGET>\n"
	"          Specify the build target. Where TARGET is either of;\n"
	"          aarch64-android -- Build static release binaries for aarch64 Android.\n"
	"          aarch64-linux   -- Build static release binaries for aarch64 Linux.\n"
	"          x86-64-linux    -- Build static release binaries for x86-64 Linux.\n"
	"          x86-64-windows  -- Build static release binaries for x86-64 Windows.\n\n"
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
static const char Info[] = {
	PROGRAM " " VERSION "\n"
	"Copyright (C) 2026, Kolade Ayomide.\n"
	"License GPLv3+: GNU GPL version 3 or later <https://www.gnu.org/licenses/gpl.html>.\n"
	"This is free software: you are free to change and redistribute it.\n"
	"There is NO WARRANTY, to the extent permitted by law.\n\n"
	"Written by Kolade Ayomide.\n"
};

//+=============================================================================================================+
//| Structures.                                                                                                 |
//+=============================================================================================================+
struct TargetInfo {
	char **Flag;
	const char *Comp;
	const char *Arch;
	const char *Name;
};

struct SourceFile {
	const char *Src;
	const char *Bin;
};

struct DynArray {
	char **Ptr;
	size_t Len;
	size_t Cap;
};

struct UserOpt {
	struct { const char *Opt; const char *Arg; size_t Ind; } Target;
	short int Help;
	short int Info;
	short int Test;
	short int Verbose;
};

//+=============================================================================================================+
//| Build targets.                                                                                              |
//+=============================================================================================================+
static struct TargetInfo Targets[] = {
	//+=====================================================================================================+
	//| Release builds.                                                                                     |
	//+=====================================================================================================+
	{
		.Flag = (char *[]) { "-flto", "-static", "-s", "-Wno-unused-command-line-argument", FLAGS, NULL },
		.Comp = "/usr/local/bin/aarch64-linux-android/aarch64-linux-android30-clang",
		.Arch = "/usr/bin/ar",
		.Name = "aarch64-android",
	},
	{
		.Flag = (char *[]) { "-flto", "-static", "-s", FLAGS, NULL },
		.Comp = "/usr/bin/aarch64-linux-gnu-gcc",
		.Arch = "/usr/bin/aarch64-linux-gnu-ar",
		.Name = "aarch64-linux",
	},
	{
		.Flag = (char *[]) { "-flto", "-static", "-s", FLAGS, NULL },
		.Comp = "/usr/bin/gcc",
		.Arch = "/usr/bin/ar",
		.Name = "x86-64-linux",
	},
	{
		.Flag = (char *[]) { "-flto", "-static", "-s", FLAGS, NULL },
		.Comp = "/usr/bin/x86_64-w64-mingw32-gcc",
		.Arch = "/usr/bin/x86_64-w64-mingw32-ar",
		.Name = "x86-64-windows",
	},
	//+=====================================================================================================+
	//| Debug builds.                                                                                       |
	//+=====================================================================================================+
	{
		.Flag = (char *[]) { "-ggdb", FLAGS, NULL },
		.Comp = "/usr/bin/gcc",
		.Arch = "/usr/bin/ar",
		.Name = "x86-64-linux-debug",
	},
	{
		.Flag = (char *[]) { "-ggdb", "-fsanitize=memory,undefined", FLAGS, NULL },
		.Comp = "/usr/bin/clang",
		.Arch = "/usr/bin/ar",
		.Name = "x86-64-linux-asan",
	},
};

//+=============================================================================================================+
//| Static lib source files.                                                                                    |
//+=============================================================================================================+
static struct SourceFile LibFiles[] = {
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
		.Src = "Source/Path.c",
		.Bin = BUILD_DIR "/Path.o"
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
		.Src = "Source/String.c",
		.Bin = BUILD_DIR "/String.o"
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
enum { LIB_MAX = sizeof(LibFiles) / sizeof(LibFiles[0]) };

//+=============================================================================================================+
//| Test source files                                                                                           |
//+=============================================================================================================+
static struct SourceFile TestFiles[] = {
	{
		.Src = "Test/Source/Align.c",
		.Bin = BUILD_DIR "/Align",
	},
	{
		.Src = "Test/Source/Char.c",
		.Bin = BUILD_DIR "/Char",
	},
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
		.Src = "Test/Source/String.c",
		.Bin = BUILD_DIR "/String",
	},
	{
		.Src = "Test/Source/Write.c",
		.Bin = BUILD_DIR "/Write",
	},
};
enum { TEST_MAX = sizeof(TestFiles) / sizeof(TestFiles[0]) };

//+=============================================================================================================+
//| Functions.                                                                                                  |
//+=============================================================================================================+
static int ArrayAppend__(struct DynArray *Array, ...) {
	size_t New = Array->Len + 1;
	va_list Args; va_start(Args, Array); while (va_arg(Args, char *) != NULL) { New += 1; } va_end(Args);

	if (New > Array->Cap) {
		int Error = BifrostMemAlloc((void **)&Array->Ptr, &Array->Cap, sizeof(Array->Ptr[0]), (BIFROST_BUFSIZE > New) ? BIFROST_BUFSIZE : New, BIFROST_MEM_RALLOC);

		if (Error < 0) {
			return Error;
		}
	}

	va_start(Args, Array); while ((Array->Ptr[Array->Len] = va_arg(Args, char *)) != NULL) { Array->Len += 1; } va_end(Args);
	return 0;
}

static int ArrayMerge__(struct DynArray *Array, char *Ptr[]) {
	size_t New = 0; while (Ptr[New] != NULL) { New += 1; } New += (Array->Len + 1);

	if (New > Array->Cap) {
		int Error = BifrostMemAlloc((void **)&Array->Ptr, &Array->Cap, sizeof(Array->Ptr[0]), (BIFROST_BUFSIZE > New) ? BIFROST_BUFSIZE : New, BIFROST_MEM_RALLOC);

		if (Error < 0) {
			return Error;
		}
	}

	while ((Array->Ptr[Array->Len] = Ptr[0]) != NULL) { Ptr += 1, Array->Len += 1; }
	return 0;
}

static long long int RunProcess__(struct BifrostHeap *Heap, struct DynArray *Array, struct UserOpt *UserOpt) {
	if (UserOpt->Verbose == 1) {
		for (size_t Index = Heap->Len = 0; Index < Array->Len; Index += 1) {
			(void)BifrostHeapAppend(Heap, "%s%s%s", (Index == 0) ? "[INFO]: '" : "", Array->Ptr[Index], (Index + 1 == Array->Len) ? "'.\n" : " ");
		}

		(void)BifrostWrite(Heap->Ptr, Heap->Len, STDOUT_FILENO, 0);
	}

	long long int Pid = 0;
	int Error = BifrostProcInit(Array->Ptr, NULL, NULL, NULL, &Pid);

	if (Error < 0) {
		(void)BifrostHeapWrite(Heap, STDERR_FILENO, 0, "%s: Failed to spawn child process: %s.\n", PROGRAM, strerror(-Error));
		exit(EXIT_FAILURE);
	}

	return Pid;
}

static void EndProcess__(struct BifrostHeap *Heap, long long int Pid) {
	int Error = BifrostProcWait(Pid);

	if (Error < 0) {
		(void)BifrostHeapWrite(Heap, STDERR_FILENO, 0, "%s: Failed to wait for child process: %s.\n", PROGRAM, strerror(-Error));
		exit(EXIT_FAILURE);
	}

	if (Error != 0) {
		(void)BifrostHeapWrite(Heap, STDERR_FILENO, 0, "%s: Child process exited (error code %d).\n", PROGRAM, Error);
		exit(EXIT_FAILURE);
	}
}

static int BuildLibObjects__(struct BifrostHeap *Heap, struct DynArray *Array, struct UserOpt *UserOpt) {
	int Error = ArrayAppend__((Array->Len = 0, Array), Targets[UserOpt->Target.Ind].Comp, (char *)NULL);

	if (Error == 0) {
		Error = ArrayMerge__(Array, Targets[UserOpt->Target.Ind].Flag);
	}

	if (Error < 0) {
	ConstructorError:
		(void)BifrostHeapWrite(Heap, STDERR_FILENO, 0, "%s: Failed to construct compiler arguments: %s.\n", PROGRAM, strerror(-Error));
		return Error;
	}

	long long int Pids[LIB_MAX];

	for (size_t Index = 0, OldLen = Array->Len; Index < LIB_MAX; Index += 1) {
		Error = ArrayAppend__((Array->Len = OldLen, Array), "-c", LibFiles[Index].Src, "-o", LibFiles[Index].Bin, (char *)NULL);

		if (Error < 0) {
			goto ConstructorError;
		}

		Pids[Index] = RunProcess__(Heap, Array, UserOpt);
	}

	for (size_t Index = 0; Index < LIB_MAX; Index += 1) { EndProcess__(Heap, Pids[Index]); }
	return Error;
}

static int LinkObjectFiles__(struct BifrostHeap *Heap, struct DynArray *Array, struct UserOpt *UserOpt) {
	int Error = ArrayAppend__((Array->Len = 0, Array), Targets[UserOpt->Target.Ind].Arch, "rcs", STATIC_LIB, (char *)NULL);

	if (Error < 0) {
	ConstructorError:
		(void)BifrostHeapWrite(Heap, STDERR_FILENO, 0, "%s: Failed to construct archive arguments: %s.\n", PROGRAM, strerror(-Error));
		return Error;
	}

	for (size_t Index = 0; Index < LIB_MAX; Index += 1) {
		Error = ArrayAppend__(Array, LibFiles[Index].Bin, (char *)NULL);

		if (Error < 0) {
			goto ConstructorError;
		}
	}

	return EndProcess__(Heap, RunProcess__(Heap, Array, UserOpt)), Error;
}

static int BuildBinary__(struct BifrostHeap *Heap, struct DynArray *Array, long long int Pids[], struct SourceFile SrcList[], size_t ListLen, struct UserOpt *UserOpt) {
	int Error = ArrayAppend__((Array->Len = 0, Array), Targets[UserOpt->Target.Ind].Comp, (char *)NULL);

	if (Error == 0) {
		Error = ArrayMerge__(Array, Targets[UserOpt->Target.Ind].Flag);
	}

	if (Error < 0) {
	ConstructorError:
		(void)BifrostHeapWrite(Heap, STDERR_FILENO, 0, "%s: Failed to construct compiler arguments: %s.\n", PROGRAM, strerror(-Error));
		return Error;
	}

	for (size_t Index = 0, OldLen = Array->Len; Index < ListLen; Index += 1) {
		Error = ArrayAppend__((Array->Len = OldLen, Array), SrcList[Index].Src, "-o", SrcList[Index].Bin, STATIC_LIB, (char *)NULL);

		if (Error < 0) {
			goto ConstructorError;
		}

		Pids[Index] = RunProcess__(Heap, Array, UserOpt);
	}

	for (size_t Index = 0; Index < ListLen; Index += 1) { EndProcess__(Heap, Pids[Index]); }
	return Error;
}

static int Build__(struct BifrostHeap *Heap, struct DynArray *Array, struct UserOpt UserOpt) {
	long long int Error = BifrostRemove(Heap, BUILD_DIR, BIFROST_PATH_REMOVEALL);

	if (Error < 0 && Error != -ENOENT) {
		(void)BifrostHeapWrite(Heap, STDERR_FILENO, 0, "%s: Failed to remove old build directory '%s': %s.\n", PROGRAM, BUILD_DIR, strerror((int)-Error));
		return EXIT_FAILURE;
	}

	Error = BifrostCreateDir(Heap, BUILD_DIR, 0755, BIFROST_PATH_CREATEALL);

	if (Error < 0) {
		(void)BifrostHeapWrite(Heap, STDERR_FILENO, 0, "%s: Failed to create build directory '%s': %s.\n", PROGRAM, BUILD_DIR, strerror((int)-Error));
		return EXIT_FAILURE;
	}

	if (BuildLibObjects__(Heap, Array, &UserOpt) != 0 || LinkObjectFiles__(Heap, Array, &UserOpt) != 0) {
		return EXIT_FAILURE;
	}

	if (UserOpt.Test == 1 && BuildBinary__(Heap, Array, (long long int [TEST_MAX]) { 0 }, TestFiles, TEST_MAX, &UserOpt) != 0) {
		return EXIT_FAILURE;
	}

	return EXIT_SUCCESS;
}

static int BuildMain__(struct BifrostHeap *Heap, int Argc, char *Argv[]) {
	struct ApolloOpt OptList[] = {
		{
			.LngOpt = "--build-test",
			.ShtOpt = "-b",
			.Ident  = 'b',
			.HasArg = APOLLO_ARG_NOOPTARG,
		},
		{
			.LngOpt = "--help",
			.ShtOpt = "-h",
			.Ident  = 'h',
			.HasArg = APOLLO_ARG_NOOPTARG,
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

	struct UserOpt UserOpt = { 0 };

	while ((Error = ApolloParseOpt(&OptRes, Argv, Argc, OptList, sizeof(OptList) / sizeof(OptList[0]), 0)) == 0) {
		switch (OptRes.Ident) {
			case 'b':
				UserOpt.Test = 1;
				break;

			case 'h':
				UserOpt.Help = 1;
				break;

			case 't':
				if (UserOpt.Target.Arg != NULL) {
					(void)BifrostHeapWrite(Heap, STDERR_FILENO, 0, "%s: Cannot proceed. '%s:%s' conflicts with previous directive '%s:%s'.\n", PROGRAM, OptRes.Option, OptRes.OptArg, UserOpt.Target.Opt, UserOpt.Target.Arg);
					return EXIT_FAILURE;
				}

				for (size_t Index = 0; /* ( x _ x ) */; Index += 1) {
					if (Index == sizeof(Targets) / sizeof(Targets[0])) {
						(void)BifrostHeapWrite(Heap, STDERR_FILENO, 0, "%s: Failed to parse directive '%s' for '%s': %s.\n", PROGRAM, OptRes.OptArg, OptRes.Option, strerror(EINVAL));
						return EXIT_FAILURE;
					}

					if (strcmp(OptRes.OptArg, Targets[Index].Name) == 0) {
						UserOpt.Target = (__typeof__(UserOpt.Target)) { .Opt = OptRes.Option, .Arg = OptRes.OptArg, .Ind = Index };
						break;
					}
				}

				break;

			case 'V':
				UserOpt.Info = 1;
				break;

			case 'v':
				UserOpt.Verbose = 1;
				break;

			default:
				(void)BifrostHeapWrite(Heap, STDERR_FILENO, 0, "%s: Unhandled Option '%s'. This is a bug, stop trying to eat it.\n", PROGRAM, OptRes.Option);
				return EXIT_FAILURE;
		}
	}

	switch (Error) {
		case APOLLO_EXIT_NOFAILURE:
			break;

		case APOLLO_EXIT_INVLNGOPT:
			(void)BifrostHeapWrite(Heap, STDERR_FILENO, 0, "%s: Unrecognized option '%s'.\n", PROGRAM, OptRes.Option);
			return 3;

		case APOLLO_EXIT_INVSHTOPT:
			(void)BifrostHeapWrite(Heap, STDERR_FILENO, 0, "%s: Invalid option -- '%s'.\n", PROGRAM, &OptRes.Option[1]);
			return 3;

		case APOLLO_EXIT_MISOPTARG:
			(void)BifrostHeapWrite(Heap, STDERR_FILENO, 0, "%s: An argument is required for '%s' but none was supplied.\n", PROGRAM, OptRes.Option);
			return 3;

		case APOLLO_EXIT_INVOPTARG:
			(void)BifrostHeapWrite(Heap, STDERR_FILENO, 0, "%s: '%s' does not accept any arguments but '%s' was supplied.\n", PROGRAM, OptRes.Option, OptRes.OptArg);
			return 3;

		default:
			(void)BifrostHeapWrite(Heap, STDERR_FILENO, 0, "%s: API precondition violation. Please, ignore the unmarked van outside.\n", PROGRAM);
			return 3;
	}

	if (UserOpt.Help == 1) {
		(void)BifrostWrite(Help, sizeof(Help) - 1, STDOUT_FILENO, 0);
		return EXIT_SUCCESS;
	}

	if (UserOpt.Info == 1) {
		(void)BifrostWrite(Info, sizeof(Info) - 1, STDOUT_FILENO, 0);
		return EXIT_SUCCESS;
	}

	if (UserOpt.Target.Arg == NULL) {
		(void)BifrostHeapWrite(Heap, STDERR_FILENO, 0, "%s: Cannot proceed. The '--target' option was not specified.\n", PROGRAM);
		return EXIT_FAILURE;
	}

	struct DynArray Array = { 0 };
	return Error = Build__(Heap, &Array, UserOpt), BifrostMemFree(Array.Ptr, Array.Cap, sizeof(Array.Ptr[0]), 0), Error;
}

int main(int Argc, char *Argv[]) {
	struct BifrostHeap Heap = { 0 };
	return Argc = BuildMain__(&Heap, Argc, Argv), BifrostMemFree(Heap.Ptr, Heap.Cap, 1, BIFROST_MEM_ZEROED), Argc;
}
