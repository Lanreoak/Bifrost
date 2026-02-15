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
//| Structure for declaring source files and their resulting binary file name.                                  |
//+=============================================================================================================+
struct SourceBin {
	//+=====================================================================================================+
	//| The source file.                                                                                    |
	//+=====================================================================================================+
	const char *SrcFile;

	//+=====================================================================================================+
	//| The name of the output binary file.                                                                 |
	//+=====================================================================================================+
	const char *BinFile;
};

//+=============================================================================================================+
//| Flags to control compilation.                                                                               |
//+=============================================================================================================+
struct BuildUserOpt {
	//+=====================================================================================================+
	//| The buffer used for string manipulation.                                                            |
	//+=====================================================================================================+
	struct BifrostString String;

	//+=====================================================================================================+
	//| The execution context of the child process.                                                         |
	//+=====================================================================================================+
	struct BifrostProcess Process;

	//+=====================================================================================================+
	//| Array containing the source files.                                                                  |
	//+=====================================================================================================+
	struct SourceBin *Source;

	//+=====================================================================================================+
	//| Array containing the test source files.                                                             |
	//+=====================================================================================================+
	struct SourceBin *Test;

	//+=====================================================================================================+
	//| The absolute filepath to the compiler to use for building.                                          |
	//+=====================================================================================================+
	const char *Compiler;

	//+=====================================================================================================+
	//| The compiler flags.                                                                                 |
	//+=====================================================================================================+
	const char *Flags;

	//+=====================================================================================================+
	//| The absolute filepath to the ar to use for building.                                                |
	//+=====================================================================================================+
	const char *Archive;

	//+=====================================================================================================+
	//| The directory to store all the compiled object into.                                                |
	//+=====================================================================================================+
	const char *BuildDir;

	//+=====================================================================================================+
	//| The file name of the static lib .a file to create.                                                  |
	//+=====================================================================================================+
	const char *StaticLib;

	//+=====================================================================================================+
	//| '--test' / '-t'.                                                                                    |
	//+=====================================================================================================+
	size_t BuildTest;
};

static int RunCommand__(struct BuildUserOpt *UserOpt) {
	UserOpt->Process.StdOut->Len = 0;
	UserOpt->Process.StdErr->Len = 0;

	int RetVal = BifrostExec(&UserOpt->Process, UserOpt->String.Ptr, NULL);

	if (RetVal < 0) {
		(void)fprintf(stderr, "%s: Failed to run command '%s': %s\n", PROGRAM, UserOpt->String.Ptr, strerror(-RetVal));
		abort();
	}

	(void)fprintf(stdout, "%s: '%s'\n", (UserOpt->Process.RetVal == 0) ? "[INFO]" : "[ERROR]", UserOpt->String.Ptr);

	if (UserOpt->Process.StdOut->Len != 0) {
		(void)fprintf(stdout, "%s\n", UserOpt->Process.StdOut->Ptr);
	}

	if (UserOpt->Process.StdErr->Len != 0) {
		(void)fprintf(stdout, "%s\n", UserOpt->Process.StdErr->Ptr);
	}

	return UserOpt->Process.RetVal;
}

int BuildStaticLib__(struct BuildUserOpt *UserOpt) {
	for (size_t Index = 0; UserOpt->Source[Index].SrcFile != NULL; Index += 1) {
		UserOpt->String.Len = 0;

		int RetVal = BifrostStringConcat(
			&UserOpt->String,
			"%s %s -c %s -o %s/%s",
			UserOpt->Compiler, UserOpt->Flags, UserOpt->Source[Index].SrcFile, UserOpt->BuildDir, UserOpt->Source[Index].BinFile
		);

		if (RetVal < 0) {
			(void)fprintf(stderr, "%s: Failed to build compiler arguments: %s\n", PROGRAM, strerror(-RetVal));
			return RetVal;
		}

		if ((RetVal = RunCommand__(UserOpt)) < 0) {
			return RetVal;
		}
	}

	UserOpt->String.Len = 0;
	(void)BifrostStringConcat(&UserOpt->String, "%s rcs %s/%s", UserOpt->Archive, UserOpt->BuildDir, UserOpt->StaticLib);

	for (size_t Index = 0; UserOpt->Source[Index].BinFile != NULL; Index += 1) {
		int RetVal = BifrostStringConcat(&UserOpt->String, " %s/%s", UserOpt->BuildDir, UserOpt->Source[Index].BinFile);

		if (RetVal < 0) {
			(void)fprintf(stderr, "%s: Failed to build ar arguments: %s\n", PROGRAM, strerror(-RetVal));
			return RetVal;
		}
	}

	return RunCommand__(UserOpt);
}

