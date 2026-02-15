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
#include <limits.h>
#include <stdlib.h>
#include <string.h>

static int BifrostTestParseInt__(const char *InpPtr, void *OutPtr, intmax_t TypeMin, uintmax_t TypeMax, int Base, void *Result, int ExpRet) {
	int RetVal = BifrostParseInt(InpPtr, OutPtr, TypeMin, TypeMax, Base);

	if (ExpRet != RetVal) {
		(void)fprintf(
			stderr,
			"\n[-] TEST FAILED: InpPtr: '%s'\n"
			"+===============================================================================================================+\n"
			"| Expected Result.                                                                                              |\n"
			"+===============================================================================================================+\n"
			"ErrNum: '%03d', Description: '%s'\n"
			"+===============================================================================================================+\n"
			"| Actual Result.                                                                                                |\n"
			"+===============================================================================================================+\n"
			"ErrNum: '%03d', Description: '%s'\n\n",
			InpPtr, -ExpRet, strerror(-ExpRet), -RetVal, strerror(-RetVal)
		);
		return -1;
	}

	if (RetVal < 0) {
		(void)fprintf(stderr, "[+] TEST PASSED: Parsing InpPtr: '%s', Base: '%d' failed as expected\n", InpPtr, Base);
		return 0;
	}

	if (TypeMin < 0) {
		if (*(intmax_t *)Result != *(intmax_t *)OutPtr) {
			(void)fprintf(
				stderr,
				"\n[-] TEST FAILED: InpPtr: '%s'\n"
				"+===============================================================================================================+\n"
				"| Expected Result.                                                                                              |\n"
				"+===============================================================================================================+\n"
				"OutPtr: '%ji'\n"
				"+===============================================================================================================+\n"
				"| Actual Result.                                                                                                |\n"
				"+===============================================================================================================+\n"
				"OutPtr: '%ji'\n\n",
				InpPtr, *(intmax_t *)Result, *(intmax_t *)OutPtr
			);
			return -1;
		}

		(void)fprintf(stderr, "[+] TEST PASSED: Parsed InpPtr: '%s', Base: '%d' -> OutPtr: '%ji'\n", InpPtr, Base, *(intmax_t *)OutPtr);
		return 0;
	}
	else {
		if (*(uintmax_t *)Result != *(uintmax_t *)OutPtr) {
			(void)fprintf(
				stderr,
				"\n[-] TEST FAILED: InpPtr: '%s'\n"
				"+===============================================================================================================+\n"
				"| Expected Result.                                                                                              |\n"
				"+===============================================================================================================+\n"
				"OutPtr: '%ju'\n"
				"+===============================================================================================================+\n"
				"| Actual Result.                                                                                                |\n"
				"+===============================================================================================================+\n"
				"OutPtr: '%ju'\n\n",
				InpPtr, *(uintmax_t *)Result, *(uintmax_t *)OutPtr
			);
			return -1;
		}

		(void)fprintf(stderr, "[+] TEST PASSED: Parsed InpPtr: '%s', Base: '%d' -> OutPtr: '%ju'\n", InpPtr, Base, *(uintmax_t *)OutPtr);
		return 0;
	}
}

