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

#include <assert.h>
#include <bifrost.h>
#include <errno.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define BIFROST_TEST_FAILURE 0x1234
#define BIFROST_TEST_SUCCESS 0x4321

static void BifrostRunIntTest(const char *ArrBuf[], size_t ArrLen, intmax_t TypeMin, uintmax_t TypeMax, int Base, int Flag) {
	static int IsTerminal = -1;

	if (IsTerminal == -1) {
		IsTerminal = isatty(STDERR_FILENO);
	}

	const char *BoldRed   = (IsTerminal != 1) ? "" : "\x1B[1;31m";
	const char *BoldGreen = (IsTerminal != 1) ? "" : "\x1B[1;32m";
	const char *ResetColr = (IsTerminal != 1) ? "" : "\x1B[00m";

	intmax_t IResult = 0; uintmax_t UResult = 0;

	if ((Flag & BIFROST_TEST_SUCCESS) == BIFROST_TEST_SUCCESS) {
		for (size_t Index = 0; Index < ArrLen; Index += 1) {
			if (TypeMin < 0 && BifrostParseSInt(ArrBuf[Index], &IResult, TypeMin, (intmax_t)TypeMax, Base) == 0) {
				(void)fprintf(
					stderr,
					"%s[+] TEST PASSED%s: parsed signed base %d integer '%s' -> '%ji'\n",
					BoldGreen, ResetColr, Base, ArrBuf[Index], IResult
				);
			}
			else if (BifrostParseUInt(ArrBuf[Index], &UResult, (uintmax_t)TypeMin, TypeMax, Base) == 0) {
				(void)fprintf(
					stderr,
					"%s[+] TEST PASSED%s: parsed unsigned base %d integer '%s' -> '%ju'\n",
					BoldGreen, ResetColr, Base, ArrBuf[Index], UResult
				);
			}
			else {
				(void)fprintf(
					stderr,
					"\n%s[-] TEST FAILED%s: failed to parse '%s' as a base %d integer: %s\n",
					BoldRed, ResetColr, ArrBuf[Index], Base, strerror(errno)
				);
			}
		}
	}
	else {
		for (size_t Index = 0; Index < ArrLen; Index += 1) {
			if (TypeMin < 0 && BifrostParseSInt(ArrBuf[Index], &IResult, TypeMin, (intmax_t)TypeMax, Base) != -1) {
				(void)fprintf(
					stderr,
					"\n%s[-] TEST FAILED%s: parsed '%s' as a signed base %d integer: Expected parser failure, got '%ji' instead\n\n",
					BoldRed, ResetColr, ArrBuf[Index], Base, IResult
				);
			}
			else if (BifrostParseUInt(ArrBuf[Index], &UResult, (uintmax_t)TypeMin, TypeMax, Base) != -1) {
				(void)fprintf(
					stderr,
					"\n%s[-] TEST FAILED%s: parsed '%s' as an unsigned base %d integer: Expected parser failure, got '%ju' instead\n\n",
					BoldRed, ResetColr, ArrBuf[Index], Base, UResult
				);
			}
			else {
				(void)fprintf(
					stderr,
					"%s[+] TEST PASSED%s: parsing base %d integer from '%s' failed as expected: %s\n",
					BoldGreen, ResetColr, Base, ArrBuf[Index], strerror(errno)
				);
			}
		}
	}
}

static int BifrostRunCreateDirTest(const char *PathBuf, size_t PathLen, unsigned int Mode, int Flag) {
	static int IsTerminal = -1;

	if (IsTerminal == -1) {
		IsTerminal = isatty(STDERR_FILENO);
	}

	const char *BoldRed   = (IsTerminal != 1) ? "" : "\x1B[1;31m";
	const char *BoldGreen = (IsTerminal != 1) ? "" : "\x1B[1;32m";
	const char *ResetColr = (IsTerminal != 1) ? "" : "\x1B[00m";

	if ((Flag & BIFROST_TEST_SUCCESS) == BIFROST_TEST_SUCCESS) {
		if (BifrostCreateDir(PathBuf, PathLen, Mode, Flag) == -1) {
			(void)fprintf(stderr, "\n%s[+] TEST FAILED%s: failed to create directory '%s': %s\n\n", BoldRed, ResetColr, PathBuf, strerror(errno));
			return -1;
		}

		(void)fprintf(stderr, "%s[+] TEST PASSED%s: Created directory '%s'\n", BoldGreen, ResetColr, PathBuf);
	}
	else {
		if (BifrostCreateDir(PathBuf, PathLen, Mode, Flag) != -1) {
			(void)fprintf(stderr, "\n%s[-] TEST FAILED%s: Directory '%s' was created: Expected creation failure\n\n", BoldRed, ResetColr, PathBuf);
			return -1;
		}

		(void)fprintf(stderr, "%s[+] TEST PASSED%s: Creating directory '%s' failed as expected: %s\n", BoldGreen, ResetColr, PathBuf, strerror(errno));
	}

	return 0;
}

