//+=============================================================================================================+
//| Copyright (C) 2025-2026 Kolade Ayomide                                                                      |
//+=============================================================================================================+
//| This file is part of Bifrost: `https://codeberg.org/Lanre/Bifrost'.                                         |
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
//| `https://www.gnu.org/licenses'.                                                                             |
//+=============================================================================================================+

#include <errno.h>
#include <limits.h>
#include <string.h>

#include "Bifrost.h"

#define TEST_HEAP_MAX (sizeof(TestHeap) / sizeof(TestHeap[0]))

struct TestArg {
	const char *Inp;
	union { unsigned long long int U; long long int I; } Out;
	union { unsigned long long int U; long long int I; } Res;
	long long int Min;
	unsigned long long int Max;
	int Base;
	int Error;
};

struct BifrostHeap TestHeap[] = {
	{
		.Ptr = NULL,
		.Len = 0,
		.Cap = 0,
	},
};

static int Test__(struct BifrostHeap Heap[static TEST_HEAP_MAX], struct TestArg Arg) {
	int Error = BifrostParseInt(Arg.Inp, (Arg.Min < 0) ? (void *)&Arg.Out.I : (void *)&Arg.Out.U, Arg.Min, Arg.Max, Arg.Base);

	if (Error != Arg.Error) {
		(void)BifrostHeapWrite(
			&Heap[0],
			STDERR_FILENO,
			0,
			"[-] TEST FAILED: `%s', Base: `%d'\n"
			"\t+=======================================================================================================+\n"
			"\t| Expected Result.                                                                                      |\n"
			"\t+=======================================================================================================+\n"
			"\tError: `%03d', Description: `%s'\n"
			"\t+=======================================================================================================+\n"
			"\t| Actual Result.                                                                                        |\n"
			"\t+=======================================================================================================+\n"
			"\tError: `%03d', Description: `%s'\n", Arg.Inp, Arg.Base, -Arg.Error, strerror(-Arg.Error), -Error, strerror(-Error)
		);
		return -1;
	}

	if (Error != 0) {
		goto ExitFunction;
	}

	if (Arg.Min < 0) {
		if (Arg.Out.I != Arg.Res.I) {
			(void)BifrostHeapWrite(
				&Heap[0],
				STDERR_FILENO,
				0,
				"[-] TEST FAILED: `%s', Base: `%d'\n"
				"\t+=======================================================================================================+\n"
				"\t| Expected Result.                                                                                      |\n"
				"\t+=======================================================================================================+\n"
				"\t%lld\n"
				"\t+=======================================================================================================+\n"
				"\t| Actual Result.                                                                                        |\n"
				"\t+=======================================================================================================+\n"
				"\t%lld\n", Arg.Inp, Arg.Base, Arg.Res.I, Arg.Out.I
			);
			return -1;
		}
	}
	else {
		if (Arg.Out.U != Arg.Res.U) {
			(void)BifrostHeapWrite(
				&Heap[0],
				STDERR_FILENO,
				0,
				"[-] TEST FAILED: `%s', Base: `%d'\n"
				"\t+=======================================================================================================+\n"
				"\t| Expected Result.                                                                                      |\n"
				"\t+=======================================================================================================+\n"
				"\t%llu\n"
				"\t+=======================================================================================================+\n"
				"\t| Actual Result.                                                                                        |\n"
				"\t+=======================================================================================================+\n"
				"\t%llu\n", Arg.Inp, Arg.Base, Arg.Res.U, Arg.Out.U
			);
			return -1;
		}
	}

ExitFunction:
	(void)BifrostHeapWrite(&Heap[0], STDERR_FILENO, 0, "[+] TEST PASSED: `%s', Base: `%d'\n", Arg.Inp, Arg.Base);
	return 0;
}