int main(void) {
	(void)fprintf(
		stderr,
		"\n"
		"+===============================================================================================================+\n"
		"| Running BifrostParseInt() tests.                                                                              |\n"
		"+===============================================================================================================+\n"
	);

	struct TestArgs {
		const char *InpPtr;
		union { uintmax_t U; intmax_t I; } OutPtr;
		union { uintmax_t U; intmax_t I; } Result;
		intmax_t TypeMin;
		uintmax_t TypeMax;
		int Base;
		int ExpRet;
	};

	struct TestArgs TestArgs[] = {
		//+=============================================================================================+
		//| Test unsigned integer parsing.                                                              |
		//+=============================================================================================+
		{ .InpPtr = "00",    .OutPtr.U = 0, .Result.U = 0,     .TypeMin = 0, .TypeMax = USHRT_MAX, .Base = 10, .ExpRet = 0 },
		{ .InpPtr = "0",     .OutPtr.U = 0, .Result.U = 0,     .TypeMin = 0, .TypeMax = USHRT_MAX, .Base = 10, .ExpRet = 0 },
		{ .InpPtr = "65535", .OutPtr.U = 0, .Result.U = 65535, .TypeMin = 0, .TypeMax = USHRT_MAX, .Base = 10, .ExpRet = 0 },
		{ .InpPtr = "32768", .OutPtr.U = 0, .Result.U = 32768, .TypeMin = 0, .TypeMax = USHRT_MAX, .Base = 10, .ExpRet = 0 },
		{ .InpPtr = "7337",  .OutPtr.U = 0, .Result.U = 7337,  .TypeMin = 0, .TypeMax = USHRT_MAX, .Base = 10, .ExpRet = 0 },
		{ .InpPtr = "2323",  .OutPtr.U = 0, .Result.U = 2323,  .TypeMin = 0, .TypeMax = USHRT_MAX, .Base = 10, .ExpRet = 0 },
		{ .InpPtr = "2222",  .OutPtr.U = 0, .Result.U = 2222,  .TypeMin = 0, .TypeMax = USHRT_MAX, .Base = 10, .ExpRet = 0 },
		{ .InpPtr = "11111", .OutPtr.U = 0, .Result.U = 11111, .TypeMin = 0, .TypeMax = USHRT_MAX, .Base = 10, .ExpRet = 0 },

		//+=============================================================================================+
		//| Test signed integer parsing.                                                                |
		//+=============================================================================================+
		{ .InpPtr = "00",     .OutPtr.I = 0, .Result.I = 0,      .TypeMin = SHRT_MIN, .TypeMax = SHRT_MAX, .Base = 10, .ExpRet = 0 },
		{ .InpPtr = "0",      .OutPtr.I = 0, .Result.I = 0,      .TypeMin = SHRT_MIN, .TypeMax = SHRT_MAX, .Base = 10, .ExpRet = 0 },
		{ .InpPtr = "32767",  .OutPtr.I = 0, .Result.I = 32767,  .TypeMin = SHRT_MIN, .TypeMax = SHRT_MAX, .Base = 10, .ExpRet = 0 },
		{ .InpPtr = "-32768", .OutPtr.I = 0, .Result.I = -32768, .TypeMin = SHRT_MIN, .TypeMax = SHRT_MAX, .Base = 10, .ExpRet = 0 },
		{ .InpPtr = "-7337",  .OutPtr.I = 0, .Result.I = -7337,  .TypeMin = SHRT_MIN, .TypeMax = SHRT_MAX, .Base = 10, .ExpRet = 0 },
		{ .InpPtr = "2323",   .OutPtr.I = 0, .Result.I = 2323,   .TypeMin = SHRT_MIN, .TypeMax = SHRT_MAX, .Base = 10, .ExpRet = 0 },
		{ .InpPtr = "2222",   .OutPtr.I = 0, .Result.I = 2222,   .TypeMin = SHRT_MIN, .TypeMax = SHRT_MAX, .Base = 10, .ExpRet = 0 },
		{ .InpPtr = "11111",  .OutPtr.I = 0, .Result.I = 11111,  .TypeMin = SHRT_MIN, .TypeMax = SHRT_MAX, .Base = 10, .ExpRet = 0 },
		{ .InpPtr = "-11111", .OutPtr.I = 0, .Result.I = -11111, .TypeMin = SHRT_MIN, .TypeMax = SHRT_MAX, .Base = 10, .ExpRet = 0 },

		//+=============================================================================================+
		//| Test large unsigned integer parsing.                                                        |
		//+=============================================================================================+
		{ .InpPtr = "00",                   .OutPtr.U = 0, .Result.U = 0,                     .TypeMin = 0, .TypeMax = UINTMAX_MAX, .Base = 10, .ExpRet = 0 },
		{ .InpPtr = "0",                    .OutPtr.U = 0, .Result.U = 0,                     .TypeMin = 0, .TypeMax = UINTMAX_MAX, .Base = 10, .ExpRet = 0 },
		{ .InpPtr = "655343434343435",      .OutPtr.U = 0, .Result.U = 655343434343435,       .TypeMin = 0, .TypeMax = UINTMAX_MAX, .Base = 10, .ExpRet = 0 },
		{ .InpPtr = "32732323232332368",    .OutPtr.U = 0, .Result.U = 32732323232332368,     .TypeMin = 0, .TypeMax = UINTMAX_MAX, .Base = 10, .ExpRet = 0 },
		{ .InpPtr = "12121217337",          .OutPtr.U = 0, .Result.U = 12121217337,           .TypeMin = 0, .TypeMax = UINTMAX_MAX, .Base = 10, .ExpRet = 0 },
		{ .InpPtr = "2323",                 .OutPtr.U = 0, .Result.U = 2323,                  .TypeMin = 0, .TypeMax = UINTMAX_MAX, .Base = 10, .ExpRet = 0 },
		{ .InpPtr = "2255555555555322",     .OutPtr.U = 0, .Result.U = 2255555555555322,      .TypeMin = 0, .TypeMax = UINTMAX_MAX, .Base = 10, .ExpRet = 0 },
		{ .InpPtr = "11122222222222222211", .OutPtr.U = 0, .Result.U = 11122222222222222211U, .TypeMin = 0, .TypeMax = UINTMAX_MAX, .Base = 10, .ExpRet = 0 },

		//+=============================================================================================+
		//| Test large signed integer parsing.                                                          |
		//+=============================================================================================+
		{ .InpPtr = "00",                   .OutPtr.I = 0, .Result.I = 0,                    .TypeMin = INTMAX_MIN, .TypeMax = INTMAX_MAX, .Base = 10, .ExpRet = 0 },
		{ .InpPtr = "0",                    .OutPtr.I = 0, .Result.I = 0,                    .TypeMin = INTMAX_MIN, .TypeMax = INTMAX_MAX, .Base = 10, .ExpRet = 0 },
		{ .InpPtr = "-655343434343435",     .OutPtr.I = 0, .Result.I = -655343434343435,     .TypeMin = INTMAX_MIN, .TypeMax = INTMAX_MAX, .Base = 10, .ExpRet = 0 },
		{ .InpPtr = "-32732323232332368",   .OutPtr.I = 0, .Result.I = -32732323232332368,   .TypeMin = INTMAX_MIN, .TypeMax = INTMAX_MAX, .Base = 10, .ExpRet = 0 },
		{ .InpPtr = "-12121217337",         .OutPtr.I = 0, .Result.I = -12121217337,         .TypeMin = INTMAX_MIN, .TypeMax = INTMAX_MAX, .Base = 10, .ExpRet = 0 },
		{ .InpPtr = "2323",                 .OutPtr.I = 0, .Result.I = 2323,                 .TypeMin = INTMAX_MIN, .TypeMax = INTMAX_MAX, .Base = 10, .ExpRet = 0 },
		{ .InpPtr = "2255555555555322",     .OutPtr.I = 0, .Result.I = 2255555555555322,     .TypeMin = INTMAX_MIN, .TypeMax = INTMAX_MAX, .Base = 10, .ExpRet = 0 },
		{ .InpPtr = "-1112222222222222221", .OutPtr.I = 0, .Result.I = -1112222222222222221, .TypeMin = INTMAX_MIN, .TypeMax = INTMAX_MAX, .Base = 10, .ExpRet = 0 },

		//+=============================================================================================+
		//| Test base 16 unsigned integer parsing.                                                      |
		//+=============================================================================================+
		{ .InpPtr = "0x00",   .OutPtr.U = 0, .Result.U = 0,    .TypeMin = 0, .TypeMax = USHRT_MAX, .Base = 16, .ExpRet = 0 },
		{ .InpPtr = "0x55",   .OutPtr.U = 0, .Result.U = 85,   .TypeMin = 0, .TypeMax = USHRT_MAX, .Base = 16, .ExpRet = 0 },
		{ .InpPtr = "0x327",  .OutPtr.U = 0, .Result.U = 807,  .TypeMin = 0, .TypeMax = USHRT_MAX, .Base = 16, .ExpRet = 0 },
		{ .InpPtr = "0x733",  .OutPtr.U = 0, .Result.U = 1843, .TypeMin = 0, .TypeMax = USHRT_MAX, .Base = 16, .ExpRet = 0 },
		{ .InpPtr = "0x232",  .OutPtr.U = 0, .Result.U = 562,  .TypeMin = 0, .TypeMax = USHRT_MAX, .Base = 16, .ExpRet = 0 },
		{ .InpPtr = "0x22",   .OutPtr.U = 0, .Result.U = 34,   .TypeMin = 0, .TypeMax = USHRT_MAX, .Base = 16, .ExpRet = 0 },
		{ .InpPtr = "0x1111", .OutPtr.U = 0, .Result.U = 4369, .TypeMin = 0, .TypeMax = USHRT_MAX, .Base = 16, .ExpRet = 0 },
		{ .InpPtr = "2323",   .OutPtr.U = 0, .Result.U = 8995, .TypeMin = 0, .TypeMax = USHRT_MAX, .Base = 16, .ExpRet = 0 },
		{ .InpPtr = "1455",   .OutPtr.U = 0, .Result.U = 5205, .TypeMin = 0, .TypeMax = USHRT_MAX, .Base = 16, .ExpRet = 0 },

		//+=============================================================================================+
		//| Test base 16 signed integer parsing.                                                        |
		//+=============================================================================================+
		{ .InpPtr = "0x00",   .OutPtr.I = 0, .Result.I = 0,     .TypeMin = SHRT_MIN, .TypeMax = SHRT_MAX, .Base = 16, .ExpRet = 0 },
		{ .InpPtr = "0x3276", .OutPtr.I = 0, .Result.I = 12918, .TypeMin = SHRT_MIN, .TypeMax = SHRT_MAX, .Base = 16, .ExpRet = 0 },
		{ .InpPtr = "-0x368", .OutPtr.I = 0, .Result.I = -872,  .TypeMin = SHRT_MIN, .TypeMax = SHRT_MAX, .Base = 16, .ExpRet = 0 },
		{ .InpPtr = "-0x733", .OutPtr.I = 0, .Result.I = -1843, .TypeMin = SHRT_MIN, .TypeMax = SHRT_MAX, .Base = 16, .ExpRet = 0 },
		{ .InpPtr = "2323",   .OutPtr.I = 0, .Result.I = 8995,  .TypeMin = SHRT_MIN, .TypeMax = SHRT_MAX, .Base = 16, .ExpRet = 0 },
		{ .InpPtr = "2222",   .OutPtr.I = 0, .Result.I = 8738,  .TypeMin = SHRT_MIN, .TypeMax = SHRT_MAX, .Base = 16, .ExpRet = 0 },
		{ .InpPtr = "1111",   .OutPtr.I = 0, .Result.I = 4369,  .TypeMin = SHRT_MIN, .TypeMax = SHRT_MAX, .Base = 16, .ExpRet = 0 },
		{ .InpPtr = "-1111",  .OutPtr.I = 0, .Result.I = -4369, .TypeMin = SHRT_MIN, .TypeMax = SHRT_MAX, .Base = 16, .ExpRet = 0 },
		{ .InpPtr = "0x1455", .OutPtr.I = 0, .Result.I = 5205,  .TypeMin = SHRT_MIN, .TypeMax = SHRT_MAX, .Base = 16, .ExpRet = 0 },

		//+=============================================================================================+
		//| Test base 0 unsigned integer parsing.                                                       |
		//+=============================================================================================+
		{ .InpPtr = "0x00",     .OutPtr.U = 0, .Result.U = 0,     .TypeMin = 0, .TypeMax = USHRT_MAX, .Base = 0, .ExpRet = 0 },
		{ .InpPtr = "0x55",     .OutPtr.U = 0, .Result.U = 85,    .TypeMin = 0, .TypeMax = USHRT_MAX, .Base = 0, .ExpRet = 0 },
		{ .InpPtr = "0x327",    .OutPtr.U = 0, .Result.U = 807,   .TypeMin = 0, .TypeMax = USHRT_MAX, .Base = 0, .ExpRet = 0 },
		{ .InpPtr = "0x733",    .OutPtr.U = 0, .Result.U = 1843,  .TypeMin = 0, .TypeMax = USHRT_MAX, .Base = 0, .ExpRet = 0 },
		{ .InpPtr = "0x232",    .OutPtr.U = 0, .Result.U = 562,   .TypeMin = 0, .TypeMax = USHRT_MAX, .Base = 0, .ExpRet = 0 },
		{ .InpPtr = "0x22",     .OutPtr.U = 0, .Result.U = 34,    .TypeMin = 0, .TypeMax = USHRT_MAX, .Base = 0, .ExpRet = 0 },
		{ .InpPtr = "0X1111",   .OutPtr.U = 0, .Result.U = 4369,  .TypeMin = 0, .TypeMax = USHRT_MAX, .Base = 0, .ExpRet = 0 },
		{ .InpPtr = "00100755", .OutPtr.U = 0, .Result.U = 33261, .TypeMin = 0, .TypeMax = USHRT_MAX, .Base = 0, .ExpRet = 0 },

		//+=============================================================================================+
		//| Test base 2 unsigned integer parsing.                                                       |
		//+=============================================================================================+
		{ .InpPtr = "1111", .OutPtr.U = 0, .Result.U = 15, .TypeMin = 0, .TypeMax = USHRT_MAX, .Base = 2, .ExpRet = 0 },

		//+=============================================================================================+
		//| Test base 8 unsigned integer parsing.                                                       |
		//+=============================================================================================+
		{ .InpPtr = "100755",   .OutPtr.U = 0, .Result.U = 33261, .TypeMin = 0, .TypeMax = USHRT_MAX, .Base = 8, .ExpRet = 0 },
		{ .InpPtr = "00100755", .OutPtr.U = 0, .Result.U = 33261, .TypeMin = 0, .TypeMax = USHRT_MAX, .Base = 8, .ExpRet = 0 },

		//+=============================================================================================+
		//| Test base 0 signed integer parsing.                                                         |
		//+=============================================================================================+
		{ .InpPtr = "0x00",   .OutPtr.I = 0, .Result.I = 0,     .TypeMin = SHRT_MIN, .TypeMax = SHRT_MAX, .Base = 0, .ExpRet = 0 },
		{ .InpPtr = "0x3276", .OutPtr.I = 0, .Result.I = 12918, .TypeMin = SHRT_MIN, .TypeMax = SHRT_MAX, .Base = 0, .ExpRet = 0 },
		{ .InpPtr = "-0x368", .OutPtr.I = 0, .Result.I = -872,  .TypeMin = SHRT_MIN, .TypeMax = SHRT_MAX, .Base = 0, .ExpRet = 0 },
		{ .InpPtr = "-0x733", .OutPtr.I = 0, .Result.I = -1843, .TypeMin = SHRT_MIN, .TypeMax = SHRT_MAX, .Base = 0, .ExpRet = 0 },
		{ .InpPtr = "0x1455", .OutPtr.I = 0, .Result.I = 5205,  .TypeMin = SHRT_MIN, .TypeMax = SHRT_MAX, .Base = 0, .ExpRet = 0 },

		//+=============================================================================================+
		//| Test unsigned integer parsing failure.                                                      |
		//+=============================================================================================+
		{ .InpPtr = "testing",   .OutPtr.U = 0, .Result.U = 0, .TypeMin = 0, .TypeMax = USHRT_MAX, .Base = 10, .ExpRet = -EINVAL },
		{ .InpPtr = "testing",   .OutPtr.U = 0, .Result.U = 0, .TypeMin = 0, .TypeMax = USHRT_MAX, .Base = 16, .ExpRet = -EINVAL },
		{ .InpPtr = "testing",   .OutPtr.U = 0, .Result.U = 0, .TypeMin = 0, .TypeMax = USHRT_MAX, .Base = 0,  .ExpRet = -EINVAL },
		{ .InpPtr = "-1",        .OutPtr.U = 0, .Result.U = 0, .TypeMin = 0, .TypeMax = USHRT_MAX, .Base = 10, .ExpRet = -ERANGE },
		{ .InpPtr = "-65535",    .OutPtr.U = 0, .Result.U = 0, .TypeMin = 0, .TypeMax = USHRT_MAX, .Base = 10, .ExpRet = -ERANGE },
		{ .InpPtr = "-32768",    .OutPtr.U = 0, .Result.U = 0, .TypeMin = 0, .TypeMax = USHRT_MAX, .Base = 10, .ExpRet = -ERANGE },
		{ .InpPtr = "-7337",     .OutPtr.U = 0, .Result.U = 0, .TypeMin = 0, .TypeMax = USHRT_MAX, .Base = 10, .ExpRet = -ERANGE },
		{ .InpPtr = "-2323",     .OutPtr.U = 0, .Result.U = 0, .TypeMin = 0, .TypeMax = USHRT_MAX, .Base = 10, .ExpRet = -ERANGE },
		{ .InpPtr = "-2222",     .OutPtr.U = 0, .Result.U = 0, .TypeMin = 0, .TypeMax = USHRT_MAX, .Base = 10, .ExpRet = -ERANGE },
		{ .InpPtr = "111111111", .OutPtr.U = 0, .Result.U = 0, .TypeMin = 0, .TypeMax = USHRT_MAX, .Base = 10, .ExpRet = -ERANGE },
		{ .InpPtr = "65536",     .OutPtr.U = 0, .Result.U = 0, .TypeMin = 0, .TypeMax = USHRT_MAX, .Base = 10, .ExpRet = -ERANGE },
		{ .InpPtr = "233m",      .OutPtr.U = 0, .Result.U = 0, .TypeMin = 0, .TypeMax = USHRT_MAX, .Base = 10, .ExpRet = -EINVAL },
		{ .InpPtr = " 233",      .OutPtr.U = 0, .Result.U = 0, .TypeMin = 0, .TypeMax = USHRT_MAX, .Base = 10, .ExpRet = -EINVAL },
		{ .InpPtr = "233 ",      .OutPtr.U = 0, .Result.U = 0, .TypeMin = 0, .TypeMax = USHRT_MAX, .Base = 10, .ExpRet = -EINVAL },
		{ .InpPtr = "0x200",     .OutPtr.U = 0, .Result.U = 0, .TypeMin = 0, .TypeMax = USHRT_MAX, .Base = 10, .ExpRet = -EINVAL },
		{ .InpPtr = "0b1111",    .OutPtr.U = 0, .Result.U = 0, .TypeMin = 0, .TypeMax = USHRT_MAX, .Base = 0,  .ExpRet = -EINVAL },
		{ .InpPtr = "0B1111",    .OutPtr.U = 0, .Result.U = 0, .TypeMin = 0, .TypeMax = USHRT_MAX, .Base = 0,  .ExpRet = -EINVAL },
		{ .InpPtr = "0o100755",  .OutPtr.U = 0, .Result.U = 0, .TypeMin = 0, .TypeMax = USHRT_MAX, .Base = 0,  .ExpRet = -EINVAL },
		{ .InpPtr = "0o100755",  .OutPtr.U = 0, .Result.U = 0, .TypeMin = 0, .TypeMax = USHRT_MAX, .Base = 8,  .ExpRet = -EINVAL },
		{ .InpPtr = "233A",      .OutPtr.U = 0, .Result.U = 0, .TypeMin = 0, .TypeMax = USHRT_MAX, .Base = 10, .ExpRet = -EINVAL },
		{ .InpPtr = "233A",      .OutPtr.U = 0, .Result.U = 0, .TypeMin = 0, .TypeMax = 200,       .Base = 10, .ExpRet = -EINVAL },
		{ .InpPtr = "233 ",      .OutPtr.U = 0, .Result.U = 0, .TypeMin = 0, .TypeMax = 200,       .Base = 10, .ExpRet = -EINVAL },
		{ .InpPtr = " 233",      .OutPtr.U = 0, .Result.U = 0, .TypeMin = 0, .TypeMax = 200,       .Base = 10, .ExpRet = -EINVAL },

		//+=============================================================================================+
		//| Test large unsigned integer parsing failure.                                                |
		//+=============================================================================================+
		{ .InpPtr = "-122222222222222222222222222222222222434", .OutPtr.U = 0, .Result.U = 0, .TypeMin = 0, .TypeMax = UINTMAX_MAX, .Base = 10, .ExpRet = -ERANGE },
		{ .InpPtr = "22244444444444444444444444444444442",      .OutPtr.U = 0, .Result.U = 0, .TypeMin = 0, .TypeMax = UINTMAX_MAX, .Base = 10, .ExpRet = -ERANGE },
		{ .InpPtr = "22244444444444444444444444444444442",      .OutPtr.U = 0, .Result.U = 0, .TypeMin = 0, .TypeMax = UINTMAX_MAX, .Base = 0,  .ExpRet = -ERANGE },

		//+=============================================================================================+
		//| Test signed integer parsing failure.                                                        |
		//+=============================================================================================+
		{ .InpPtr = "testing",  .OutPtr.I = 0, .Result.I = 0, .TypeMin = SHRT_MIN, .TypeMax = SHRT_MAX, .Base = 10, .ExpRet = -EINVAL },
		{ .InpPtr = "testing",  .OutPtr.I = 0, .Result.I = 0, .TypeMin = SHRT_MIN, .TypeMax = SHRT_MAX, .Base = 16, .ExpRet = -EINVAL },
		{ .InpPtr = "testing",  .OutPtr.I = 0, .Result.I = 0, .TypeMin = SHRT_MIN, .TypeMax = SHRT_MAX, .Base = 0,  .ExpRet = -EINVAL },
		{ .InpPtr = "32768",    .OutPtr.I = 0, .Result.I = 0, .TypeMin = SHRT_MIN, .TypeMax = SHRT_MAX, .Base = 10, .ExpRet = -ERANGE },
		{ .InpPtr = "-32769",   .OutPtr.I = 0, .Result.I = 0, .TypeMin = SHRT_MIN, .TypeMax = SHRT_MAX, .Base = 10, .ExpRet = -ERANGE },
		{ .InpPtr = "-7337222", .OutPtr.I = 0, .Result.I = 0, .TypeMin = SHRT_MIN, .TypeMax = SHRT_MAX, .Base = 10, .ExpRet = -ERANGE },
		{ .InpPtr = "2222 ",    .OutPtr.I = 0, .Result.I = 0, .TypeMin = SHRT_MIN, .TypeMax = SHRT_MAX, .Base = 10, .ExpRet = -EINVAL },
		{ .InpPtr = " 1111",    .OutPtr.I = 0, .Result.I = 0, .TypeMin = SHRT_MIN, .TypeMax = SHRT_MAX, .Base = 10, .ExpRet = -EINVAL },
		{ .InpPtr = "0x1111",   .OutPtr.I = 0, .Result.I = 0, .TypeMin = SHRT_MIN, .TypeMax = SHRT_MAX, .Base = 10, .ExpRet = -EINVAL },

		//+=============================================================================================+
		//| Test large signed integer parsing failure.                                                  |
		//+=============================================================================================+
		{ .InpPtr = "32768232243232323232233444444444444444444423232", .OutPtr.I = 0, .Result.I = 0, .TypeMin = INTMAX_MIN, .TypeMax = INTMAX_MAX, .Base = 10, .ExpRet = -ERANGE },
		{ .InpPtr = "-2323232333333333333333333333333333333333333",    .OutPtr.I = 0, .Result.I = 0, .TypeMin = INTMAX_MIN, .TypeMax = INTMAX_MAX, .Base = 10, .ExpRet = -ERANGE },
	};

	for (size_t Index = 0; Index < BIFROST_ARRLEN(TestArgs); Index += 1) {
		if (TestArgs[Index].TypeMin < 0) {
			intmax_t OutPtr = TestArgs[Index].OutPtr.I;
			intmax_t Result = TestArgs[Index].Result.I;
			(void)BifrostTestParseInt__(TestArgs[Index].InpPtr, &OutPtr, TestArgs[Index].TypeMin, TestArgs[Index].TypeMax, TestArgs[Index].Base, &Result, TestArgs[Index].ExpRet);
		}
		else {
			uintmax_t OutPtr = TestArgs[Index].OutPtr.U;
			uintmax_t Result = TestArgs[Index].Result.U;
			(void)BifrostTestParseInt__(TestArgs[Index].InpPtr, &OutPtr, TestArgs[Index].TypeMin, TestArgs[Index].TypeMax, TestArgs[Index].Base, &Result, TestArgs[Index].ExpRet);
		}
	}

	return EXIT_SUCCESS;
}
