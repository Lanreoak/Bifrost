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
			WinErr, ExpRet, strerror(ExpRet), RetVal, strerror(RetVal)
		);
		return -1;
	}

	(void)fprintf(stderr, "[+] TEST PASSED: WinErr '%u' -> errno '%d'\n", WinErr, RetVal);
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

	for (size_t Index = 0; Index < BIFROST_ARRLEN(Array); Index += 1) {
		(void)BifrostTestMapError__((unsigned int)Array[Index][0], Array[Index][1]);
	}

	return EXIT_SUCCESS;
}
