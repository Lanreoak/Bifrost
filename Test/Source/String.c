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

static int BifrostTestStringConcat__(const struct BifrostString *String, int RetVal, const char *ExpStr, size_t ExpLen, size_t ExpCap, int ExpRet) {
	if (RetVal != ExpRet) {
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
			ExpStr, -ExpRet, BifrostStrError(-ExpRet), -RetVal, BifrostStrError(-RetVal)
		);
		return -1;
	}

	if (strcmp(String->StrPtr, ExpStr) != 0 || String->StrLen != ExpLen || String->StrCap != ExpCap) {
		(void)fprintf(
			stderr,
			"\n[-] TEST FAILED: '%s'\n"
			"+===============================================================================================================+\n"
			"| Expected Result.                                                                                              |\n"
			"+===============================================================================================================+\n"
			"StrLen: '%zu', StrCap: '%zu', StrPtr: '%s'\n"
			"+===============================================================================================================+\n"
			"| Actual Result.                                                                                                |\n"
			"+===============================================================================================================+\n"
			"StrLen: '%zu', StrCap: '%zu', StrPtr: '%s'\n\n",
			ExpStr, ExpLen, ExpCap, ExpStr, String->StrLen, String->StrCap, String->StrPtr
		);
		return -1;
	}

	(void)fprintf(stderr, "[+] TEST PASSED: StrLen: '%zu', StrCap: '%zu', StrPtr: '%s'\n", String->StrLen, String->StrCap, String->StrPtr);
	return 0;
}

int main(void) {
	(void)fprintf(
		stderr,
		"\n"
		"+===============================================================================================================+\n"
		"| Running BifrostStringConcat() tests.                                                                          |\n"
		"+===============================================================================================================+\n"
	);

	struct TestArgs {
		const char *ExpStr;
		size_t ExpLen;
		size_t ExpCap;
		int RetVal;
		int ExpRet;
	};

	struct BifrostString String = { 0 };

	{
		struct TestArgs TestArgs = {
			.ExpStr = "TestStr: '0;38;2;71;128;97', TestInt: '232323'",
			.ExpLen = strlen(TestArgs.ExpStr),
			.ExpCap = TestArgs.ExpLen + 1,
			.RetVal = BifrostStringConcat(&String, 0, "TestStr: '%s', TestInt: '%zu'", "0;38;2;71;128;97", (size_t)232323),
			.ExpRet = 0,
		};

		(void)BifrostTestStringConcat__(&String, TestArgs.RetVal, TestArgs.ExpStr, TestArgs.ExpLen, TestArgs.ExpCap, TestArgs.ExpRet);
	};
	{
		struct TestArgs TestArgs = {
			.ExpStr = "TestStr: '0;38;2;71;128;97', TestInt: '232323' Testing 124, TestStr: '0;38;2;71;128;97', TestInt: '232323'",
			.ExpLen = strlen(TestArgs.ExpStr),
			.ExpCap = TestArgs.ExpLen + 1,
			.RetVal = BifrostStringConcat(&String, 0, " Testing 124, TestStr: '%s', TestInt: '%d'", "0;38;2;71;128;97", 232323),
			.ExpRet = 0,
		};

		(void)BifrostTestStringConcat__(&String, TestArgs.RetVal, TestArgs.ExpStr, TestArgs.ExpLen, TestArgs.ExpCap, TestArgs.ExpRet);
	};
	{
		struct TestArgs TestArgs = {
			.ExpStr = "Testing 124, TestStr: '0;38;2;71;128;97', TestInt: '232323'\r\r",
			.ExpLen = strlen(TestArgs.ExpStr),
			.ExpCap = String.StrCap,
			.RetVal = BifrostStringConcat(&String, BIFROST_STRING_ZERO_LENGTH, "Testing 124, TestStr: '%s', TestInt: '%d'\r\r", "0;38;2;71;128;97", 232323),
			.ExpRet = 0,
		};

		(void)BifrostTestStringConcat__(&String, TestArgs.RetVal, TestArgs.ExpStr, TestArgs.ExpLen, TestArgs.ExpCap, TestArgs.ExpRet);
	};

	BifrostFree((void **)&String.StrPtr, String.StrCap, sizeof(*String.StrPtr), BIFROST_MEM_ZERO_RANGE);
	return EXIT_SUCCESS;
}
