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
#include <inttypes.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "bifrost.h"

static int BifrostTestParseInt__(void) {
	//+-----------------------------------------------------------------------------------------------------+
	//| Test unsigned integer parsing.                                                                      |
	//+-----------------------------------------------------------------------------------------------------+
	{
		const char *Digits[] = { "00", "0", "65535", "32768", "7337", "2323", "2222", "11111" };

		for (size_t Index = 0; Index < sizeof(Digits) / sizeof(Digits[0]); Index += 1) {
			unsigned short Result = 0;

			errno = 0;
			BIFROST_PARSE_INT(Digits[Index], Result, 10);

			if (errno != 0) {
				(void)fprintf(stderr, "failed to parse unsigned short '%s': %s\n", Digits[Index], strerror(errno));
				return -1;
			}

			(void)fprintf(stderr, "[+] TEST PASSED: parsed unsigned short '%s' -> '%d'\n", Digits[Index], Result);
		}
	}

	//+-----------------------------------------------------------------------------------------------------+
	//| Test signed integer parsing.                                                                        |
	//+-----------------------------------------------------------------------------------------------------+
	{
		const char *Digits[] = { "0", "00", "32767", "-32768", "-7337", "2323", "2222", "11111", "-11111" };

		for (size_t Index = 0; Index < sizeof(Digits) / sizeof(Digits[0]); Index += 1) {
			signed short Result = 0;

			errno = 0;
			BIFROST_PARSE_INT(Digits[Index], Result, 10);

			if (errno != 0) {
				(void)fprintf(stderr, "failed to parse signed short '%s': %s\n", Digits[Index], strerror(errno));
				return -1;
			}

			(void)fprintf(stderr, "[+] TEST PASSED: parsed signed short '%s' -> '%d'\n", Digits[Index], Result);
		}
	}

	//+-----------------------------------------------------------------------------------------------------+
	//| Test base 16 unsigned integer parsing.                                                              |
	//+-----------------------------------------------------------------------------------------------------+
	{
		const char *Digits[] = { "0x00", "0x55", "0x327", "0x733", "0x232", "0x22", "0x1111", "2323", "1455" };

		for (size_t Index = 0; Index < sizeof(Digits) / sizeof(Digits[0]); Index += 1) {
			unsigned short Result = 0;

			errno = 0;
			BIFROST_PARSE_INT(Digits[Index], Result, 16);

			if (errno != 0) {
				(void)fprintf(stderr, "failed to parse base 16 unsigned short '%s': %s\n", Digits[Index], strerror(errno));
				return -1;
			}

			(void)fprintf(stderr, "[+] TEST PASSED: parsed base 16 unsigned short '%s' -> '%X'\n", Digits[Index], Result);
		}
	}

	//+-----------------------------------------------------------------------------------------------------+
	//| Test base 16 signed integer parsing.                                                                |
	//+-----------------------------------------------------------------------------------------------------+
	{
		const char *Digits[] = { "0x00", "0x3276", "-0x368", "-0x733", "2323", "2222", "1111", "-1111" };

		for (size_t Index = 0; Index < sizeof(Digits) / sizeof(Digits[0]); Index += 1) {
			signed short Result = 0;

			errno = 0;
			BIFROST_PARSE_INT(Digits[Index], Result, 16);

			if (errno != 0) {
				(void)fprintf(stderr, "failed to parse base 16 signed short '%s': %s\n", Digits[Index], strerror(errno));
				return -1;
			}

			(void)fprintf(stderr, "[+] TEST PASSED: parsed base 16 signed short '%s' -> '%X'\n", Digits[Index], Result);
		}
	}

	//+-----------------------------------------------------------------------------------------------------+
	//| Test base 0 unsigned integer parsing.                                                               |
	//+-----------------------------------------------------------------------------------------------------+
	{
		const char *Digits[] = { "0x00", "0x55", "0x327", "0x733", "0x232", "0x22", "0x1111" };

		for (size_t Index = 0; Index < sizeof(Digits) / sizeof(Digits[0]); Index += 1) {
			unsigned short Result = 0;

			errno = 0;
			BIFROST_PARSE_INT(Digits[Index], Result, 0);

			if (errno != 0) {
				(void)fprintf(stderr, "failed to parse base 0 unsigned short '%s': %s\n", Digits[Index], strerror(errno));
				return -1;
			}

			(void)fprintf(stderr, "[+] TEST PASSED: parsed base 0 unsigned short '%s' -> '%X'\n", Digits[Index], Result);
		}
	}

	//+-----------------------------------------------------------------------------------------------------+
	//| Test base 0 signed integer parsing.                                                                 |
	//+-----------------------------------------------------------------------------------------------------+
	{
		const char *Digits[] = { "0x00", "0x3276", "-0x368", "-0x733" };

		for (size_t Index = 0; Index < sizeof(Digits) / sizeof(Digits[0]); Index += 1) {
			signed short Result = 0;

			errno = 0;
			BIFROST_PARSE_INT(Digits[Index], Result, 0);

			if (errno != 0) {
				(void)fprintf(stderr, "failed to parse base 0 signed short '%s': %s\n", Digits[Index], strerror(errno));
				return -1;
			}

			(void)fprintf(stderr, "[+] TEST PASSED: parsed base 0 signed short '%s' -> '%X'\n", Digits[Index], Result);
		}
	}

	//+-----------------------------------------------------------------------------------------------------+
	//| Test unsigned integer parsing failures.                                                             |
	//+-----------------------------------------------------------------------------------------------------+
	{
		const char *Digits[] = { "-1", "-65535", "-32768", "-7337", "-2323", "-2222", "111111111", "65536", "233m", " 233", "233 ", "0x200" };

		for (size_t Index = 0; Index < sizeof(Digits) / sizeof(Digits[0]); Index += 1) {
			unsigned short Result = 0;

			errno = 0;
			BIFROST_PARSE_INT(Digits[Index], Result, 10);

			if (errno == 0 || Result != 0) {
				(void)fprintf(stderr, "unsigned short '%s' did not fail to parse\n", Digits[Index]);
				return -1;
			}

			(void)fprintf(stderr, "[+] TEST PASSED: failed to parsed unsigned short '%s': %s\n", Digits[Index], strerror(errno));
		}
	}

	//+-----------------------------------------------------------------------------------------------------+
	//| Test signed integer parsing failures.                                                               |
	//+-----------------------------------------------------------------------------------------------------+
	{
		const char *Digits[] = { "32768", "-32769", "-7337222", "23232323", "2222 ", " 11111", "0x111" };

		for (size_t Index = 0; Index < sizeof(Digits) / sizeof(Digits[0]); Index += 1) {
			signed short Result = 0;

			errno = 0;
			BIFROST_PARSE_INT(Digits[Index], Result, 10);

			if (errno == 0 || Result != 0) {
				(void)fprintf(stderr, "signed short '%s' did not fail to parse\n", Digits[Index]);
				return -1;
			}

			(void)fprintf(stderr, "[+] TEST PASSED: failed to parsed signed short '%s': %s\n", Digits[Index], strerror(errno));
		}
	}

	return 0;
}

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

	//+-----------------------------------------------------------------------------------------------------+
	//| NUL.                                                                                                |
	//+-----------------------------------------------------------------------------------------------------+
	if (BifrostRunCommand(&StdOut, &StdErr, &ExitCode, "", NULL) != -1 || errno != EINVAL) {
		(void)fprintf(stderr, "\n[-] TEST FAILED: Passing NUL to BifrostRunCommand should have failed with EINVAL\n\n");
	}

	//+-----------------------------------------------------------------------------------------------------+
	//| NULL.                                                                                               |
	//+-----------------------------------------------------------------------------------------------------+
	if (BifrostRunCommand(&StdOut, &StdErr, &ExitCode, NULL, NULL) != -1 || errno != EINVAL) {
		(void)fprintf(stderr, "\n[-] TEST FAILED: Passing NULL to BifrostRunCommand should have failed with EINVAL\n\n");
	}

	//+-----------------------------------------------------------------------------------------------------+
	//| Test the string to integer parsing macro.                                                           |
	//+-----------------------------------------------------------------------------------------------------+
	(void)BifrostTestParseInt__();

	free(StdErr.StrBuf);
	free(StdOut.StrBuf);

	return EXIT_SUCCESS;
}