int BuildTest__(struct BuildUserOpt *UserOpt) {
	if (BuildStaticLib__(UserOpt) < 0) {
		abort();
	}

	for (size_t Index = 0; UserOpt->Test[Index].SrcFile != NULL; Index += 1) {
		UserOpt->String.Len = 0;

		int RetVal = BifrostStringConcat(
			&UserOpt->String,
			"%s %s %s -o %s/%s %s/%s",
			UserOpt->Compiler, UserOpt->Flags, UserOpt->Test[Index].SrcFile, UserOpt->BuildDir, UserOpt->Test[Index].BinFile, UserOpt->BuildDir, UserOpt->StaticLib
		);

		if (RetVal < 0) {
			(void)fprintf(stderr, "%s: Failed to build compiler arguments: %s\n", PROGRAM, strerror(-RetVal));
			return RetVal;
		}

		if ((RetVal = RunCommand__(UserOpt)) < 0) {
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
	struct BuildUserOpt UserOpt = { 0 };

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

	// Compiler args
	UserOpt.Archive   = (UserOpt.Archive  == NULL) ? "/usr/bin/ar"  : UserOpt.Archive;
	UserOpt.Compiler  = (UserOpt.Compiler == NULL) ? "/usr/bin/gcc" : UserOpt.Compiler;
	UserOpt.StaticLib = "libBifrost.a";
	UserOpt.BuildDir  = "Build";
	UserOpt.Flags = (const char *) {
		"-O3 "
		"-std=c99 "
		"-Wall "
		"-Wextra "
		"-Wpedantic "
		"-Wvla "
		"-Wshadow "
		"-Winline "
		"-I Include"
	};

	// Buffers.
	UserOpt.String  = (struct BifrostString) { 0 };
	UserOpt.Process = (struct BifrostProcess) {
		.StdOut = &(struct BifrostString) { 0 },
		.StdErr = &(struct BifrostString) { 0 },
		.RetVal = -1,
		.Length = 5 * 1024 * 1024
	};

	// Source / Bin files.
	UserOpt.Source = (struct SourceBin[]) {
		{ "Source/Alloc.c",     "Alloc.o"     },
		{ "Source/CreateDir.c", "CreateDir.o" },
		{ "Source/Error.c",     "Error.o"     },
		{ "Source/Exec.c",      "Exec.o"      },
		{ "Source/ExecTest.c",  "ExecTest.o"  },
		{ "Source/ParseInt.c",  "ParseInt.o"  },
		{ "Source/Path.c",      "Path.o"      },
		{ "Source/Read.c",      "Read.o"      },
		{ "Source/String.c",    "String.o"    },
		{ "Source/Write.c",     "Write.o"     },
		{ NULL,                 NULL          },
	};
	UserOpt.Test = (struct SourceBin[]) {
		{ "Test/Source/CreateDir.c", "CreateDir" },
		{ "Test/Source/Error.c",     "Error"     },
		{ "Test/Source/Exec.c",      "Exec"      },
		{ "Test/Source/Fread.c",     "Fread"     },
		{ "Test/Source/Free.c",      "Free"      },
		{ "Test/Source/Fwrite.c",    "Fwrite"    },
		{ "Test/Source/Malloc.c",    "Malloc"    },
		{ "Test/Source/ParseInt.c",  "ParseInt"  },
		{ "Test/Source/Path.c",      "Path"      },
		{ "Test/Source/Read.c",      "Read"      },
		{ "Test/Source/Realloc.c",   "Realloc"   },
		{ "Test/Source/String.c",    "String"    },
		{ "Test/Source/Write.c",     "Write"     },
		{ NULL,                      NULL        },
	};

	int RetVal = BifrostCreateDir((struct BifrostSlice) { UserOpt.BuildDir, strlen(UserOpt.BuildDir) }, 0755, BIFROST_PATH_CREATE);

	if (RetVal < 0 && RetVal != -EEXIST) {
		(void)fprintf(stderr, "%s: Failed to create build directory '%s': %s\n", PROGRAM, UserOpt.BuildDir, strerror(-RetVal));
		return EXIT_FAILURE;
	}

	RetVal = (UserOpt.BuildTest == 1) ? BuildTest__(&UserOpt) : BuildStaticLib__(&UserOpt);

	BifrostFree(UserOpt.String.Ptr,          UserOpt.String.Cap,          sizeof(char), BIFROST_MEM_ERASE);
	BifrostFree(UserOpt.Process.StdErr->Ptr, UserOpt.Process.StdErr->Cap, sizeof(char), BIFROST_MEM_ERASE);
	BifrostFree(UserOpt.Process.StdOut->Ptr, UserOpt.Process.StdOut->Cap, sizeof(char), BIFROST_MEM_ERASE);

	return (RetVal < 0) ? EXIT_FAILURE : EXIT_SUCCESS;
}
