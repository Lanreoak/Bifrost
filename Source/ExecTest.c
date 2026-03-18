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
//| Executes Command as a child process, waits for it to finish then collects and compares the results of its   |
//| standard streams and exit code with the provided values. Note that Process->{ StdOut, StdErr }.Len is       |
//| reset to 0 before executing the child process.                                                              |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| * Process is the pointer to the BifrostProcess structure containing the execution context of the child      |
//|   process.                                                                                                  |
//| * Command is the program to run / execute in the child process.                                             |
//| * InpPtr is the string containing the arguments to pass to the standard input of the child process. This    |
//|   parameter can be NULL if interaction with the standard input stream is not needed.                        |
//| * ExpOut is the result expected from the standard output stream of the child process.                       |
//| * ExpErr is the result expected from the standard error stream of the child process.                        |
//| * ExpRet is the exit code expected from the child process.                                                  |
//+=============================================================================================================+
//| PRECONDITIONS                                                                                               |
//+=============================================================================================================+
//| * Process, Command, ExpOut, ExpErr must be non-NULL pointers.                                               |
//| * Command must be a non-empty, NUL terminated string.                                                       |
//| * If InpPtr is non-NULL, it must refer to a non-empty, NUL terminated string.                               |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will print a message to the standard error stream and will return 0 on success or -1 on       |
//| test condition failures.                                                                                    |
//+=============================================================================================================+
int BifrostExecTest(struct BifrostProcess *Process, const char *Command, const char *InpPtr, const char *ExpOut, const char *ExpErr, int ExpRet) {
	if (InpPtr != NULL) {
		Process->StdInp.Ptr = InpPtr;
		Process->StdInp.Len = strlen(InpPtr);
	}

	Process->StdErr.Len = 0;
	Process->StdOut.Len = 0;

	int RetVal = BifrostExec(Process, Command, (InpPtr == NULL) ? BIFROST_EXEC_NOSTDINP : 0);

	if (RetVal != 0) {
		(void)fprintf(
			stderr,
			"\n[-] TEST FAILED: '%s'\n"
			"+===============================================================================================================+\n"
			"| BifrostExec return value.                                                                                     |\n"
			"+===============================================================================================================+\n"
			"ErrNum: '%d', Description: '%s'\n\n", Command, -RetVal, strerror(-RetVal)
		);
		return -1;
	}

	if ((ExpErr[0] == '\0' && Process->StdErr.Len != 0) || (ExpErr[0] != '\0' && strcmp(ExpErr, Process->StdErr.Ptr) != 0)) {
		(void)fprintf(
			stderr,
			"\n[-] TEST FAILED: '%s'\n"
			"+===============================================================================================================+\n"
			"| Expected standard error.                                                                                      |\n"
			"+===============================================================================================================+\n"
			"Len: '%zu', Ptr:\n'%s'\n"
			"+===============================================================================================================+\n"
			"| Actual standard error.                                                                                        |\n"
			"+===============================================================================================================+\n"
			"Len: '%zu', Ptr:\n'%s'\n\n",
			Command, strlen(ExpErr), ExpErr, Process->StdErr.Len, Process->StdErr.Ptr
		);
		return -1;
	}

	if ((ExpOut[0] == '\0' && Process->StdOut.Len != 0) || (ExpOut[0] != '\0' && strcmp(ExpOut, Process->StdOut.Ptr) != 0)) {
		(void)fprintf(
			stderr,
			"\n[-] TEST FAILED: '%s'\n"
			"+===============================================================================================================+\n"
			"| Expected standard output.                                                                                     |\n"
			"+===============================================================================================================+\n"
			"Len: '%zu', Ptr:\n'%s'\n"
			"+===============================================================================================================+\n"
			"| Actual standard output.                                                                                       |\n"
			"+===============================================================================================================+\n"
			"Len: '%zu', Ptr:\n'%s'\n\n",
			Command, strlen(ExpOut), ExpOut, Process->StdOut.Len, Process->StdOut.Ptr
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
