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
#include <stdlib.h>
#include <string.h>

//+-------------------------------------------------------------------------------------------------------------+
//| Generate and run tests for integer parsing.                                                                 |
//+-------------------------------------------------------------------------------------------------------------+
#define BIFROST_GENERATE_INT_TEST(Type__, Digits__, Base__) do {						\
	for (size_t Index__ = 0; Index__ < sizeof(Digits__) / sizeof(Digits__[0]); Index__ += 1) {		\
		Type__ Result__ = 0;										\
														\
		errno = 0;											\
		BIFROST_PARSE_INT(Digits__[Index__], Result__, Base__);						\
														\
		if (errno != 0) {										\
			(void)fprintf(										\
				stderr,										\
				"failed to parse base %s %s '%s': %s\n",					\
				#Base__,									\
				#Type__,									\
				Digits__[Index__],								\
				strerror(errno)									\
			);											\
			goto ExitFunction;									\
		}												\
														\
		(void)fprintf(											\
			stderr,											\
			"[+] TEST PASSED: parsed base %s %s '%s' -> '%d'\n",					\
			#Base__,										\
			#Type__,										\
			Digits__[Index__],									\
			Result__										\
		);												\
	}													\
} while (0)

int main(void) {
	struct BifrostString StdOut = { 0 };
	struct BifrostString StdErr = { 0 };
	int ExitCode = -1;

	//+-----------------------------------------------------------------------------------------------------+
	//| NUL.                                                                                                |
	//+-----------------------------------------------------------------------------------------------------+
	if (BifrostRunCommand(&StdOut, &StdErr, &ExitCode, "", NULL) != -1 || errno != EINVAL) {
		(void)fprintf(stderr, "\n[-] TEST FAILED: Passing NUL to BifrostRunCommand should have failed with EINVAL\n\n");
		goto ExitFunction;
	}

	//+-----------------------------------------------------------------------------------------------------+
	//| NULL.                                                                                               |
	//+-----------------------------------------------------------------------------------------------------+
	if (BifrostRunCommand(&StdOut, &StdErr, &ExitCode, NULL, NULL) != -1 || errno != EINVAL) {
		(void)fprintf(stderr, "\n[-] TEST FAILED: Passing NULL to BifrostRunCommand should have failed with EINVAL\n\n");
		goto ExitFunction;
	}

	//+-----------------------------------------------------------------------------------------------------+
	//| Test unsigned integer parsing.                                                                      |
	//+-----------------------------------------------------------------------------------------------------+
	{
		const char *Digits[] = { "00", "0", "65535", "32768", "7337", "2323", "2222", "11111" };
		BIFROST_GENERATE_INT_TEST(unsigned short, Digits, 10);
	}

	//+-----------------------------------------------------------------------------------------------------+
	//| Test signed integer parsing.                                                                        |
	//+-----------------------------------------------------------------------------------------------------+
	{
		const char *Digits[] = { "0", "00", "32767", "-32768", "-7337", "2323", "2222", "11111", "-11111" };
		BIFROST_GENERATE_INT_TEST(signed short, Digits, 10);
	}

	//+-----------------------------------------------------------------------------------------------------+
	//| Test base 16 unsigned integer parsing.                                                              |
	//+-----------------------------------------------------------------------------------------------------+
	{
		const char *Digits[] = { "0x00", "0x55", "0x327", "0x733", "0x232", "0x22", "0x1111", "2323", "1455" };
		BIFROST_GENERATE_INT_TEST(unsigned short, Digits, 16);
	}

	//+-----------------------------------------------------------------------------------------------------+
	//| Test base 16 signed integer parsing.                                                                |
	//+-----------------------------------------------------------------------------------------------------+
	{
		const char *Digits[] = { "0x00", "0x3276", "-0x368", "-0x733", "2323", "2222", "1111", "-1111" };
		BIFROST_GENERATE_INT_TEST(signed short, Digits, 16);
	}

	//+-----------------------------------------------------------------------------------------------------+
	//| Test base 0 unsigned integer parsing.                                                               |
	//+-----------------------------------------------------------------------------------------------------+
	{
		const char *Digits[] = { "0x00", "0x55", "0x327", "0x733", "0x232", "0x22", "0x1111" };
		BIFROST_GENERATE_INT_TEST(unsigned short, Digits, 0);
	}

	//+-----------------------------------------------------------------------------------------------------+
	//| Test base 0 signed integer parsing.                                                                 |
	//+-----------------------------------------------------------------------------------------------------+
	{
		const char *Digits[] = { "0x00", "0x3276", "-0x368", "-0x733" };
		BIFROST_GENERATE_INT_TEST(signed short, Digits, 0);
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
				goto ExitFunction;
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
				goto ExitFunction;
			}

			(void)fprintf(stderr, "[+] TEST PASSED: failed to parsed signed short '%s': %s\n", Digits[Index], strerror(errno));
		}
	}

	#ifdef _WIN32
		//+---------------------------------------------------------------------------------------------+
		//| where cmd.exe.                                                                              |
		//+---------------------------------------------------------------------------------------------+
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

		//+---------------------------------------------------------------------------------------------+
		//| where does\not\exist.                                                                       |
		//+---------------------------------------------------------------------------------------------+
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

		goto ExitFunction;
	#endif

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
	//| Test the BifrostF{read, write}All family of functions.                                              |
	//+-----------------------------------------------------------------------------------------------------+
	{
		FILE *FilePtr = NULL;

		const char *InputFile  = "test/src/main.c";
		const char *OutputFile = "test/test-main.c";

		struct BifrostString Expected = { 0 };

		if ((FilePtr = fopen(InputFile, "r")) == NULL) {
			(void)fprintf(stderr, "\nfailed to open '%s': %s\n", InputFile, strerror(errno));
			goto ReleaseResources;
		}

		if (BifrostFreadAll(&Expected.StrBuf, &Expected.StrLen, &Expected.StrCap, FilePtr, BIFROST_IO_SIZEHINT | BIFROST_IO_NOBUFFER) == -1) {
			(void)fprintf(stderr, "\nfailed to read from '%s': %s\n", InputFile, strerror(errno));
			goto ReleaseResources;
		}

		if (Expected.StrLen == 0) {
			(void)fprintf(stderr, "\nfailed to read from '%s': %s\n", InputFile, strerror(errno));
			goto ReleaseResources;
		}

		(void)fclose(FilePtr);
		FilePtr = NULL;

		Expected.StrBuf[Expected.StrLen] = '\0';

		if ((FilePtr = fopen(OutputFile, "w")) == NULL) {
			(void)fprintf(stderr, "\nfailed to open '%s': %s\n", OutputFile, strerror(errno));
			goto ReleaseResources;
		}

		if (BifrostFwriteAll(Expected.StrBuf, Expected.StrLen, FilePtr, BIFROST_IO_NOBUFFER) == -1) {
			(void)fprintf(stderr, "\nfailed to write into '%s': %s\n", OutputFile, strerror(errno));
			goto ReleaseResources;
		}

		(void)fclose(FilePtr);
		FilePtr = NULL;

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

		ReleaseResources: {
			if (FilePtr != NULL) {
				(void)fclose(FilePtr);
			}

			free(Expected.StrBuf);
		};
	}

	//+-----------------------------------------------------------------------------------------------------+
	//| Test BifrostCreateDir.                                                                              |
	//+-----------------------------------------------------------------------------------------------------+
	{
		if (BifrostCreateDir("does/not/exist", strlen("does/not/exist"), 0755, 0) != -1) {
			(void)fprintf(stderr, "\n[-] TEST FAILED: BifrostCreateDir created the missing parent directories.\n\n");
			goto ExitFunction;
		}

		if (BifrostCreateDir("does/not/exist", strlen("does/not/exist"), 0755, BIFROST_PATH_CREATE_PARENTS) != 0) {
			(void)fprintf(stderr, "\n[-] TEST FAILED: BifrostCreateDir failed: %s\n\n", strerror(errno));
			goto ExitFunction;
		}

		if (BifrostRunCommand(&StdOut, &StdErr, &ExitCode, "rm -r does", NULL) != 0) {
			(void)fprintf(stderr, "\n[-] TEST FAILED: Failed to remove test directory: %s\n\n", strerror(errno));
			goto ExitFunction;
		}

		if (BifrostCreateDir("does", strlen("does"), 0755, 0) != 0) {
			(void)fprintf(stderr, "\n[-] TEST FAILED: BifrostCreateDir failed: %s\n\n", strerror(errno));
			goto ExitFunction;
		}

		if (BifrostRunCommand(&StdOut, &StdErr, &ExitCode, "rmdir does", NULL) != 0) {
			(void)fprintf(stderr, "\n[-] TEST FAILED: Failed to remove test directory: %s\n\n", strerror(errno));
			goto ExitFunction;
		}

		(void)fprintf(stderr, "[+] TEST PASSED: BifrostCreateDir\n");
	}

	ExitFunction: {
		free(StdErr.StrBuf);
		free(StdOut.StrBuf);
	};

	return EXIT_SUCCESS;
}
