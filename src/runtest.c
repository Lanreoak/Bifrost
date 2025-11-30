//+-------------------------------------------------------------------------------------------------------------+
//| Copyright (C) 2025 Kolade Ayomide                                                                           |
//+-------------------------------------------------------------------------------------------------------------+
//| This file is part of libbifrost: <https://codeberg.org/lanre/bifrost/>.                                     |
//+-------------------------------------------------------------------------------------------------------------+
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
//+-------------------------------------------------------------------------------------------------------------+

#include <bifrost.h>
#include <errno.h>
#include <string.h>
#include <unistd.h>

//+-------------------------------------------------------------------------------------------------------------+
//| Executes the provided command as a child process, waits for it to finish then captures and compares the     |
//| contents of its standard streams and exit code with the provided values.                                    |
//+-------------------------------------------------------------------------------------------------------------+
//| PARAMETERS                                                                                                  |
//+-------------------------------------------------------------------------------------------------------------+
//| * StdOut is a pointer to the BifrostString structure to collect the standard output stream of the child     |
//|   process into.                                                                                             |
//| * StdErr is a pointer to the BifrostString structure to collect the standard error stream of the child      |
//|   process into.                                                                                             |
//| * ExitCode is a pointer to the integer to store the exit code of the child process into.                    |
//| * Command is the (command line) program to run / execute in the child process.                              |
//| * InpStr is a NUL terminated string containing the arguments / commands to pass to the standard input of    |
//|   the child process.                                                                                        |
//| * OutStr is the result expected from the standard output stream of the child process.                       |
//| * ErrStr is the result expected from the standard error stream of the child process.                        |
//| * RetVal is the exit code expected from the child process.                                                  |
//+-------------------------------------------------------------------------------------------------------------+
//| PRECONDITIONS                                                                                               |
//+-------------------------------------------------------------------------------------------------------------+
//| * ExitCode, Command must be non-NULL pointers. Additionally, the provided Command must be a non-empty,      |
//|   NUL terminated string.                                                                                    |
//+-------------------------------------------------------------------------------------------------------------+
//| RETURN VALUE                                                                                                |
//+-------------------------------------------------------------------------------------------------------------+
//| This function will print a message to the standard error stream and will return 0 on success or -1 on       |
//| test assertion failures.                                                                                    |
//+-------------------------------------------------------------------------------------------------------------+
int BifrostRunTest(struct BifrostString *StdOut, struct BifrostString *StdErr, int *ExitCode, const char *Command, const char *InpStr, const char *OutStr, const char *ErrStr, int RetVal) {
	*ExitCode = -1;
	StdOut->StrLen = 0;
	StdErr->StrLen = 0;

	if (BifrostRunCommand(StdOut, StdErr, ExitCode, Command, InpStr, (InpStr != NULL) ? strlen(InpStr) : 0) != 0) {
		(void)fprintf(stderr, "failed to run test `%s': %s\n", Command, strerror(errno));
		return -1;
	}

	static int IsTerminal = -1;

	if (IsTerminal == -1) {
		IsTerminal = isatty(STDERR_FILENO);
	}

	const char *BoldRed   = (IsTerminal != 1) ? "" : "\x1B[1;31m";
	const char *BoldGreen = (IsTerminal != 1) ? "" : "\x1B[1;32m";
	const char *ResetColr = (IsTerminal != 1) ? "" : "\x1B[00m";

	if ((ErrStr == NULL && StdErr->StrLen != 0) || (ErrStr != NULL && strcmp(StdErr->StrBuf, ErrStr) != 0)) {
		(void)fprintf(
			stderr,
			"\n%s[-] TEST FAILED%s: `%s'\n"
			"+---------------------------------------------------------------------------------------------------------------+\n"
			"| Expected standard error.                                                                                      |\n"
			"+---------------------------------------------------------------------------------------------------------------+\n",
			BoldRed, ResetColr, Command
		);

		(ErrStr == NULL) ? (void)fprintf(stderr, "''\n") : (void)BifrostFwriteAllEscaped(ErrStr, strlen(ErrStr), stderr, 0);

		(void)fprintf(
			stderr,
			"\n"
			"+---------------------------------------------------------------------------------------------------------------+\n"
			"| Actual standard error.                                                                                        |\n"
			"+---------------------------------------------------------------------------------------------------------------+\n"
		);

		(void)BifrostFwriteAllEscaped(StdErr->StrBuf, StdErr->StrLen, stderr, 0);
		(void)fprintf(stderr, "\n");
		return -1;
	}

	if ((OutStr == NULL && StdOut->StrLen != 0) || (OutStr != NULL && strcmp(StdOut->StrBuf, OutStr) != 0)) {
		(void)fprintf(
			stderr,
			"\n%s[-] TEST FAILED%s: `%s'\n"
			"+---------------------------------------------------------------------------------------------------------------+\n"
			"| Expected standard output.                                                                                     |\n"
			"+---------------------------------------------------------------------------------------------------------------+\n",
			BoldRed, ResetColr, Command
		);

		(OutStr == NULL) ? (void)fprintf(stderr, "''\n") : (void)BifrostFwriteAllEscaped(OutStr, strlen(OutStr), stderr, 0);

		(void)fprintf(
			stderr,
			"\n"
			"+---------------------------------------------------------------------------------------------------------------+\n"
			"| Actual standard output.                                                                                       |\n"
			"+---------------------------------------------------------------------------------------------------------------+\n"
		);

		(void)BifrostFwriteAllEscaped(StdOut->StrBuf, StdOut->StrLen, stderr, 0);
		(void)fprintf(stderr, "\n");
		return -1;
	}

	if (*ExitCode != RetVal) {
		(void)fprintf(
			stderr,
			"\n%s[-] TEST FAILED%s: `%s'\n"
			"+---------------------------------------------------------------------------------------------------------------+\n"
			"| Expected exit code.                                                                                           |\n"
			"+---------------------------------------------------------------------------------------------------------------+\n"
			"%d\n\n"
			"+---------------------------------------------------------------------------------------------------------------+\n"
			"| Actual exit code.                                                                                             |\n"
			"+---------------------------------------------------------------------------------------------------------------+\n"
			"%d\n\n",
			BoldRed, ResetColr, Command, RetVal, *ExitCode
		);
		return -1;
	}

	(void)fprintf(stderr, "%s[+] TEST PASSED%s: `%s'\n", BoldGreen, ResetColr, Command);
	return 0;
}
