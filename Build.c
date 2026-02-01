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

struct SourceBin {
	const char *Source;
	const char *Bin;
};

struct BuildOptions {
	struct SourceBin *Source;
	struct SourceBin *Test;
	const char *Compiler;
	const char *Archive;
	const char *StaticLib;
	const char *BuildDir;
	const char *Flags;
	size_t BuildTest;
};

static int RunCommand__(struct BifrostString *String, struct BifrostProcess *Process) {
	int RetVal = BifrostExec(Process, String->StrPtr, NULL, 0, BIFROST_STRING_ZERO_LENGTH);

	if (RetVal < 0) {
		(void)fprintf(stderr, "[ERROR]: '%s': %s\n", String->StrPtr, BifrostStrError(-RetVal));
		return RetVal;
	}

	(void)fprintf(stdout, "%s: '%s'\n", (Process->RetVal == 0) ? "[INFO]" : "[ERROR]", String->StrPtr);

	if (Process->StdOut->StrLen != 0) {
		(void)fprintf(stdout, "%s\n", Process->StdOut->StrPtr);
	}

	if (Process->StdErr->StrLen != 0) {
		(void)fprintf(stdout, "%s\n", Process->StdErr->StrPtr);
	}

	return (Process->RetVal == 0) ? 0 : -1;
}

int BuildStaticLib__(struct BifrostString *String, struct BifrostProcess *Process, struct BuildOptions *BuildOptions) {
	int RetVal = 0;

	if ((RetVal = BifrostStringConcat(String, BIFROST_STRING_ZERO_LENGTH, "%s %s", BuildOptions->Compiler, BuildOptions->Flags)) < 0) {
		(void)fprintf(stderr, "Failed to build compiler argument: %s\n", BifrostStrError(-RetVal));
		return RetVal;
	}

	for (size_t Index = 0, TmpLen = String->StrLen; BuildOptions->Source[Index].Source != NULL; String->StrLen = TmpLen, Index += 1) {
		const char *Source = BuildOptions->Source[Index].Source;
		const char *Bin    = BuildOptions->Source[Index].Bin;

		RetVal = BifrostStringConcat(
			String,
			0,
			" -c %s -o %s/%s", Source, BuildOptions->BuildDir, Bin
		);

		if (RetVal < 0) {
			(void)fprintf(stderr, "Failed to build compiler arguments: %s\n", BifrostStrError(-RetVal));
			return RetVal;
		}

		if ((RetVal = RunCommand__(String, Process)) < 0) {
			return RetVal;
		}
	}

	// Should never fail since no memory allocation happens here.
	(void)BifrostStringConcat(
		String,
		BIFROST_STRING_ZERO_LENGTH,
		"%s rcs %s/%s %s/*.o",
		BuildOptions->Archive, BuildOptions->BuildDir, BuildOptions->StaticLib, BuildOptions->BuildDir
	);

	return RunCommand__(String, Process);
}

int BuildTest__(struct BifrostString *String, struct BifrostProcess *Process, struct BuildOptions *BuildOptions) {
	int RetVal = 0;

	// Should never fail since no memory allocation happens here.
	(void)BifrostStringConcat(String, BIFROST_STRING_ZERO_LENGTH, "%s %s", BuildOptions->Compiler, BuildOptions->Flags);

	for (size_t Index = 0, TmpLen = String->StrLen; BuildOptions->Test[Index].Source != NULL; String->StrLen = TmpLen, Index += 1) {
		const char *Source   = BuildOptions->Test[Index].Source;
		const char *Bin      = BuildOptions->Test[Index].Bin;
		const char *BuildDir = BuildOptions->BuildDir;

		RetVal = BifrostStringConcat(
			String,
			0,
			" %s -o %s/%s %s/%s",
			Source, BuildDir, Bin, BuildDir, BuildOptions->StaticLib
		);

		if (RetVal < 0) {
			(void)fprintf(stderr, "Failed to build compiler arguments: %s\n", BifrostStrError(-RetVal));
			return RetVal;
		}

		if ((RetVal = RunCommand__(String, Process)) < 0) {
			return RetVal;
		}
	}

	return RetVal;
}