//+-------------------------------------------------------------------------------------------------------------+
//| ! _WIN32.                                                                                                   |
//+-------------------------------------------------------------------------------------------------------------+
#else

static int BifrostTestFioFunctions__(struct BifrostString *StdOut, struct BifrostString *StdErr, int *ExitCode, struct BifrostString *Expected) {
	FILE *FilePtr = NULL;

	const char *InputFile  = "test/src/main.c";
	const char *OutputFile = "test/test-main.c";

	if ((FilePtr = fopen(InputFile, "r")) == NULL) {
		(void)fprintf(stderr, "\nfailed to open '%s': %s\n", InputFile, strerror(errno));
		return -1;
	}

	if (BifrostFreadAll(&Expected->StrBuf, &Expected->StrLen, &Expected->StrCap, FilePtr, BIFROST_IO_SIZEHINT | BIFROST_IO_NOBUFFER) == -1 || Expected->StrLen == 0) {
		(void)fprintf(stderr, "\nfailed to read from '%s': %s\n", InputFile, strerror(errno));
		(void)fclose(FilePtr);
		return -1;
	}

	(void)fclose(FilePtr);
	Expected->StrBuf[Expected->StrLen] = '\0';

	if ((FilePtr = fopen(OutputFile, "w")) == NULL) {
		(void)fprintf(stderr, "\nfailed to open '%s': %s\n", OutputFile, strerror(errno));
		return -1;
	}

	if (BifrostFwriteAll(Expected->StrBuf, Expected->StrLen, FilePtr, BIFROST_IO_NOBUFFER) == -1) {
		(void)fprintf(stderr, "\nfailed to write into '%s': %s\n", OutputFile, strerror(errno));
		(void)fclose(FilePtr);
		return -1;
	}

	(void)fclose(FilePtr);

	//+-----------------------------------------------------------------------------------------------------+
	//| cat test/src/main.c.                                                                                |
	//+-----------------------------------------------------------------------------------------------------+
	(void)BifrostRunTest(
		StdOut,
		StdErr,
		ExitCode,
		"/bin/cat test/src/main.c",
		NULL,
		Expected->StrBuf,
		NULL,
		0
	);

	//+-----------------------------------------------------------------------------------------------------+
	//| cat test/test-main.c.                                                                               |
	//+-----------------------------------------------------------------------------------------------------+
	(void)BifrostRunTest(
		StdOut,
		StdErr,
		ExitCode,
		"/bin/cat test/test-main.c",
		NULL,
		Expected->StrBuf,
		NULL,
		0
	);

	return 0;
}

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
	//| NUL.                                                                                                |
	//+-----------------------------------------------------------------------------------------------------+
	if (BifrostRunCommand(&StdOut, &StdErr, &ExitCode, "", NULL) != -1 || errno != EINVAL) {
		(void)fprintf(stderr, "\n[-] TEST FAILED: Passing NUL to BifrostRunCommand should have failed with EINVAL\n\n");
	}

	//+-----------------------------------------------------------------------------------------------------+
	//| NULL.                                                                                               |
	//+-----------------------------------------------------------------------------------------------------+
	if (BifrostRunCommand(&StdOut, &StdErr, &ExitCode, NULL, NULL) != -1 || errno != EINVAL) {
		(void)fprintf(stderr, "\n[-] TEST FAILED: Passing NULL to BifrostRunCommand should have failed with EINVAL\n\n");
	}

	//+-----------------------------------------------------------------------------------------------------+
	//| ls test/src/main.c.                                                                                 |
	//+-----------------------------------------------------------------------------------------------------+
	(void)BifrostRunTest(
		&StdOut,
		&StdErr,
		&ExitCode,
		"/bin/ls test/src/main.c",
		NULL,
		"test/src/main.c\n",
		NULL,
		0
	);

	//+-----------------------------------------------------------------------------------------------------+
	//| Test the string to integer parsing macro.                                                           |
	//+-----------------------------------------------------------------------------------------------------+
	(void)BifrostTestParseInt__();

	//+-----------------------------------------------------------------------------------------------------+
	//| Test the BifrostF{read, write}All family of functions.                                              |
	//+-----------------------------------------------------------------------------------------------------+
	{
		struct BifrostString Expected = { 0 };
		(void)BifrostTestFioFunctions__(&StdOut, &StdErr, &ExitCode, &Expected);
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
