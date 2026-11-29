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
#include <stdlib.h>
#include <string.h>

#include "Bifrost.h"

#define TEST_HEAP_MAX (sizeof(TestHeap) / sizeof(TestHeap[0]))

struct TestArg {
	const char *InpPath;
	const char *OutPath;
	size_t Prefix;
	int Error;
	int Padding__;
};

struct BifrostHeap TestHeap[] = {
	{
		.Ptr = NULL,
		.Len = 0,
		.Cap = 0,
	},
	{
		.Ptr = NULL,
		.Len = 0,
		.Cap = 0,
	},
};

static int Test__(struct BifrostHeap Heap[static TEST_HEAP_MAX], struct TestArg Arg) {
	size_t Prefix = 0;
	int Error = BifrostFlatten(&Heap[1], Arg.InpPath, &Prefix);

	if (Error < 0) {
		if (Error == Arg.Error) {
			goto ExitFunction;
		}

		(void)BifrostHeapWrite(
			&Heap[0],
			STDERR_FILENO,
			0,
			"[-] TEST FAILED: Failed to flatten `%s'\n"
			"\t+=======================================================================================================+\n"
			"\t| Result.                                                                                               |\n"
			"\t+=======================================================================================================+\n"
			"\tErrNum: `%03d', Description: `%s'\n", Arg.InpPath, -Error, strerror(-Error)
		);
		return -1;
	}

	size_t Len = strlen(Arg.OutPath);

	if (Prefix != Arg.Prefix || Heap[1].Len != Len || memcmp(Heap[1].Ptr, Arg.OutPath, Heap[1].Len) != 0) {
		(void)BifrostHeapWrite(
			&Heap[0],
			STDERR_FILENO,
			0,
			"[-] TEST FAILED: `%s'\n"
			"\t+=======================================================================================================+\n"
			"\t| Expected Result.                                                                                      |\n"
			"\t+=======================================================================================================+\n"
			"\tLen: `%zu', Prefix: `%zu', Ptr: `%s'\n"
			"\t+=======================================================================================================+\n"
			"\t| Actual Result.                                                                                        |\n"
			"\t+=======================================================================================================+\n"
			"\tLen: `%zu', Prefix: `%zu', Ptr: `%s'\n", Arg.InpPath, Len, Arg.Prefix, Arg.OutPath, Heap[1].Len, Prefix, Heap[1].Ptr
		);
		return -1;
	}

ExitFunction:
	(void)BifrostHeapWrite(&Heap[0], STDERR_FILENO, 0, "[+] TEST PASSED: `%s'\n", Arg.InpPath);
	return 0;
}