int main(int Argc, char *Argv[]) {
	const struct ApolloOptList OptList[] = {
		{ "--archive",       "-a", APOLLO_ARG_REQUIRED },
		{ "--build-test",    "-t", APOLLO_ARG_NULLARGS },
		{ "--compiler",      "-c", APOLLO_ARG_REQUIRED },
	};

	struct Apollo Apollo = { 0 };
	struct BuildOptions BuildOptions = { 0 };

	while (ApolloParseOpt(Argc, Argv, &Apollo, OptList, APOLLO_ARRAY_SIZE(OptList), 0) == 0) {
		if (ApolloOptCheck(&Apollo, "--archive", "-a") == 0) {
			if (BuildOptions.Archive != NULL) {
				(void)fprintf(stderr, "'%s' cannot be specified multiple times\n", Apollo.Option);
				return EXIT_FAILURE;
			}

			BuildOptions.Archive = Apollo.OptArg;
		}
		else if (ApolloOptCheck(&Apollo, "--build-test", "-t") == 0) {
			BuildOptions.BuildTest = 1;
		}
		else if (ApolloOptCheck(&Apollo, "--compiler", "-c") == 0) {
			if (BuildOptions.Compiler != NULL) {
				(void)fprintf(stderr, "'%s' cannot be specified multiple times\n", Apollo.Option);
				return EXIT_FAILURE;
			}

			BuildOptions.Compiler = Apollo.OptArg;
		}
		else {
			(void)fprintf(stderr, "Fatal error: Unhandled Option '%s'\n", Apollo.Option);
			return EXIT_FAILURE;
		}
	}

	if (Apollo.ParserStatus != APOLLO_EXIT_NO_FAILURE) {
		if (Apollo.ParserStatus == APOLLO_EXIT_INVALID_LNGOPT) {
			(void)fprintf(stderr, "Unrecognized option '%s'\n", Apollo.Option);
		}
		else if (Apollo.ParserStatus == APOLLO_EXIT_INVALID_SHTOPT) {
			(void)fprintf(stderr, "Invalid option -- '%s'\n", &Apollo.Option[1]);
		}
		else if (Apollo.ParserStatus == APOLLO_EXIT_MISSING_OPTARG) {
			(void)fprintf(stderr, "An argument is required for '%s' but none was supplied\n", Apollo.Option);
		}
		else if (Apollo.ParserStatus == APOLLO_EXIT_INVALID_OPTARG) {
			(void)fprintf(stderr, "'%s' does not accept any arguments but '%s' was supplied\n", Apollo.Option, Apollo.OptArg);
		}
		else {
			(void)fprintf(stderr, "Failed to parse option '%s': API precondition violation\n", Apollo.Option);
		}

		return 2;
	}

	if (Apollo.PosLen != 0) {
		(void)fprintf(stderr, "Unexpected argument '%s'\n", Apollo.PosArg[0]);
		return EXIT_FAILURE;
	}

	// Configure project options here.
	BuildOptions.Archive  = (BuildOptions.Archive  == NULL) ? "/usr/bin/ar"  : BuildOptions.Archive;
	BuildOptions.Compiler = (BuildOptions.Compiler == NULL) ? "/usr/bin/gcc" : BuildOptions.Compiler;
	BuildOptions.BuildDir = "Build";
	BuildOptions.StaticLib = "libBifrost.a";
	BuildOptions.Flags = (const char *) {
		"-O3 "
		"-std=c99 "
		"-Wall "
		"-Wextra "
		"-Winline "
		"-Wpedantic "
		"-I Include"
	};
	BuildOptions.Source = (struct SourceBin[]) {
		{ "Source/Alloc.c",         "Alloc.o"         },
		{ "Source/CreateDir.c",     "CreateDir.o"     },
		{ "Source/Error.c",         "Error.o"         },
		{ "Source/Exec.c",          "Exec.o"          },
		{ "Source/ExecTest.c",      "ExecTest.o"      },
		{ "Source/NormalizePath.c", "NormalizePath.o" },
		{ "Source/ParseInt.c",      "ParseInt.o"      },
		{ "Source/Read.c",          "Read.o"          },
		{ "Source/String.c",        "String.o"        },
		{ "Source/Write.c",         "Write.o"         },
		{ NULL,                     NULL              },
	};
	BuildOptions.Test = (struct SourceBin[]) {
		{ "Test/Source/CreateDir.c",     "CreateDir"     },
		{ "Test/Source/Error.c",         "Error"         },
		{ "Test/Source/Exec.c",          "Exec"          },
		{ "Test/Source/Fread.c",         "Fread"         },
		{ "Test/Source/Free.c",          "Free"          },
		{ "Test/Source/Fwrite.c",        "Fwrite"        },
		{ "Test/Source/Malloc.c",        "Malloc"        },
		{ "Test/Source/NormalizePath.c", "NormalizePath" },
		{ "Test/Source/ParseInt.c",      "ParseInt"      },
		{ "Test/Source/Read.c",          "Read"          },
		{ "Test/Source/Realloc.c",       "Realloc"       },
		{ "Test/Source/String.c",        "String"        },
		{ "Test/Source/Write.c",         "Write"         },
		{ NULL,                          NULL            },
	};

	int RetVal = BifrostCreateDir(BuildOptions.BuildDir, strlen(BuildOptions.BuildDir), 0755, BIFROST_PATH_PROCESS_PARENTS);

	if (RetVal < 0 && RetVal != -EEXIST) {
		(void)fprintf(stderr, "Failed to create build directory '%s': %s\n", BuildOptions.BuildDir, BifrostStrError(-RetVal));
		return EXIT_FAILURE;
	}

	struct BifrostProcess Process = {
		.StdOut = &(struct BifrostString) { 0 },
		.StdErr = &(struct BifrostString) { 0 },
		.RetVal = -1,
	};

	struct BifrostString String = { 0 };
	RetVal = BuildStaticLib__(&String, &Process, &BuildOptions);

	if (RetVal == 0 && BuildOptions.BuildTest == 1) {
		RetVal = BuildTest__(&String, &Process, &BuildOptions);
	}

	BifrostFree((void **)&String.StrPtr, String.StrCap, sizeof(char), BIFROST_MEM_ZERO_RANGE);
	BifrostFree((void **)&Process.StdErr->StrPtr, Process.StdErr->StrCap, sizeof(char), BIFROST_MEM_ZERO_RANGE);
	BifrostFree((void **)&Process.StdOut->StrPtr, Process.StdOut->StrCap, sizeof(char), BIFROST_MEM_ZERO_RANGE);

	return (RetVal < 0) ? EXIT_FAILURE : EXIT_SUCCESS;
}
