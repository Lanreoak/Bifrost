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
#include <string.h>
#include <unistd.h>

#include "bifrost.h"

//+-------------------------------------------------------------------------------------------------------------+
//| Writes the contents of the provided buffer into the open file / stream until completion or until an error   |
//| that is not EINTR is detected, escaping every control character encountered.                                |
//+-------------------------------------------------------------------------------------------------------------+
//| PARAMETERS:                                                                                                 |
//| * strbuf is the user provided buffer to read from.                                                          |
//| * buflen is the total number of bytes to write into the file / stream.                                      |
//| * fileptr is the FILE pointer of a file / stream opened for writing.                                        |
//+-------------------------------------------------------------------------------------------------------------+
//| INVARIANTS:                                                                                                 |
//| * strbuf must be a non-NULL string pointer.                                                                 |
//| * fileptr must be a valid FILE pointer of a file / stream opened for writing.                               |
//| * buflen must be >= 0.                                                                                      |
//+-------------------------------------------------------------------------------------------------------------+
//| RETURN VALUE:                                                                                               |
//| This function will return 0 on success. On detected errors, errno is set accordingly and -1 is returned.    |
//+-------------------------------------------------------------------------------------------------------------+
static int bifrost_fwrite_escaped_(const char *strbuf, size_t buflen, FILE *fileptr) {
	if (buflen == 0) {
		return 0;
	}

	char escbuf[5] = { '\\', '\0', '\0', '\0', '\0' };

	const char *hexdigits = "0123456789ABCDEF";
	size_t tmplen = 0;

	for (size_t cursor = 0; cursor != buflen; cursor += 1) {
		if (strbuf[cursor] >= 32 && strbuf[cursor] <= 126) {
			tmplen += 1;
			continue;
		}

		if (bifrost_fwriteall(strbuf + (cursor - tmplen), tmplen, fileptr, 0) == -1) {
			return -1;
		}

		switch (strbuf[cursor]) {
			case '\0': {
				escbuf[1] = '0';
				escbuf[2] = '\0';
				break;
			};
			case '\a': {
				escbuf[1] = 'a';
				escbuf[2] = '\0';
				break;
			};
			case '\b': {
				escbuf[1] = 'b';
				escbuf[2] = '\0';
				break;
			};
			case '\f': {
				escbuf[1] = 'f';
				escbuf[2] = '\0';
				break;
			};
			case '\n': {
				escbuf[1] = 'n';
				escbuf[2] = '\n';
				escbuf[3] = '\0';
				break;
			};
			case '\r': {
				escbuf[1] = 'r';
				escbuf[2] = '\0';
				break;
			};
			case '\t': {
				escbuf[1] = 't';
				escbuf[2] = '\0';
				break;
			};
			case '\v': {
				escbuf[1] = 'v';
				escbuf[2] = '\0';
				break;
			};
			default: {
				unsigned char ch = (unsigned char)strbuf[cursor];
				escbuf[1] = 'x';
				escbuf[2] = hexdigits[(ch >> 4) & 15];
				escbuf[3] = hexdigits[ch & 15];
				break;
			};
		}

		if (bifrost_fwriteall(escbuf, strlen(escbuf), fileptr, 0) == -1) {
			return -1;
		}

		tmplen = 0;
	}

	return (tmplen == buflen) ? bifrost_fwriteall(strbuf, buflen, fileptr, 0) : 0;
}

