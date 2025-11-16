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

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "bifrost.h"

//+-------------------------------------------------------------------------------------------------------------+
//| Handles Windows support.                                                                                    |
//+-------------------------------------------------------------------------------------------------------------+
#ifdef _WIN32

int main(void) {
	struct BifrostString StdOut = { .StrBuf = NULL, .StrLen = 0, .StrCap = 0 };
	struct BifrostString StdErr = { .StrBuf = NULL, .StrLen = 0, .StrCap = 0 };
	int ExitCode = -1;

	//+-----------------------------------------------------------------------------------------------------+
	//| where cmd.exe.                                                                                      |
	//+-----------------------------------------------------------------------------------------------------+
	(void)BifrostRunTest(
		&StdOut,
		&StdErr,
		&ExitCode,
		"where cmd.exe",
		NULL,
		"C:\\windows\\system32\\cmd.exe\r\n",
		NULL,
		0
	);

	//+-----------------------------------------------------------------------------------------------------+
	//| where does\not\exist.                                                                               |
	//+-----------------------------------------------------------------------------------------------------+
	(void)BifrostRunTest(
		&StdOut,
		&StdErr,
		&ExitCode,
		"where does\\not\\exist",
		NULL,
		NULL,
		"File not found\r\n",
		1
	);

	free(StdErr.StrBuf);
	free(StdOut.StrBuf);

	return EXIT_SUCCESS;
}

//+-------------------------------------------------------------------------------------------------------------+
//| ! _WIN32.                                                                                                   |
//+-------------------------------------------------------------------------------------------------------------+
#else

int main(void) {
	struct BifrostString StdOut = { .StrBuf = NULL, .StrLen = 0, .StrCap = 0 };
	struct BifrostString StdErr = { .StrBuf = NULL, .StrLen = 0, .StrCap = 0 };
	int ExitCode = -1;

	//+-----------------------------------------------------------------------------------------------------+
	//| rm /does/not/exist.                                                                                 |
	//+-----------------------------------------------------------------------------------------------------+
	(void)BifrostRunTest(
		&StdOut,
		&StdErr,
		&ExitCode,
		"/bin/rm /does/not/exist",
		NULL,
		NULL,
		"/bin/rm: cannot remove '/does/not/exist': No such file or directory\n",
		1
	);

	//+-----------------------------------------------------------------------------------------------------+
	//| rm -i /bin/rm.                                                                                      |
	//+-----------------------------------------------------------------------------------------------------+
	(void)BifrostRunTest(
		&StdOut,
		&StdErr,
		&ExitCode,
		"/bin/rm -i /bin/rm",
		"n",
		NULL,
		"/bin/rm: remove write-protected regular file '/bin/rm'? ",
		0
	);

	//+-----------------------------------------------------------------------------------------------------+
	//| rm -i\xFF.                                                                                          |
	//+-----------------------------------------------------------------------------------------------------+
	(void)BifrostRunTest(
		&StdOut,
		&StdErr,
		&ExitCode,
		"rm -i\xFF",
		"n",
		NULL,
		"rm: invalid option -- '\xFF'\n"
		"Try 'rm --help' for more information.\n",
		1
	);

	//+-----------------------------------------------------------------------------------------------------+
	//| cat /root/.bashrc.                                                                                  |
	//+-----------------------------------------------------------------------------------------------------+
	(void)BifrostRunTest(
		&StdOut,
		&StdErr,
		&ExitCode,
		"/bin/cat /root/.bashrc",
		NULL,
		NULL,
		"/bin/cat: /root/.bashrc: Permission denied\n",
		1
	);

	//+-----------------------------------------------------------------------------------------------------+
	//| ls test/src/main.c.                                                                                 |
	//+-----------------------------------------------------------------------------------------------------+
	(void)BifrostRunTest(&StdOut, &StdErr, &ExitCode, "/bin/ls test/src/main.c", NULL, "test/src/main.c\n", NULL, 0);

	{
		struct BifrostString Expected = { 0 };
		FILE *FilePtr = NULL;

		const char *InputFile = "test/src/main.c";
		const char *OutputFile = "test/test-main.c";

		if ((FilePtr = fopen(InputFile, "r")) == NULL) {
			(void)fprintf(stderr, "\nfailed to open '%s': %s\n", InputFile, strerror(errno));
			abort();
		}

		if (BifrostFreadAll(&Expected.StrBuf, &Expected.StrLen, &Expected.StrCap, FilePtr, BIFROST_IO_SIZEHINT | BIFROST_IO_NOBUFFER) == -1) {
			(void)fprintf(stderr, "\nfailed to read from '%s': %s\n", InputFile, strerror(errno));
			abort();
		}

		(void)fclose(FilePtr);
		Expected.StrBuf[Expected.StrLen] = '\0';

		if ((FilePtr = fopen(OutputFile, "w")) == NULL) {
			(void)fprintf(stderr, "\nfailed to open '%s': %s\n", OutputFile, strerror(errno));
			abort();
		}

		if (BifrostFwriteAll(Expected.StrBuf, Expected.StrLen, FilePtr, BIFROST_IO_NOBUFFER) == -1) {
			(void)fprintf(stderr, "\nfailed to write into '%s': %s\n", OutputFile, strerror(errno));
			abort();
		}

		(void)fclose(FilePtr);

		//+---------------------------------------------------------------------------------------------+
		//| cat test/src/main.c.                                                                        |
		//+---------------------------------------------------------------------------------------------+
		(void)BifrostRunTest(
			&StdOut,
			&StdErr,
			&ExitCode,
			"/bin/cat test/src/main.c",
			NULL,
			Expected.StrBuf,
			NULL,
			0
		);

		//+---------------------------------------------------------------------------------------------+
		//| cat test/test-main.c.                                                                       |
		//+---------------------------------------------------------------------------------------------+
		(void)BifrostRunTest(
			&StdOut,
			&StdErr,
			&ExitCode,
			"/bin/cat test/test-main.c",
			NULL,
			Expected.StrBuf,
			NULL,
			0
		);

		free(Expected.StrBuf);
	}

	free(StdErr.StrBuf);
	free(StdOut.StrBuf);

	return EXIT_SUCCESS;
}

//+-------------------------------------------------------------------------------------------------------------+
//| _WIN32.                                                                                                     |
//+-------------------------------------------------------------------------------------------------------------+
#endif
