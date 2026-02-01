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

#include <Bifrost.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>

//+=============================================================================================================+
//| Where to store the resulting binary files.                                                                  |
//+=============================================================================================================+
const char *BuildDir = "Build";

//+=============================================================================================================+
//| The default C compiler to use.                                                                              |
//+=============================================================================================================+
const char *CC = "/usr/bin/gcc";

//+=============================================================================================================+
//| The default 'ar'chive program to use.                                                                       |
//+=============================================================================================================+
const char *Ar = "/usr/bin/ar";

//+=============================================================================================================+
//| Compiler flags.                                                                                             |
//+=============================================================================================================+
const char CFlags[] = {
	"-O3 "
	"-std=c99 "
	"-Wall "
	"-Wextra "
	"-Winline "
	"-Wpedantic "
	"-I Include"
};

//+=============================================================================================================+
//| All the files here will be compiled and linked into the static lib, libBifrost.a.                           |
//+=============================================================================================================+
const char *Source[] = {
	"Source/NormalizePath",
	"Source/Alloc",
	"Source/CreateDir",
	"Source/Error",
	"Source/Exec",
	"Source/ExecTest",
	"Source/ParseInt",
	"Source/Read",
	"Source/String",
	"Source/Write",
};

const char *GetFilename__(const char *PathBuf, size_t PathLen) {
	for (size_t Cursor = PathLen; Cursor > 0; Cursor -= 1) {
		if (PathBuf[Cursor] == BIFROST_PATH_SEPERATOR) {
			return &PathBuf[Cursor + 1];
		}
	}

	return PathBuf;
}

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

int BuildStaticLib__(struct BifrostString *String, struct BifrostProcess *Process, const char *Compiler, const char *Archive) {
	int RetVal = 0;

	if ((RetVal = BifrostStringConcat(String, BIFROST_STRING_ZERO_LENGTH, "%s %s", Compiler, CFlags)) < 0) {
		(void)fprintf(stderr, "Failed to build compiler argument: %s\n", BifrostStrError(-RetVal));
		return RetVal;
	}

	for (size_t Index = 0, TmpLen = String->StrLen; Index < BIFROST_ARRAY_SIZE(Source); String->StrLen = TmpLen, Index += 1) {
		const char *File = Source[Index];

		if ((RetVal = BifrostStringConcat(String, 0, " -c %s.c -o %s/%s.o", File, BuildDir, GetFilename__(File, strlen(File)))) < 0) {
			(void)fprintf(stderr, "Failed to build compiler arguments: %s\n", BifrostStrError(-RetVal));
			return RetVal;
		}

		if ((RetVal = RunCommand__(String, Process)) < 0) {
			return RetVal;
		}
	}

	if ((RetVal = BifrostStringConcat(String, BIFROST_STRING_ZERO_LENGTH, "%s rcs %s/libBifrost.a %s/*.o", Archive, BuildDir, BuildDir)) < 0) {
		(void)fprintf(stderr, "Failed to build ar arguments: %s\n", BifrostStrError(-RetVal));
		return RetVal;
	}

	return RunCommand__(String, Process);
}

int main(int Argc, char *Argv[]) {
	int RetVal = BifrostCreateDir(BuildDir, strlen(BuildDir), 0755, BIFROST_PATH_PROCESS_PARENTS);

	if (RetVal < 0 && RetVal != -EEXIST) {
		(void)fprintf(stderr, "Failed to create build directory '%s': %s\n", BuildDir, BifrostStrError(-RetVal));
		return EXIT_FAILURE;
	}

	struct BifrostString String = { 0 };

	struct BifrostProcess Process = {
		.StdOut = &(struct BifrostString) { 0 },
		.StdErr = &(struct BifrostString) { 0 },
		.RetVal = -1,
	};

	RetVal = BuildStaticLib__(&String, &Process, (Argc < 2) ? CC : Argv[1], (Argc < 3) ? Ar : Argv[2]);

	BifrostFree((void **)&String.StrPtr, String.StrCap, sizeof(char), BIFROST_MEM_ZERO_RANGE);
	BifrostFree((void **)&Process.StdErr->StrPtr, Process.StdErr->StrCap, sizeof(char), BIFROST_MEM_ZERO_RANGE);
	BifrostFree((void **)&Process.StdOut->StrPtr, Process.StdOut->StrCap, sizeof(char), BIFROST_MEM_ZERO_RANGE);

	return (RetVal < 0) ? EXIT_FAILURE : EXIT_SUCCESS;
}
