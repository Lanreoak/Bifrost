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

#if defined(_WIN32)
	#define WIN32_LEAN_AND_MEAN (1)
	#include <windows.h>
#endif

static int BifrostTestMapError__(unsigned int WinErr, int ExpRet) {
	int RetVal = BifrostMapError(WinErr);

	if (ExpRet != RetVal) {
		(void)fprintf(
			stderr,
			"\n[-] TEST FAILED: WinErr: '%u'\n"
			"+===============================================================================================================+\n"
			"| Expected Result.                                                                                              |\n"
			"+===============================================================================================================+\n"
			"ErrNum: '%03d', Description: '%s'\n"
			"+===============================================================================================================+\n"
			"| Actual Result.                                                                                                |\n"
			"+===============================================================================================================+\n"
			"ErrNum: '%03d', Description: '%s'\n\n",
			WinErr, ExpRet, BifrostStrError(ExpRet), RetVal, BifrostStrError(RetVal)
		);
		return -1;
	}

	(void)fprintf(stderr, "[+] TEST PASSED: WinErr '%u' -> ExpRet '%d'\n", WinErr, RetVal);
	return 0;
}

static int BifrostTestStrError__(int ExpRet, const char *ErrStr) {
	const char *RetVal = BifrostStrError(ExpRet);

	if (strcmp(RetVal, ErrStr) != 0) {
		(void)fprintf(
			stderr,
			"\n[-] TEST FAILED: ExpRet: %d\n"
			"+===============================================================================================================+\n"
			"| Expected Result.                                                                                              |\n"
			"+===============================================================================================================+\n"
			"ErrNum: '%03d', Description: '%s'\n"
			"+===============================================================================================================+\n"
			"| Actual Result.                                                                                                |\n"
			"+===============================================================================================================+\n"
			"ErrNum: '%03d', Description: '%s'\n\n",
			ExpRet, ExpRet, ErrStr, ExpRet, RetVal
		);
		return -1;
	}

	(void)fprintf(stderr, "[+] TEST PASSED: ExpRet: '%d', StrError: '%s'\n", ExpRet, RetVal);
	return 0;
}

int main(void) {
	(void)fprintf(
		stderr,
		"\n"
		"+===============================================================================================================+\n"
		"| Running BifrostMapError() tests.                                                                              |\n"
		"+===============================================================================================================+\n"
	);

	int Array[][2] = {
		#if defined(_WIN32)
			{
				ERROR_CANNOT_MAKE,
				ENOSPC
			},
			{
				ERROR_DISK_CHANGE,
				EXDEV
			},
			{
				ERROR_ACCOUNT_EXPIRED,
				EINVAL
			},
		#else
			{
				E2BIG,
				EINVAL
			},
			{
				EPERM,
				EINVAL
			},
			{
				EINVAL,
				EINVAL
			},
		#endif
	};

	for (size_t Index = 0; Index < BIFROST_ARRAY_SIZE(Array); Index += 1) {
		(void)BifrostTestMapError__((unsigned int)Array[Index][0], Array[Index][1]);
	}

	(void)fprintf(
		stderr,
		"\n"
		"+===============================================================================================================+\n"
		"| Running BifrostStrError() tests.                                                                              |\n"
		"+===============================================================================================================+\n"
	);

	struct Error { const char *Desc; int ExpRet; } Error[] = {
		{
			.Desc = "Success",
			.ExpRet = 0,
		},
		{
			.Desc = "Invalid argument",
			.ExpRet = EINVAL,
		},
		{
			.Desc = "Unknown error number",
			.ExpRet = 255,
		},
		{
			.Desc = "Unknown error number",
			.ExpRet = -1,
		},
		#if defined(_WIN32)
		{
			.Desc = "Too many symbolic links encountered",
			.ExpRet = BifrostMapError(ERROR_CANT_RESOLVE_FILENAME),
		},
		#else
		{
			.Desc = "Invalid argument",
			.ExpRet = BifrostMapError(ERANGE),
		},
		#endif
	};

	for (size_t Index = 0; Index < BIFROST_ARRAY_SIZE(Error); Index += 1) {
		(void)BifrostTestStrError__(Error[Index].ExpRet, Error[Index].Desc);
	}

	return EXIT_SUCCESS;
}