static void RunTest__(struct BifrostHeap Heap[static TEST_HEAP_MAX]) {
	(void)BifrostHeapWrite(
		&Heap[0],
		STDERR_FILENO,
		0,
		"+===============================================================================================================+\n"
		"| Running BifrostParseInt() tests.                                                                              |\n"
		"+===============================================================================================================+\n"
	);

	struct TestArg Args[] = {
		{
			.Inp = "",
			.Out.U = 0,
			.Res.U = 0,
			.Min = 0,
			.Max = USHRT_MAX,
			.Base = 10,
			.Error = -EINVAL,
		},
		{
			.Inp = NULL,
			.Out.U = 0,
			.Res.U = 0,
			.Min = 0,
			.Max = USHRT_MAX,
			.Base = 10,
			.Error = -EINVAL,
		},
		{
			.Inp = NULL,
			.Out.U = 0,
			.Res.U = 0,
			.Min = USHRT_MAX,
			.Max = USHRT_MAX,
			.Base = 10,
			.Error = -EINVAL,
		},
		{
			.Inp = NULL,
			.Out.U = 0,
			.Res.U = 0,
			.Min = USHRT_MAX + 1,
			.Max = USHRT_MAX,
			.Base = 10,
			.Error = -EINVAL,
		},
		{
			.Inp = "20",
			.Out.U = 0,
			.Res.U = 0,
			.Min = 0,
			.Max = USHRT_MAX,
			.Base = 0,
			.Error = -EINVAL,
		},
		{
			.Inp = "testing",
			.Out.U = 0,
			.Res.U = 0,
			.Min = 0,
			.Max = USHRT_MAX,
			.Base = 10,
			.Error = -EINVAL,
		},
		{
			.Inp = "testing",
			.Out.U = 0,
			.Res.U = 0,
			.Min = 0,
			.Max = USHRT_MAX,
			.Base = 16,
			.Error = -EINVAL,
		},
		{
			.Inp = "-1",
			.Out.U = 0,
			.Res.U = 0,
			.Min = 0,
			.Max = USHRT_MAX,
			.Base = 10,
			.Error = -ERANGE,
		},
		{
			.Inp = "-65535",
			.Out.U = 0,
			.Res.U = 0,
			.Min = 0,
			.Max = USHRT_MAX,
			.Base = 10,
			.Error = -ERANGE,
		},
		{
			.Inp = "-32768",
			.Out.U = 0,
			.Res.U = 0,
			.Min = 0,
			.Max = USHRT_MAX,
			.Base = 10,
			.Error = -ERANGE,
		},
		{
			.Inp = "-7337",
			.Out.U = 0,
			.Res.U = 0,
			.Min = 0,
			.Max = USHRT_MAX,
			.Base = 10,
			.Error = -ERANGE,
		},
		{
			.Inp = "-2323",
			.Out.U = 0,
			.Res.U = 0,
			.Min = 0,
			.Max = USHRT_MAX,
			.Base = 10,
			.Error = -ERANGE,
		},
		{
			.Inp = "-2222",
			.Out.U = 0,
			.Res.U = 0,
			.Min = 0,
			.Max = USHRT_MAX,
			.Base = 10,
			.Error = -ERANGE,
		},
		{
			.Inp = "111111111",
			.Out.U = 0,
			.Res.U = 0,
			.Min = 0,
			.Max = USHRT_MAX,
			.Base = 10,
			.Error = -ERANGE,
		},
		{
			.Inp = "65536",
			.Out.U = 0,
			.Res.U = 0,
			.Min = 0,
			.Max = USHRT_MAX,
			.Base = 10,
			.Error = -ERANGE,
		},
		{
			.Inp = "233m",
			.Out.U = 0,
			.Res.U = 0,
			.Min = 0,
			.Max = USHRT_MAX,
			.Base = 10,
			.Error = -EINVAL,
		},
		{
			.Inp = " 233",
			.Out.U = 0,
			.Res.U = 0,
			.Min = 0,
			.Max = USHRT_MAX,
			.Base = 10,
			.Error = -EINVAL,
		},
		{
			.Inp = "233 ",
			.Out.U = 0,
			.Res.U = 0,
			.Min = 0,
			.Max = USHRT_MAX,
			.Base = 10,
			.Error = -EINVAL,
		},
		{
			.Inp = "0x200",
			.Out.U = 0,
			.Res.U = 0,
			.Min = 0,
			.Max = USHRT_MAX,
			.Base = 10,
			.Error = -EINVAL,
		},
		{
			.Inp = "0o100755",
			.Out.U = 0,
			.Res.U = 0,
			.Min = 0,
			.Max = USHRT_MAX,
			.Base = 8,
			.Error = -EINVAL,
		},
		{
			.Inp = "233A",
			.Out.U = 0,
			.Res.U = 0,
			.Min = 0,
			.Max = USHRT_MAX,
			.Base = 10,
			.Error = -EINVAL,
		},
		{
			.Inp = "233A",
			.Out.U = 0,
			.Res.U = 0,
			.Min = 0,
			.Max = 200,
			.Base = 10,
			.Error = -EINVAL,
		},
		{
			.Inp = "233 ",
			.Out.U = 0,
			.Res.U = 0,
			.Min = 0,
			.Max = 200,
			.Base = 10,
			.Error = -EINVAL,
		},
		{
			.Inp = " 233",
			.Out.U = 0,
			.Res.U = 0,
			.Min = 0,
			.Max = 200,
			.Base = 10,
			.Error = -EINVAL,
		},
		{
			.Inp = "testing",
			.Out.I = 0,
			.Res.I = 0,
			.Min = SHRT_MIN,
			.Max = SHRT_MAX,
			.Base = 10,
			.Error = -EINVAL,
		},
		{
			.Inp = "testing",
			.Out.I = 0,
			.Res.I = 0,
			.Min = SHRT_MIN,
			.Max = SHRT_MAX,
			.Base = 16,
			.Error = -EINVAL,
		},
		{
			.Inp = "testing",
			.Out.I = 0,
			.Res.I = 0,
			.Min = SHRT_MIN,
			.Max = SHRT_MAX,
			.Base = 0,
			.Error = -EINVAL,
		},
		{
			.Inp = "32768",
			.Out.I = 0,
			.Res.I = 0,
			.Min = SHRT_MIN,
			.Max = SHRT_MAX,
			.Base = 10,
			.Error = -ERANGE,
		},
		{
			.Inp = "-32769",
			.Out.I = 0,
			.Res.I = 0,
			.Min = SHRT_MIN,
			.Max = SHRT_MAX,
			.Base = 10,
			.Error = -ERANGE,
		},
		{
			.Inp = "-7337222",
			.Out.I = 0,
			.Res.I = 0,
			.Min = SHRT_MIN,
			.Max = SHRT_MAX,
			.Base = 10,
			.Error = -ERANGE,
		},
		{
			.Inp = "2222 ",
			.Out.I = 0,
			.Res.I = 0,
			.Min = SHRT_MIN,
			.Max = SHRT_MAX,
			.Base = 10,
			.Error = -EINVAL,
		},
		{
			.Inp = " 1111",
			.Out.I = 0,
			.Res.I = 0,
			.Min = SHRT_MIN,
			.Max = SHRT_MAX,
			.Base = 10,
			.Error = -EINVAL,
		},
		{
			.Inp = "0x1111",
			.Out.I = 0,
			.Res.I = 0,
			.Min = SHRT_MIN,
			.Max = SHRT_MAX,
			.Base = 10,
			.Error = -EINVAL,
		},
		{
			.Inp = "-122222222222222222222222222222222222434",
			.Out.U = 0,
			.Res.U = 0,
			.Min = 0,
			.Max = ULLONG_MAX,
			.Base = 10,
			.Error = -ERANGE,
		},
		{
			.Inp = "22244444444444444444444444444444442",
			.Out.U = 0,
			.Res.U = 0,
			.Min = 0,
			.Max = ULLONG_MAX,
			.Base = 10,
			.Error = -ERANGE,
		},
		{
			.Inp = "32768232243232323232233444444444444444444423232",
			.Out.I = 0,
			.Res.I = 0,
			.Min = LLONG_MIN,
			.Max = LLONG_MAX,
			.Base = 10,
			.Error = -ERANGE,
		},
		{
			.Inp = "-2323232333333333333333333333333333333333333",
			.Out.I = 0,
			.Res.I = 0,
			.Min = LLONG_MIN,
			.Max = LLONG_MAX,
			.Base = 10,
			.Error = -ERANGE,
		},
		{
			.Inp = "00",
			.Out.U = 0,
			.Res.U = 0,
			.Min = 0,
			.Max = USHRT_MAX,
			.Base = 10,
			.Error = 0,
		},
		{
			.Inp = "0",
			.Out.U = 0,
			.Res.U = 0,
			.Min = 0,
			.Max = USHRT_MAX,
			.Base = 10,
			.Error = 0,
		},
		{
			.Inp = "65535",
			.Out.U = 0,
			.Res.U = 65535,
			.Min = 0,
			.Max = USHRT_MAX,
			.Base = 10,
			.Error = 0,
		},
		{
			.Inp = "32768",
			.Out.U = 0,
			.Res.U = 32768,
			.Min = 0,
			.Max = USHRT_MAX,
			.Base = 10,
			.Error = 0,
		},
		{
			.Inp = "7337",
			.Out.U = 0,
			.Res.U = 7337,
			.Min = 0,
			.Max = USHRT_MAX,
			.Base = 10,
			.Error = 0,
		},
		{
			.Inp = "2323",
			.Out.U = 0,
			.Res.U = 2323,
			.Min = 0,
			.Max = USHRT_MAX,
			.Base = 10,
			.Error = 0,
		},
		{
			.Inp = "2222",
			.Out.U = 0,
			.Res.U = 2222,
			.Min = 0,
			.Max = USHRT_MAX,
			.Base = 10,
			.Error = 0,
		},
		{
			.Inp = "11111",
			.Out.U = 0,
			.Res.U = 11111,
			.Min = 0,
			.Max = USHRT_MAX,
			.Base = 10,
			.Error = 0,
		},
		{
			.Inp = "0x00",
			.Out.U = 0,
			.Res.U = 0,
			.Min = 0,
			.Max = USHRT_MAX,
			.Base = 16,
			.Error = 0,
		},
		{
			.Inp = "0x55",
			.Out.U = 0,
			.Res.U = 85,
			.Min = 0,
			.Max = USHRT_MAX,
			.Base = 16,
			.Error = 0,
		},
		{
			.Inp = "0x327",
			.Out.U = 0,
			.Res.U = 807,
			.Min = 0,
			.Max = USHRT_MAX,
			.Base = 16,
			.Error = 0,
		},
		{
			.Inp = "0x733",
			.Out.U = 0,
			.Res.U = 1843,
			.Min = 0,
			.Max = USHRT_MAX,
			.Base = 16,
			.Error = 0,
		},
		{
			.Inp = "0x232",
			.Out.U = 0,
			.Res.U = 562,
			.Min = 0,
			.Max = USHRT_MAX,
			.Base = 16,
			.Error = 0,
		},
		{
			.Inp = "0x22",
			.Out.U = 0,
			.Res.U = 34,
			.Min = 0,
			.Max = USHRT_MAX,
			.Base = 16,
			.Error = 0,
		},
		{
			.Inp = "0x1111",
			.Out.U = 0,
			.Res.U = 4369,
			.Min = 0,
			.Max = USHRT_MAX,
			.Base = 16,
			.Error = 0,
		},
		{
			.Inp = "2323",
			.Out.U = 0,
			.Res.U = 8995,
			.Min = 0,
			.Max = USHRT_MAX,
			.Base = 16,
			.Error = 0,
		},
		{
			.Inp = "1455",
			.Out.U = 0,
			.Res.U = 5205,
			.Min = 0,
			.Max = USHRT_MAX,
			.Base = 16,
			.Error = 0,
		},
		{
			.Inp = "1111",
			.Out.U = 0,
			.Res.U = 15,
			.Min = 0,
			.Max = USHRT_MAX,
			.Base = 2,
			.Error = 0,
		},
		{
			.Inp = "100755",
			.Out.U = 0,
			.Res.U = 33261,
			.Min = 0,
			.Max = USHRT_MAX,
			.Base = 8,
			.Error = 0,
		},
		{
			.Inp = "00100755",
			.Out.U = 0,
			.Res.U = 33261,
			.Min = 0,
			.Max = USHRT_MAX,
			.Base = 8,
			.Error = 0,
		},
		{
			.Inp = "00",
			.Out.I = 0,
			.Res.I = 0,
			.Min = SHRT_MIN,
			.Max = SHRT_MAX,
			.Base = 10,
			.Error = 0,
		},
		{
			.Inp = "0",
			.Out.I = 0,
			.Res.I = 0,
			.Min = SHRT_MIN,
			.Max = SHRT_MAX,
			.Base = 10,
			.Error = 0,
		},
		{
			.Inp = "32767",
			.Out.I = 0,
			.Res.I = 32767,
			.Min = SHRT_MIN,
			.Max = SHRT_MAX,
			.Base = 10,
			.Error = 0,
		},
		{
			.Inp = "-32768",
			.Out.I = 0,
			.Res.I = -32768,
			.Min = SHRT_MIN,
			.Max = SHRT_MAX,
			.Base = 10,
			.Error = 0,
		},
		{
			.Inp = "-7337",
			.Out.I = 0,
			.Res.I = -7337,
			.Min = SHRT_MIN,
			.Max = SHRT_MAX,
			.Base = 10,
			.Error = 0,
		},
		{
			.Inp = "2323",
			.Out.I = 0,
			.Res.I = 2323,
			.Min = SHRT_MIN,
			.Max = SHRT_MAX,
			.Base = 10,
			.Error = 0,
		},
		{
			.Inp = "2222",
			.Out.I = 0,
			.Res.I = 2222,
			.Min = SHRT_MIN,
			.Max = SHRT_MAX,
			.Base = 10,
			.Error = 0,
		},
		{
			.Inp = "11111",
			.Out.I = 0,
			.Res.I = 11111,
			.Min = SHRT_MIN,
			.Max = SHRT_MAX,
			.Base = 10,
			.Error = 0,
		},
		{
			.Inp = "-11111",
			.Out.I = 0,
			.Res.I = -11111,
			.Min = SHRT_MIN,
			.Max = SHRT_MAX,
			.Base = 10,
			.Error = 0,
		},
		{
			.Inp = "0x00",
			.Out.I = 0,
			.Res.I = 0,
			.Min = SHRT_MIN,
			.Max = SHRT_MAX,
			.Base = 16,
			.Error = 0,
		},
		{
			.Inp = "0x3276",
			.Out.I = 0,
			.Res.I = 12918,
			.Min = SHRT_MIN,
			.Max = SHRT_MAX,
			.Base = 16,
			.Error = 0,
		},
		{
			.Inp = "-0x368",
			.Out.I = 0,
			.Res.I = -872,
			.Min = SHRT_MIN,
			.Max = SHRT_MAX,
			.Base = 16,
			.Error = 0,
		},
		{
			.Inp = "-0x733",
			.Out.I = 0,
			.Res.I = -1843,
			.Min = SHRT_MIN,
			.Max = SHRT_MAX,
			.Base = 16,
			.Error = 0,
		},
		{
			.Inp = "2323",
			.Out.I = 0,
			.Res.I = 8995,
			.Min = SHRT_MIN,
			.Max = SHRT_MAX,
			.Base = 16,
			.Error = 0,
		},
		{
			.Inp = "2222",
			.Out.I = 0,
			.Res.I = 8738,
			.Min = SHRT_MIN,
			.Max = SHRT_MAX,
			.Base = 16,
			.Error = 0,
		},
		{
			.Inp = "1111",
			.Out.I = 0,
			.Res.I = 4369,
			.Min = SHRT_MIN,
			.Max = SHRT_MAX,
			.Base = 16,
			.Error = 0,
		},
		{
			.Inp = "-1111",
			.Out.I = 0,
			.Res.I = -4369,
			.Min = SHRT_MIN,
			.Max = SHRT_MAX,
			.Base = 16,
			.Error = 0,
		},
		{
			.Inp = "0x1455",
			.Out.I = 0,
			.Res.I = 5205,
			.Min = SHRT_MIN,
			.Max = SHRT_MAX,
			.Base = 16,
			.Error = 0,
		},
		{
			.Inp = "00",
			.Out.U = 0,
			.Res.U = 0,
			.Min = 0,
			.Max = ULLONG_MAX,
			.Base = 10,
			.Error = 0,
		},
		{
			.Inp = "0",
			.Out.U = 0,
			.Res.U = 0,
			.Min = 0,
			.Max = ULLONG_MAX,
			.Base = 10,
			.Error = 0,
		},
		{
			.Inp = "655343434343435",
			.Out.U = 0,
			.Res.U = 655343434343435,
			.Min = 0,
			.Max = ULLONG_MAX,
			.Base = 10,
			.Error = 0,
		},
		{
			.Inp = "32732323232332368",
			.Out.U = 0,
			.Res.U = 32732323232332368,
			.Min = 0,
			.Max = ULLONG_MAX,
			.Base = 10,
			.Error = 0,
		},
		{
			.Inp = "12121217337",
			.Out.U = 0,
			.Res.U = 12121217337,
			.Min = 0,
			.Max = ULLONG_MAX,
			.Base = 10,
			.Error = 0,
		},
		{
			.Inp = "2323",
			.Out.U = 0,
			.Res.U = 2323,
			.Min = 0,
			.Max = ULLONG_MAX,
			.Base = 10,
			.Error = 0,
		},
		{
			.Inp = "2255555555555322",
			.Out.U = 0,
			.Res.U = 2255555555555322,
			.Min = 0,
			.Max = ULLONG_MAX,
			.Base = 10,
			.Error = 0,
		},
		{
			.Inp = "11122222222222222211",
			.Out.U = 0,
			.Res.U = 11122222222222222211U,
			.Min = 0,
			.Max = ULLONG_MAX,
			.Base = 10,
			.Error = 0,
		},
		{
			.Inp = "00",
			.Out.I = 0,
			.Res.I = 0,
			.Min = LLONG_MIN,
			.Max = LLONG_MAX,
			.Base = 10,
			.Error = 0,
		},
		{
			.Inp = "0",
			.Out.I = 0,
			.Res.I = 0,
			.Min = LLONG_MIN,
			.Max = LLONG_MAX,
			.Base = 10,
			.Error = 0,
		},
		{
			.Inp = "-655343434343435",
			.Out.I = 0,
			.Res.I = -655343434343435,
			.Min = LLONG_MIN,
			.Max = LLONG_MAX,
			.Base = 10,
			.Error = 0,
		},
		{
			.Inp = "-32732323232332368",
			.Out.I = 0,
			.Res.I = -32732323232332368,
			.Min = LLONG_MIN,
			.Max = LLONG_MAX,
			.Base = 10,
			.Error = 0,
		},
		{
			.Inp = "-12121217337",
			.Out.I = 0,
			.Res.I = -12121217337,
			.Min = LLONG_MIN,
			.Max = LLONG_MAX,
			.Base = 10,
			.Error = 0,
		},
		{
			.Inp = "2323",
			.Out.I = 0,
			.Res.I = 2323,
			.Min = LLONG_MIN,
			.Max = LLONG_MAX,
			.Base = 10,
			.Error = 0,
		},
		{
			.Inp = "2255555555555322",
			.Out.I = 0,
			.Res.I = 2255555555555322,
			.Min = LLONG_MIN,
			.Max = LLONG_MAX,
			.Base = 10,
			.Error = 0,
		},
		{
			.Inp = "-1112222222222222221",
			.Out.I = 0,
			.Res.I = -1112222222222222221,
			.Min = LLONG_MIN,
			.Max = LLONG_MAX,
			.Base = 10,
			.Error = 0,
		},
	};

	for (size_t Index = 0; Index < sizeof(Args) / sizeof(Args[0]); Index += 1) {
		(void)Test__(Heap, Args[Index]);
	}
}

int main(void) {
	RunTest__(TestHeap);

	for (size_t Index = 0; Index < TEST_HEAP_MAX; Index += 1) {
		BifrostFree(TestHeap[Index].Ptr, TestHeap[Index].Cap, 1, BIFROST_MEM_ZEROED);
	}

	return 0;
}