//+-------------------------------------------------------------------------------------------------------------+
//| Executes the provided command as a child process, waits for it to finish then captures and compares the     |
//| contents of its standard streams and exit code with the provided values.                                    |
//+-------------------------------------------------------------------------------------------------------------+
//| PARAMETERS:                                                                                                 |
//| * outstr is the structure to collect the standard output stream of the child process into.                  |
//| * errstr is the structure to collect the standard error stream of the child process into.                   |
//| * exitcode is the pointer to store the exit code of the child process.                                      |
//| * command is the program / argument to run / execute in the child process.                                  |
//| * input is the command / argument to pass to the standard input of the child process.                       |
//| * output is the result expected from the standard error stream of the child process.                        |
//| * error is the result expected from the standard error stream of the child process.                         |
//| * retval is the exit code expected from the child process.                                                  |
//+-------------------------------------------------------------------------------------------------------------+
//| INVARIANTS:                                                                                                 |
//| * outstr, errstr must non-NULL pointers to bifrost_string structures.                                       |
//| * exitcode, command must be non-NULL pointers. Additionally, command must be a non-empty string.            |
//| * input, output, error must be valid string pointers.                                                       |
//+-------------------------------------------------------------------------------------------------------------+
//| RETURN VALUE:                                                                                               |
//| This function will print a message to the standard error stream and will return 0 on success or -1 on       |
//| test assertion failures.                                                                                    |
//+-------------------------------------------------------------------------------------------------------------+
int bifrost_runtest(struct bifrost_string *outstr, struct bifrost_string *errstr, int *exitcode, const char *command, const char *input, const char *output, const char *error, int retval) {
	static int isterminal = -1;

	if (isterminal == -1) {
		isterminal = isatty(STDERR_FILENO);
	}

	const char *boldred   = (isterminal != 1) ? "" : "\x1B[1;31m";
	const char *boldgreen = (isterminal != 1) ? "" : "\x1B[1;32m";
	const char *resetcol  = (isterminal != 1) ? "" : "\x1B[00m";

	*exitcode = -1;
	outstr->strlen = 0;
	errstr->strlen = 0;

	if (bifrost_runcommand(outstr, errstr, exitcode, command, input) != 0) {
		(void)fprintf(stderr, "failed to run test `%s': %s\n", command, strerror(errno));
		return -1;
	}

	if ((error == NULL && errstr->strlen != 0) || (error != NULL && strcmp(errstr->strbuf, error) != 0)) {
		(void)fprintf(
			stderr,
			"\n%s[-] TEST FAILED%s: `%s'\n"
			"+---------------------------------------------------------------------------------------------------------------+\n"
			"| Expected standard error.                                                                                      |\n"
			"+---------------------------------------------------------------------------------------------------------------+\n",
			boldred, resetcol, command
		);

		(error == NULL) ? (void)fprintf(stderr, "''\n") : (void)bifrost_fwrite_escaped_(error, strlen(error), stderr);

		(void)fprintf(
			stderr,
			"\n"
			"+---------------------------------------------------------------------------------------------------------------+\n"
			"| Actual standard error.                                                                                        |\n"
			"+---------------------------------------------------------------------------------------------------------------+\n"
		);

		(void)bifrost_fwrite_escaped_(errstr->strbuf, errstr->strlen, stderr);
		(void)fprintf(stderr, "\n");
		return -1;
	}

	if ((output == NULL && outstr->strlen != 0) || (output != NULL && strcmp(outstr->strbuf, output) != 0)) {
		(void)fprintf(
			stderr,
			"\n%s[-] TEST FAILED%s: `%s'\n"
			"+---------------------------------------------------------------------------------------------------------------+\n"
			"| Expected standard output.                                                                                     |\n"
			"+---------------------------------------------------------------------------------------------------------------+\n",
			boldred, resetcol, command
		);

		(output == NULL) ? (void)fprintf(stderr, "''\n") : (void)bifrost_fwrite_escaped_(output, strlen(output), stderr);

		(void)fprintf(
			stderr,
			"\n"
			"+---------------------------------------------------------------------------------------------------------------+\n"
			"| Actual standard output.                                                                                       |\n"
			"+---------------------------------------------------------------------------------------------------------------+\n"
		);

		(void)bifrost_fwrite_escaped_(outstr->strbuf, outstr->strlen, stderr);
		(void)fprintf(stderr, "\n");
		return -1;
	}

	if (*exitcode != retval) {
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
			boldred, resetcol, command, retval, *exitcode
		);
		return -1;
	}

	(void)fprintf(stderr, "%s[+] TEST PASSED%s: `%s'\n", boldgreen, resetcol, command);
	return 0;
}