static void RunTest__(struct BifrostHeap Heap[static TEST_HEAP_MAX]) {
	(void)BifrostHeapWrite(
		&Heap[0],
		STDERR_FILENO,
		0,
		"+===============================================================================================================+\n"
		"| Running BifrostFlatten() tests.                                                                               |\n"
		"+===============================================================================================================+\n"
	);

	struct TestArg Args[] = {
		{
			.InpPath = "",
			.OutPath = "",
			.Error = -EINVAL,
		},
		{
			.InpPath = "    ",
			.OutPath = "    ",
			.Prefix = 0,
		},
		{
			.InpPath = NULL,
			.OutPath = NULL,
			.Error = -EINVAL,
		},
		{
			.InpPath = "/does/not//not/...///.//.///exist/./..//at////all",
			.OutPath = "/does/not/not/.../exist/../at/all",
			.Prefix = 1,
		},
		{
			.InpPath = "/sys/class/hwmon/../hwmon/../hwmon/./../../class/hwmon",
			.OutPath = "/sys/class/hwmon/../hwmon/../hwmon/../../class/hwmon",
			.Prefix = 1,
		},
		{
			.InpPath = "/tmp/../../../../tmp/common/.//..////../tmp/common/.",
			.OutPath = "/tmp/../../../../tmp/common/../../tmp/common/",
			.Prefix = 1,
		},
		{
			.InpPath = "/var/run/././temp/../cache/../../log/../instances///./.././data/../example.txt",
			.OutPath = "/var/run/temp/../cache/../../log/../instances/../data/../example.txt",
			.Prefix = 1,
		},
		{
			.InpPath = "does/not//////////exist////at////all",
			.OutPath = "does/not/exist/at/all",
			.Prefix = 0,
		},
		{
			.InpPath = "does/not//not/...///.//.///exist/./..//at////all",
			.OutPath = "does/not/not/.../exist/../at/all",
			.Prefix = 0,
		},
		{
			.InpPath = ".",
			.OutPath = ".",
			.Prefix = 0,
		},
		{
			.InpPath = "..",
			.OutPath = "..",
			.Prefix = 0,
		},
		{
			.InpPath = "../.../../..",
			.OutPath = "../.../../..",
			.Prefix = 0,
		},
		{
			.InpPath = "../.../../../",
			.OutPath = "../.../../../",
			.Prefix = 0,
		},
		{
			.InpPath = "../../",
			.OutPath = "../../",
			.Prefix = 0,
		},
		{
			.InpPath = "../../foo/bar",
			.OutPath = "../../foo/bar",
			.Prefix = 0,
		},
		{
			.InpPath = "../../foo/bar/",
			.OutPath = "../../foo/bar/",
			.Prefix = 0,
		},
		{
			.InpPath = "../../foo/bar/..",
			.OutPath = "../../foo/bar/..",
			.Prefix = 0,
		},
		{
			.InpPath = "../../foo/bar/../..",
			.OutPath = "../../foo/bar/../..",
			.Prefix = 0,
		},
		{
			.InpPath = "../../foo/bar/../../..",
			.OutPath = "../../foo/bar/../../..",
			.Prefix = 0,
		},
		{
			.InpPath = "../../foo/bar/./././///",
			.OutPath = "../../foo/bar/",
			.Prefix = 0,
		},
		{
			.InpPath = "..//",
			.OutPath = "../",
			.Prefix = 0,
		},
		{
			.InpPath = "../foo",
			.OutPath = "../foo",
			.Prefix = 0,
		},
		{
			.InpPath = "../foo/",
			.OutPath = "../foo/",
			.Prefix = 0,
		},
		{
			.InpPath = "../foo/..",
			.OutPath = "../foo/..",
			.Prefix = 0,
		},
		{
			.InpPath = "../쿿/퀀/𘚟/../■",
			.OutPath = "../쿿/퀀/𘚟/../■",
			.Prefix = 0,
		},
		{
			.InpPath = "./",
			.OutPath = ".",
			.Prefix = 0,
		},
		{
			.InpPath = "././/./",
			.OutPath = ".",
			.Prefix = 0,
		},
		{
			.InpPath = ".//",
			.OutPath = ".",
			.Prefix = 0,
		},
		{
			.InpPath = ".////./.",
			.OutPath = ".",
			.Prefix = 0,
		},
		{
			.InpPath = "./foo",
			.OutPath = "foo",
			.Prefix = 0,
		},
		{
			.InpPath = "./foo/./bar",
			.OutPath = "foo/bar",
			.Prefix = 0,
		},
		{
			.InpPath = "/",
			.OutPath = "/",
			.Prefix = 1,
		},
		{
			.InpPath = "/.",
			.OutPath = "/",
			.Prefix = 1,
		},
		{
			.InpPath = "/..",
			.OutPath = "/..",
			.Prefix = 1,
		},
		{
			.InpPath = "/...",
			.OutPath = "/...",
			.Prefix = 1,
		},
		{
			.InpPath = "/../..",
			.OutPath = "/../..",
			.Prefix = 1,
		},
		{
			.InpPath = "/../../",
			.OutPath = "/../../",
			.Prefix = 1,
		},
		{
			.InpPath = "/..//",
			.OutPath = "/../",
			.Prefix = 1,
		},
		{
			.InpPath = "//",
			.OutPath = "//",
			.Prefix = 2,
		},
		{
			.InpPath = "//.",
			.OutPath = "//",
			.Prefix = 2,
		},
		{
			.InpPath = "//..",
			.OutPath = "//..",
			.Prefix = 2,
		},
		{
			.InpPath = "//../../",
			.OutPath = "//../../",
			.Prefix = 2,
		},
		{
			.InpPath = "///",
			.OutPath = "/",
			.Prefix = 1,
		},
		{
			.InpPath = "///////",
			.OutPath = "/",
			.Prefix = 1,
		},
		{
			.InpPath = "//foo/bar",
			.OutPath = "//foo/bar",
			.Prefix = 2,
		},
		{
			.InpPath = "/foo/bar/../..",
			.OutPath = "/foo/bar/../..",
			.Prefix = 1,
		},
		{
			.InpPath = "/foo/bar/../../..",
			.OutPath = "/foo/bar/../../..",
			.Prefix = 1,
		},
		{
			.InpPath = "/foo/bar/./././///",
			.OutPath = "/foo/bar/",
			.Prefix = 1,
		},
		{
			.InpPath = "/path///////to/////file",
			.OutPath = "/path/to/file",
			.Prefix = 1,
		},
		{
			.InpPath = "/path//to///file",
			.OutPath = "/path/to/file",
			.Prefix = 1,
		},
		{
			.InpPath = "/쿿/퀀/𘚟/../■",
			.OutPath = "/쿿/퀀/𘚟/../■",
			.Prefix = 1,
		},
		{
			.InpPath = "/쿿/퀀/𘚟/■",
			.OutPath = "/쿿/퀀/𘚟/■",
			.Prefix = 1,
		},
		{
			.InpPath = "//foo/bar/./././///",
			.OutPath = "//foo/bar/",
			.Prefix = 2,
		},
		{
			.InpPath = "path//to///file",
			.OutPath = "path/to/file",
			.Prefix = 0,
		},
		{
			.InpPath = "쿿/퀀/𘚟/■",
			.OutPath = "쿿/퀀/𘚟/■",
			.Prefix = 0,
		},
		{
			.InpPath = "a",
			.OutPath = "a",
			.Prefix = 0,
		},
		{
			.InpPath = "../a",
			.OutPath = "../a",
			.Prefix = 0,
		},
		{
			.InpPath = "a/..",
			.OutPath = "a/..",
			.Prefix = 0,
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