int main(void) {
	struct BifrostString StdOut = { 0 };
	struct BifrostString StdErr = { 0 };
	int ExitCode = -1;

	//+-----------------------------------------------------------------------------------------------------+
	//| Test unsigned integer parsing.                                                                      |
	//+-----------------------------------------------------------------------------------------------------+
	{
		const char *ArrBuf[] = { "00", "0", "65535", "32768", "7337", "2323", "2222", "11111" };
		BifrostRunIntTest(ArrBuf, sizeof(ArrBuf) / sizeof(ArrBuf[0]), 0, USHRT_MAX, 10, BIFROST_TEST_SUCCESS);
	}

	//+-----------------------------------------------------------------------------------------------------+
	//| Test signed integer parsing.                                                                        |
	//+-----------------------------------------------------------------------------------------------------+
	{
		const char *ArrBuf[] = { "0", "00", "32767", "-32768", "-7337", "2323", "2222", "11111", "-11111" };
		BifrostRunIntTest(ArrBuf, sizeof(ArrBuf) / sizeof(ArrBuf[0]), SHRT_MIN, SHRT_MAX, 10, BIFROST_TEST_SUCCESS);
	}

	//+-----------------------------------------------------------------------------------------------------+
	//| Test large unsigned integer parsing.                                                                |
	//+-----------------------------------------------------------------------------------------------------+
	{
		const char *ArrBuf[] = { "00", "0", "655343434343435", "32732323232332368", "12121217337", "2323", "2255555555555322", "11122222222222222211" };
		BifrostRunIntTest(ArrBuf, sizeof(ArrBuf) / sizeof(ArrBuf[0]), 0, UINTMAX_MAX, 10, BIFROST_TEST_SUCCESS);
	}

	//+-----------------------------------------------------------------------------------------------------+
	//| Test large signed integer parsing.                                                                  |
	//+-----------------------------------------------------------------------------------------------------+
	{
		const char *ArrBuf[] = { "00", "0", "-655343434343435", "-32732323232332368", "-12121217337", "2323", "2255555555555322", "-1112222222222222211" };
		BifrostRunIntTest(ArrBuf, sizeof(ArrBuf) / sizeof(ArrBuf[0]), INTMAX_MIN, INTMAX_MAX, 10, BIFROST_TEST_SUCCESS);
	}

	//+-----------------------------------------------------------------------------------------------------+
	//| Test base 16 unsigned integer parsing.                                                              |
	//+-----------------------------------------------------------------------------------------------------+
	{
		const char *ArrBuf[] = { "0x00", "0x55", "0x327", "0x733", "0x232", "0x22", "0x1111", "2323", "1455" };
		BifrostRunIntTest(ArrBuf, sizeof(ArrBuf) / sizeof(ArrBuf[0]), 0, USHRT_MAX, 16, BIFROST_TEST_SUCCESS);
	}

	//+-----------------------------------------------------------------------------------------------------+
	//| Test base 16 signed integer parsing.                                                                |
	//+-----------------------------------------------------------------------------------------------------+
	{
		const char *ArrBuf[] = { "0x00", "0x3276", "-0x368", "-0x733", "2323", "2222", "1111", "-1111" };
		BifrostRunIntTest(ArrBuf, sizeof(ArrBuf) / sizeof(ArrBuf[0]), SHRT_MIN, SHRT_MAX, 16, BIFROST_TEST_SUCCESS);
	}

	//+-----------------------------------------------------------------------------------------------------+
	//| Test base 0 unsigned integer parsing.                                                               |
	//+-----------------------------------------------------------------------------------------------------+
	{
		const char *ArrBuf[] = { "0x00", "0x55", "0x327", "0x733", "0x232", "0x22", "0x1111" };
		BifrostRunIntTest(ArrBuf, sizeof(ArrBuf) / sizeof(ArrBuf[0]), 0, USHRT_MAX, 0, BIFROST_TEST_SUCCESS);
	}

	//+-----------------------------------------------------------------------------------------------------+
	//| Test base 0 signed integer parsing.                                                                 |
	//+-----------------------------------------------------------------------------------------------------+
	{
		const char *ArrBuf[] = { "0x00", "0x3276", "-0x368", "-0x733" };
		BifrostRunIntTest(ArrBuf, sizeof(ArrBuf) / sizeof(ArrBuf[0]), SHRT_MIN, SHRT_MAX, 0, BIFROST_TEST_SUCCESS);
	}

	//+-----------------------------------------------------------------------------------------------------+
	//| Test unsigned integer parsing failures.                                                             |
	//+-----------------------------------------------------------------------------------------------------+
	{
		const char *ArrBuf[] = { "testing", "-1", "-65535", "-32768", "-7337", "-2323", "-2222", "111111111", "65536", "233m", " 233", "233 ", "0x200" };
		BifrostRunIntTest(ArrBuf, sizeof(ArrBuf) / sizeof(ArrBuf[0]), 0, USHRT_MAX, 10, BIFROST_TEST_FAILURE);
	}

	//+-----------------------------------------------------------------------------------------------------+
	//| Test signed integer parsing failures.                                                               |
	//+-----------------------------------------------------------------------------------------------------+
	{
		const char *ArrBuf[] = { "testing", "32768", "-32769", "-7337222", "23232323", "2222 ", " 11111", "0x111" };
		BifrostRunIntTest(ArrBuf, sizeof(ArrBuf) / sizeof(ArrBuf[0]), SHRT_MIN, SHRT_MAX, 10, BIFROST_TEST_FAILURE);
	}

	//+-----------------------------------------------------------------------------------------------------+
	//| Test large unsigned integer parsing failures.                                                       |
	//+-----------------------------------------------------------------------------------------------------+
	{
		const char *ArrBuf[] = { "testing", "-122222222222222222222222222222222222434", "-327m68", "-7337m", "-n2323", "22244444444444444444444444444444442" };
		BifrostRunIntTest(ArrBuf, sizeof(ArrBuf) / sizeof(ArrBuf[0]), 0, UINTMAX_MAX, 10, BIFROST_TEST_FAILURE);
	}

	//+-----------------------------------------------------------------------------------------------------+
	//| Test large signed integer parsing failures.                                                         |
	//+-----------------------------------------------------------------------------------------------------+
	{
		const char *ArrBuf[] = { "testing", "32768232243232323232233444444444444444444423232", "-32769m", "-73n37222", "-2323232333333333333333333333333333333333333" };
		BifrostRunIntTest(ArrBuf, sizeof(ArrBuf) / sizeof(ArrBuf[0]), INTMAX_MIN, INTMAX_MAX, 10, BIFROST_TEST_FAILURE);
	}

	#ifdef _WIN32
	{
		//+---------------------------------------------------------------------------------------------+
		//| where cmd.exe.                                                                              |
		//+---------------------------------------------------------------------------------------------+
		(void)BifrostRunTest(&StdOut, &StdErr, &ExitCode, "where cmd.exe", NULL, "C:\\windows\\system32\\cmd.exe\r\n", NULL, 0);

		//+---------------------------------------------------------------------------------------------+
		//| where does\not\exist.                                                                       |
		//+---------------------------------------------------------------------------------------------+
		(void)BifrostRunTest(&StdOut, &StdErr, &ExitCode, "where does\\not\\exist", NULL, NULL, "File not found\r\n", 1);

		//+---------------------------------------------------------------------------------------------+
		//| Test directory creation failure.                                                            |
		//+---------------------------------------------------------------------------------------------+
		{
			const char *StrBuf = "C:\\Windows\\System32\\explorer.exe";
			(void)BifrostRunCreateDirTest(StrBuf, strlen(StrBuf), 0755, BIFROST_TEST_FAILURE | BIFROST_PATH_CREATE_PARENTS);
			assert(errno == ENOTDIR);

			StrBuf = "does\\newfolder";
			(void)BifrostRunCreateDirTest(StrBuf, strlen(StrBuf), 0755, BIFROST_TEST_FAILURE);
			assert(errno == ENOENT);

			StrBuf = "cannot/possibly/even/begin/to/exist/newfolder";
			(void)BifrostRunCreateDirTest(StrBuf, strlen(StrBuf), 0755, BIFROST_TEST_FAILURE);
			assert(errno == ENOENT);
		}

		free(StdErr.StrBuf);
		free(StdOut.StrBuf);

		return EXIT_SUCCESS;
	}
	#endif

	//+-----------------------------------------------------------------------------------------------------+
	//| ls test/src/main.c.                                                                                 |
	//+-----------------------------------------------------------------------------------------------------+
	(void)BifrostRunTest(&StdOut, &StdErr, &ExitCode, "/bin/ls test/src/main.c", NULL, "test/src/main.c\n", NULL, 0);

	//+-----------------------------------------------------------------------------------------------------+
	//| rm /does/not/exist.                                                                                 |
	//+-----------------------------------------------------------------------------------------------------+
	{
		const char *ErrStr = "/bin/rm: cannot remove '/does/not/exist': No such file or directory\n";
		(void)BifrostRunTest(&StdOut, &StdErr, &ExitCode, "/bin/rm /does/not/exist", NULL, NULL, ErrStr, 1);
	}

	//+-----------------------------------------------------------------------------------------------------+
	//| rm -i /bin/rm.                                                                                      |
	//+-----------------------------------------------------------------------------------------------------+
	{
		const char *ErrStr = "/bin/rm: remove write-protected regular file '/bin/rm'? ";
		(void)BifrostRunTest(&StdOut, &StdErr, &ExitCode, "/bin/rm -i /bin/rm", "n", NULL, ErrStr, 0);
	}

	//+-----------------------------------------------------------------------------------------------------+
	//| rm -i\xFF.                                                                                          |
	//+-----------------------------------------------------------------------------------------------------+
	{
		const char *ErrStr = "rm: invalid option -- '\xFF'\n" "Try 'rm --help' for more information.\n";
		(void)BifrostRunTest(&StdOut, &StdErr, &ExitCode, "rm -i\xFF", "n", NULL, ErrStr, 1);

		size_t NewCap = StdErr.StrCap + 32;
		(void)BifrostRealloc((void **)&StdErr.StrBuf, &StdErr.StrCap, sizeof(StdErr.StrBuf[0]), NewCap, BIFROST_ALLOC_ZERO_RANGE);

		if (StdErr.StrCap != NewCap || StdErr.StrBuf[StdErr.StrCap - 1] != 0 || strcmp(StdErr.StrBuf, ErrStr) != 0) {
			fprintf(stderr, "fatal error: BifrostRealloc\n");
			abort();
		}
	}

	//+-----------------------------------------------------------------------------------------------------+
	//| cat /root/.bashrc.                                                                                  |
	//+-----------------------------------------------------------------------------------------------------+
	{
		const char *ErrStr = "/bin/cat: /root/.bashrc: Permission denied\n";
		(void)BifrostRunTest(&StdOut, &StdErr, &ExitCode, "/bin/cat /root/.bashrc", NULL, NULL, ErrStr, 1);
	}

	//+-----------------------------------------------------------------------------------------------------+
	//| Test directory creation failure.                                                                    |
	//+-----------------------------------------------------------------------------------------------------+
	{
		const char *StrBuf = "/does/not/exist";
		(void)BifrostRunCreateDirTest(StrBuf, strlen(StrBuf), 0755, BIFROST_TEST_FAILURE | BIFROST_PATH_CREATE_PARENTS);
		assert(errno == EACCES);

		StrBuf = "/does";
		(void)BifrostRunCreateDirTest(StrBuf, strlen(StrBuf), 0755, BIFROST_TEST_FAILURE);
		assert(errno == EACCES);

		StrBuf = "does/newfolder";
		(void)BifrostRunCreateDirTest(StrBuf, strlen(StrBuf), 0755, BIFROST_TEST_FAILURE);
		assert(errno == ENOENT);

		StrBuf = "/bin";
		(void)BifrostRunCreateDirTest(StrBuf, strlen(StrBuf), 0755, BIFROST_TEST_FAILURE);
		assert(errno == ENOTDIR);
	}

	//+-----------------------------------------------------------------------------------------------------+
	//| Test directory creation success.                                                                    |
	//+-----------------------------------------------------------------------------------------------------+
	{
		const char *StrBuf = "does/not/exist";
		(void)BifrostRunCreateDirTest(StrBuf, strlen(StrBuf), 0755, BIFROST_TEST_SUCCESS | BIFROST_PATH_CREATE_PARENTS);
		(void)BifrostRunCommand(NULL, NULL, &ExitCode, "rm -r does", NULL, 0);

		StrBuf = "trulyunruly";
		(void)BifrostRunCreateDirTest(StrBuf, strlen(StrBuf), 0755, BIFROST_TEST_SUCCESS);
		(void)BifrostRunCommand(NULL, NULL, &ExitCode, "rmdir trulyunruly", NULL, 0);
	}

	free(StdErr.StrBuf);
	free(StdOut.StrBuf);

	return EXIT_SUCCESS;
}
