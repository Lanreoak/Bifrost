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
	struct bifrost_string outstr = { .strbuf = NULL, .strlen = 0, .strcap = 0 };
	struct bifrost_string errstr = { .strbuf = NULL, .strlen = 0, .strcap = 0 };
	int exitcode = -1;

	//+-----------------------------------------------------------------------------------------------------+
	//| where cmd.exe.                                                                                      |
	//+-----------------------------------------------------------------------------------------------------+
	(void)bifrost_runtest(
		&outstr,
		&errstr,
		&exitcode,
		"where cmd.exe",
		NULL,
		"C:\\windows\\system32\\cmd.exe\r\n",
		NULL,
		0
	);

	//+-----------------------------------------------------------------------------------------------------+
	//| where does\not\exist.                                                                               |
	//+-----------------------------------------------------------------------------------------------------+
	(void)bifrost_runtest(
		&outstr,
		&errstr,
		&exitcode,
		"where does\\not\\exist",
		NULL,
		NULL,
		"File not found\r\n",
		1
	);

	free(errstr.strbuf);
	free(outstr.strbuf);

	return EXIT_SUCCESS;
}

//+-------------------------------------------------------------------------------------------------------------+
//| _WIN32.                                                                                                     |
//+-------------------------------------------------------------------------------------------------------------+
#else

int main(void) {
	struct bifrost_string outstr = { .strbuf = NULL, .strlen = 0, .strcap = 0 };
	struct bifrost_string errstr = { .strbuf = NULL, .strlen = 0, .strcap = 0 };
	int exitcode = -1;

	//+-----------------------------------------------------------------------------------------------------+
	//| rm /does/not/exist.                                                                                 |
	//+-----------------------------------------------------------------------------------------------------+
	(void)bifrost_runtest(
		&outstr,
		&errstr,
		&exitcode,
		"/bin/rm /does/not/exist",
		NULL,
		NULL,
		"/bin/rm: cannot remove '/does/not/exist': No such file or directory\n",
		1
	);

	//+-----------------------------------------------------------------------------------------------------+
	//| rm -i /bin/rm.                                                                                      |
	//+-----------------------------------------------------------------------------------------------------+
	(void)bifrost_runtest(
		&outstr,
		&errstr,
		&exitcode,
		"/bin/rm -i /bin/rm",
		"n",
		NULL,
		"/bin/rm: remove write-protected regular file '/bin/rm'? ",
		0
	);

	//+-----------------------------------------------------------------------------------------------------+
	//| rm -i\xFF\n                                                                                          |
	//+-----------------------------------------------------------------------------------------------------+
	(void)bifrost_runtest(
		&outstr,
		&errstr,
		&exitcode,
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
	(void)bifrost_runtest(
		&outstr,
		&errstr,
		&exitcode,
		"/bin/cat /root/.bashrc",
		NULL,
		NULL,
		"/bin/cat: /root/.bashrc: Permission denied\n",
		1
	);

	//+-----------------------------------------------------------------------------------------------------+
	//| ls test/src/main.c.                                                                                 |
	//+-----------------------------------------------------------------------------------------------------+
	(void)bifrost_runtest(&outstr, &errstr, &exitcode, "/bin/ls test/src/main.c", NULL, "test/src/main.c\n", NULL, 0);

	{
		struct bifrost_string expected = { 0 };
		FILE *fileptr = NULL;

		const char *inputfile = "test/src/main.c";
		const char *outputfile = "test/test-main.c";

		if ((fileptr = fopen(inputfile, "r")) == NULL) {
			(void)fprintf(stderr, "\nfailed to open '%s': %s\n", inputfile, strerror(errno));
			return EXIT_FAILURE;
		}

		if (bifrost_freadall(&expected.strbuf, &expected.strlen, &expected.strcap, fileptr, BIFROST_IO_SIZEHINT | BIFROST_IO_NOBUFFER) == -1) {
			(void)fprintf(stderr, "\nfailed to read from '%s': %s\n", inputfile, strerror(errno));
			(void)fclose(fileptr);
			free(expected.strbuf);
			return EXIT_FAILURE;
		}

		(void)fclose(fileptr);
		expected.strbuf[expected.strlen] = '\0';

		if ((fileptr = fopen(outputfile, "w")) == NULL) {
			(void)fprintf(stderr, "\nfailed to open '%s': %s\n", outputfile, strerror(errno));
			free(expected.strbuf);
			return EXIT_FAILURE;
		}

		if (bifrost_fwriteall(expected.strbuf, expected.strlen, fileptr, BIFROST_IO_NOBUFFER) == -1) {
			(void)fprintf(stderr, "\nfailed to write into '%s': %s\n", outputfile, strerror(errno));
			(void)fclose(fileptr);
			free(expected.strbuf);
			return EXIT_FAILURE;
		}

		(void)fclose(fileptr);

		//+---------------------------------------------------------------------------------------------+
		//| cat test/src/main.c.                                                                        |
		//+---------------------------------------------------------------------------------------------+
		(void)bifrost_runtest(
			&outstr,
			&errstr,
			&exitcode,
			"/bin/cat test/src/main.c",
			NULL,
			expected.strbuf,
			NULL,
			0
		);

		//+---------------------------------------------------------------------------------------------+
		//| cat test/test-main.c.                                                                       |
		//+---------------------------------------------------------------------------------------------+
		(void)bifrost_runtest(
			&outstr,
			&errstr,
			&exitcode,
			"/bin/cat test/test-main.c",
			NULL,
			expected.strbuf,
			NULL,
			0
		);

		free(expected.strbuf);
	}

	free(errstr.strbuf);
	free(outstr.strbuf);

	return EXIT_SUCCESS;
}

//+-------------------------------------------------------------------------------------------------------------+
//| _WIN32.                                                                                                     |
//+-------------------------------------------------------------------------------------------------------------+
#endif
