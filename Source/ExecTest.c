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
#include <string.h>

//+=============================================================================================================+
//| Executes the provided command as a child process, waits for it to finish then collects and compares the     |
//| contents of its standard streams and exit code with the provided values. Note that in the output            |
//| structure, Process, the StdOut and StdErr fields have their StrLen field reset to 0 before executing the    |
//| child process.                                                                                              |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Process is the structure to collect the result of the execution of the child process into.                |
//| * Command is the program to run / execute in the child process.                                             |
//| * InpPtr is the string containing the arguments to pass to the standard input of the child process. This    |
//|   parameter can be NULL if interaction with the standard input stream is not needed.                        |
//| * ExpOut is the result expected from the standard output stream of the child process.                       |
//| * ExpErr is the result expected from the standard error stream of the child process.                        |
//| * ExpRet is the exit code expected from the child process.                                                  |
//+=============================================================================================================+
//| PRECONDITIONS                                                                                               |
//+=============================================================================================================+
//| * Process, Process->StdOut, Process->StdErr, Command, ExpOut, ExpErr must be non-NULL pointers.             |
//| * Command must be a non-empty, NUL terminated string.                                                       |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will print a message to the standard error stream and will return 0 on success or -1 on       |
//| test condition failures.                                                                                    |
//+=============================================================================================================+
int BifrostExecTest(struct BifrostProcess *Process, const char *Command, const char *InpPtr, const char *ExpOut, const char *ExpErr, int ExpRet) {
	Process->StdOut->StrLen = 0;
	Process->StdErr->StrLen = 0;

	int RetVal = BifrostExec(Process, Command, InpPtr, (InpPtr == NULL) ? 0 : strlen(InpPtr));

	if (RetVal != 0) {
		(void)fprintf(
			stderr,
			"\n[-] TEST FAILED: '%s'\n"
			"+===============================================================================================================+\n"
			"| Expected Result.                                                                                              |\n"
			"+===============================================================================================================+\n"
			"ErrNum: '%03d', Description: '%s'\n"
			"+===============================================================================================================+\n"
			"| Actual Result.                                                                                                |\n"
			"+===============================================================================================================+\n"
			"ErrNum: '%03d', Description: '%s'\n\n",
			Command, 0, BifrostStrError(0), -RetVal, BifrostStrError(-RetVal)
		);
		return -1;
	}

	if ((ExpOut[0] == '\0' && Process->StdOut->StrLen != 0) || (ExpOut[0] != '\0' && strcmp(ExpOut, Process->StdOut->StrPtr) != 0)) {
		(void)fprintf(
			stderr,
			"\n[-] TEST FAILED: '%s'\n"
			"+===============================================================================================================+\n"
			"| Expected standard output.                                                                                     |\n"
			"+===============================================================================================================+\n"
			"StrLen: '%zu', StrPtr: '%s'\n"
			"+===============================================================================================================+\n"
			"| Actual standard output.                                                                                       |\n"
			"+===============================================================================================================+\n"
			"StrLen: '%zu', StrPtr: '%s'\n\n",
			Command, strlen(ExpOut), ExpOut, strlen(Process->StdOut->StrPtr), Process->StdOut->StrPtr
		);
		return -1;
	}

	if ((ExpErr[0] == '\0' && Process->StdErr->StrLen != 0) || (ExpErr[0] != '\0' && strcmp(ExpErr, Process->StdErr->StrPtr) != 0)) {
		(void)fprintf(
			stderr,
			"\n[-] TEST FAILED: '%s'\n"
			"+===============================================================================================================+\n"
			"| Expected standard error.                                                                                      |\n"
			"+===============================================================================================================+\n"
			"StrLen: '%zu', StrPtr: '%s'\n"
			"+===============================================================================================================+\n"
			"| Actual standard error.                                                                                        |\n"
			"+===============================================================================================================+\n"
			"StrLen: '%zu', StrPtr: '%s'\n\n",
			Command, strlen(ExpErr), ExpErr, strlen(Process->StdErr->StrPtr), Process->StdErr->StrPtr
		);
		return -1;
	}

	if (ExpRet != Process->RetVal) {
		(void)fprintf(
			stderr,
			"\n[-] TEST FAILED: '%s'\n"
			"+===============================================================================================================+\n"
			"| Expected exit code.                                                                                           |\n"
			"+===============================================================================================================+\n"
			"%d\n"
			"+===============================================================================================================+\n"
			"| Actual exit code.                                                                                             |\n"
			"+===============================================================================================================+\n"
			"%d\n\n",
			Command, ExpRet, Process->RetVal
		);
		return -1;
	}

	(void)fprintf(stderr, "[+] TEST PASSED: '%s'\n", Command);
	return 0;
}
