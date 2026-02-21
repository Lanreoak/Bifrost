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
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

//+=============================================================================================================+
//| Version guards.                                                                                             |
//+=============================================================================================================+
#if defined(APOLLO_VERSION)
	#if (APOLLO_VERSION_MAJOR != 3 || APOLLO_VERSION_MINOR != 0 || APOLLO_VERSION_PATCH != 0)
		#error "Only libApollo version 3.0.0 is currently supported"
	#endif
#endif

#if defined(BIFROST_VERSION)
	#if (BIFROST_VERSION_MAJOR != 4 || BIFROST_VERSION_MINOR != 0 || BIFROST_VERSION_PATCH != 0)
		#error "Only libBifrost version 4.0.0 is currently supported"
	#endif
#endif

//+=============================================================================================================+
//| Program information.                                                                                        |
//+=============================================================================================================+
#define PROGRAM "Cake"
#define VERSION "1.0.0"

//+=============================================================================================================+
//| Usage information.                                                                                          |
//+=============================================================================================================+
static const char Help[] = {
	PROGRAM " - Build tool for libBifrost.\n\n"
	"Usage:\n"
	"    " PROGRAM " [OPTION]\n\n"
	"Options:\n"
	"    -a, --archive <ARCHIVE>\n"
	"          Specify the absolute path of the ARCHIVE to use. The ar specified in UserOpt.Archive will be\n"
	"          used by default if this option is not specified.\n\n"
	"    -c, --compiler <COMPILER>\n"
	"          Specify the absolute path of the COMPILER to use. The compiler specified in UserOpt.Compiler\n"
	"          will be used by default if this option is not specified.\n\n"
	"    -h, --help\n"
	"          Display this help message and exit.\n\n"
	"    -t, --test\n"
	"          Build libBifrost and the test binaries specified in UserOpt.Test.\n\n"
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
//| The filename of the static lib .a file to create.                                                           |
//+=============================================================================================================+
#define STATIC_LIB "libBifrost.a"

//+=============================================================================================================+
//| The directory to store all the compiled objects into.                                                       |
//+=============================================================================================================+
#define BUILD_DIR "Build"

//+=============================================================================================================+
//| The default compiler to use if '--compiler' is not specified.                                               |
//+=============================================================================================================+
#define COMPILER "/usr/bin/gcc"

//+=============================================================================================================+
//| The default ar to use if '--archive' is not specified.                                                      |
//+=============================================================================================================+
#define ARCHIVE "/usr/bin/ar"

//+=============================================================================================================+
//| Compiler flags.                                                                                             |
//+=============================================================================================================+
#define FLAGS "-O3 -std=c99 -Wall -Wextra -Wpedantic -Wvla -Wshadow -Winline -I Include"

//+=============================================================================================================+
//| Structure used to process user options.                                                                     |
//+=============================================================================================================+
struct UserOpt {
	//+=====================================================================================================+
	//| '--compiler' / '-c'.                                                                                |
	//+=====================================================================================================+
	const char *Compiler;

	//+=====================================================================================================+
	//| '--archive' / '-a'.                                                                                 |
	//+=====================================================================================================+
	const char *Archive;

	//+=====================================================================================================+
	//| '--test' / '-t'.                                                                                    |
	//+=====================================================================================================+
	int BuildTest;

	//+=====================================================================================================+
	//| Explicit padding bytes. Reserved.                                                                   |
	//+=====================================================================================================+
	char Padding__[sizeof(void *) - sizeof(int)];
};

//+=============================================================================================================+
//| Structure for registering source files and their resulting binaries.                                        |
//+=============================================================================================================+
struct SourceBin {
	//+=====================================================================================================+
	//| The relative / absolute path to the source file.                                                    |
	//+=====================================================================================================+
	const char *Src;

	//+=====================================================================================================+
	//| The name of the output binary file.                                                                 |
	//+=====================================================================================================+
	const char *Bin;
};

//+=============================================================================================================+
//| Source files for libBifrost.                                                                                |
//+=============================================================================================================+
static struct SourceBin Source[] = {
	{
		.Src = "Source/Alloc.c",
		.Bin = "Alloc.o"
	},
	{
		.Src = "Source/CreateDir.c",
		.Bin = "CreateDir.o"
	},
	{
		.Src = "Source/Error.c",
		.Bin = "Error.o"
	},
	{
		.Src = "Source/Exec.c",
		.Bin = "Exec.o"
	},
	{
		.Src = "Source/ExecTest.c",
		.Bin = "ExecTest.o"
	},
	{
		.Src = "Source/ParseInt.c",
		.Bin = "ParseInt.o"
	},
	{
		.Src = "Source/Path.c",
		.Bin = "Path.o"
	},
	{
		.Src = "Source/Read.c",
		.Bin = "Read.o"
	},
	{
		.Src = "Source/String.c",
		.Bin = "String.o"
	},
	{
		.Src = "Source/Write.c",
		.Bin = "Write.o"
	},
};

//+=============================================================================================================+
//| Source files for libBifrost tests.                                                                          |
//+=============================================================================================================+
static struct SourceBin TestSource[] = {
	{
		.Src = "Test/Source/CreateDir.c",
		.Bin = "CreateDir"
	},
	{
		.Src = "Test/Source/Error.c",
		.Bin = "Error"
	},
	{
		.Src = "Test/Source/Exec.c",
		.Bin = "Exec"
	},
	{
		.Src = "Test/Source/Fread.c",
		.Bin = "Fread"
	},
	{
		.Src = "Test/Source/Free.c",
		.Bin = "Free"
	},
	{
		.Src = "Test/Source/Fwrite.c",
		.Bin = "Fwrite"
	},
	{
		.Src = "Test/Source/Malloc.c",
		.Bin = "Malloc"
	},
	{
		.Src = "Test/Source/ParseInt.c",
		.Bin = "ParseInt"
	},
	{
		.Src = "Test/Source/Path.c",
		.Bin = "Path"
	},
	{
		.Src = "Test/Source/Read.c",
		.Bin = "Read"
	},
	{
		.Src = "Test/Source/Realloc.c",
		.Bin = "Realloc"
	},
	{
		.Src = "Test/Source/String.c",
		.Bin = "String"
	},
	{
		.Src = "Test/Source/Write.c",
		.Bin = "Write"
	},
};

//+=============================================================================================================+
//| The buffer used for string manipulation.                                                                    |
//+=============================================================================================================+
struct BifrostString String = { 0 };

//+=============================================================================================================+
//| The execution context of the child process used for compilation.                                            |
//+=============================================================================================================+
struct BifrostProcess Process = {
	.StdOut = &(struct BifrostString) { 0 },
	.StdErr = &(struct BifrostString) { 0 },
	.RetVal = -1,
	.Length = 5 * 1024 * 1024
};

static int RunCommand__() {
	Process.StdOut->Len = 0;
	Process.StdErr->Len = 0;

	int RetVal = BifrostExec(&Process, String.Ptr, NULL);

	if (RetVal < 0) {
		(void)fprintf(stderr, "%s: Failed to run command '%s': %s\n", PROGRAM, String.Ptr, strerror(-RetVal));
		abort();
	}

	(void)fprintf(stdout, "%s: '%s'\n", (Process.RetVal == 0) ? "[INFO]" : "[ERROR]", String.Ptr);

	if (Process.StdOut->Len != 0) {
		(void)fprintf(
			stdout,
			"\n"
			"+===============================================================================================================+\n"
			"| Standard output.                                                                                              |\n"
			"+===============================================================================================================+\n"
			"%s\n", Process.StdOut->Ptr
		);
	}

	if (Process.StdErr->Len != 0) {
		(void)fprintf(
			stdout,
			"\n"
			"+===============================================================================================================+\n"
			"| Standard error.                                                                                               |\n"
			"+===============================================================================================================+\n"
			"%s\n", Process.StdErr->Ptr
		);
	}

	return Process.RetVal;
}

static int BuildStaticLib__(struct UserOpt UserOpt) {
	for (size_t Index = 0; Index < BIFROST_ARRLEN(Source); Index += 1) {
		String.Len = 0;
		int RetVal = BifrostStringConcat(&String, "%s %s -c %s -o %s/%s", UserOpt.Compiler, FLAGS, Source[Index].Src, BUILD_DIR, Source[Index].Bin);

		if (RetVal < 0) {
			(void)fprintf(stderr, "%s: Failed to build compiler arguments: %s\n", PROGRAM, strerror(-RetVal));
			return RetVal;
		}

		if ((RetVal = RunCommand__()) < 0) {
			return RetVal;
		}
	}

	String.Len = 0;
	(void)BifrostStringConcat(&String, "%s rcs %s/%s", UserOpt.Archive, BUILD_DIR, STATIC_LIB);

	for (size_t Index = 0; Index < BIFROST_ARRLEN(Source); Index += 1) {
		int RetVal = BifrostStringConcat(&String, " %s/%s", BUILD_DIR, Source[Index].Bin);

		if (RetVal < 0) {
			(void)fprintf(stderr, "%s: Failed to build ar arguments: %s\n", PROGRAM, strerror(-RetVal));
			return RetVal;
		}
	}

	return RunCommand__();
}

static int BuildTest__(struct UserOpt UserOpt) {
	if (BuildStaticLib__(UserOpt) < 0) {
		abort();
	}

	for (size_t Index = 0; Index < BIFROST_ARRLEN(TestSource); Index += 1) {
		String.Len = 0;
		int RetVal = BifrostStringConcat(&String, "%s %s %s -o %s/%s %s/%s", UserOpt.Compiler, FLAGS, TestSource[Index].Src, BUILD_DIR, TestSource[Index].Bin, BUILD_DIR, STATIC_LIB);

		if (RetVal < 0) {
			(void)fprintf(stderr, "%s: Failed to build compiler arguments: %s\n", PROGRAM, strerror(-RetVal));
			return RetVal;
		}

		if ((RetVal = RunCommand__()) < 0) {
			return RetVal;
		}
	}

	return 0;
}

int main(int Argc, char *Argv[]) {
	struct ApolloOptList OptList[] = {
		{
			.LongOpt = "--archive",
			.ShortOpt = "-a",
			.HasArg = APOLLO_ARG_REQUIRED
		},
		{
			.LongOpt = "--compiler",
			.ShortOpt ="-c",
			.HasArg = APOLLO_ARG_REQUIRED
		},
		{
			.LongOpt = "--help",
			.ShortOpt = "-h",
			.HasArg = APOLLO_ARG_NULLARGS
		},
		{
			.LongOpt = "--test",
			.ShortOpt = "-t",
			.HasArg = APOLLO_ARG_NULLARGS
		},
		{
			.LongOpt = "--version",
			.ShortOpt = "-V",
			.HasArg = APOLLO_ARG_NULLARGS
		},
	};

	struct Apollo Apollo = { 0 };
	struct UserOpt UserOpt = { 0 };

	while (ApolloParseOpt(Argc, Argv, &Apollo, OptList, APOLLO_ARRLEN(OptList), 0) == 0) {
		if (ApolloOptCheck(&Apollo, "--archive", "-a") == 0) {
			if (UserOpt.Archive != NULL) {
				(void)fprintf(stderr, "%s: '%s' cannot be specified multiple times\n", PROGRAM, Apollo.Option);
				return EXIT_FAILURE;
			}

			UserOpt.Archive = Apollo.OptArg;
		}
		else if (ApolloOptCheck(&Apollo, "--compiler", "-c") == 0) {
			if (UserOpt.Compiler != NULL) {
				(void)fprintf(stderr, "%s: '%s' cannot be specified multiple times\n", PROGRAM, Apollo.Option);
				return EXIT_FAILURE;
			}

			UserOpt.Compiler = Apollo.OptArg;
		}
		else if (ApolloOptCheck(&Apollo, "--help", "-h") == 0) {
			(void)BifrostWrite((struct BifrostSlice) { Help, strlen(Help) }, STDOUT_FILENO, 0);
			return EXIT_SUCCESS;
		}
		else if (ApolloOptCheck(&Apollo, "--test", "-t") == 0) {
			UserOpt.BuildTest = 1;
		}
		else if (ApolloOptCheck(&Apollo, "--version", "-V") == 0) {
			(void)BifrostWrite((struct BifrostSlice) { Version, strlen(Version) }, STDOUT_FILENO, 0);
			return EXIT_SUCCESS;
		}
		else {
			(void)fprintf(stderr, "%s: Fatal error: Unhandled Option '%s'\n", PROGRAM, Apollo.Option);
			return EXIT_FAILURE;
		}
	}

	if (Apollo.ParserStatus != APOLLO_EXIT_NO_FAILURE) {
		if (Apollo.ParserStatus == APOLLO_EXIT_INVALID_LNGOPT) {
			(void)fprintf(stderr, "%s: Unrecognized option '%s'\n", PROGRAM, Apollo.Option);
		}
		else if (Apollo.ParserStatus == APOLLO_EXIT_INVALID_SHTOPT) {
			(void)fprintf(stderr, "%s: Invalid option -- '%s'\n", PROGRAM, &Apollo.Option[1]);
		}
		else if (Apollo.ParserStatus == APOLLO_EXIT_MISSING_OPTARG) {
			(void)fprintf(stderr, "%s: An argument is required for '%s' but none was supplied\n", PROGRAM, Apollo.Option);
		}
		else if (Apollo.ParserStatus == APOLLO_EXIT_INVALID_OPTARG) {
			(void)fprintf(stderr, "%s: '%s' does not accept any arguments but '%s' was supplied\n", PROGRAM, Apollo.Option, Apollo.OptArg);
		}
		else {
			(void)fprintf(stderr, "%s: Fatal error: API precondition violation\n", PROGRAM);
		}

		return 2;
	}

	if (Apollo.PosLen != 0) {
		(void)fprintf(stderr, "%s: Unexpected argument '%s'\n", PROGRAM, Apollo.PosArg[0]);
		return EXIT_FAILURE;
	}

	UserOpt.Archive  = (UserOpt.Archive  == NULL) ? ARCHIVE  : UserOpt.Archive;
	UserOpt.Compiler = (UserOpt.Compiler == NULL) ? COMPILER : UserOpt.Compiler;

	int RetVal = BifrostCreateDir((struct BifrostSlice) { BUILD_DIR, strlen(BUILD_DIR) }, 0755, BIFROST_PATH_CREATE);

	if (RetVal < 0 && RetVal != -EEXIST) {
		(void)fprintf(stderr, "%s: Failed to create build directory '%s': %s\n", PROGRAM, BUILD_DIR, strerror(-RetVal));
		return EXIT_FAILURE;
	}

	RetVal = (UserOpt.BuildTest == 1) ? BuildTest__(UserOpt) : BuildStaticLib__(UserOpt);

	BifrostFree(String.Ptr, String.Cap, sizeof(*String.Ptr), BIFROST_MEM_ERASE);
	BifrostFree(Process.StdErr->Ptr, Process.StdErr->Cap, sizeof(*Process.StdErr->Ptr), BIFROST_MEM_ERASE);
	BifrostFree(Process.StdOut->Ptr, Process.StdOut->Cap, sizeof(*Process.StdOut->Ptr), BIFROST_MEM_ERASE);

	return (RetVal < 0) ? EXIT_FAILURE : EXIT_SUCCESS;
}
