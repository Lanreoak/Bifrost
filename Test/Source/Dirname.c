//+=============================================================================================================+
//| Copyright (C) 2025-2026 Kolade Ayomide                                                                      |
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

#include <string.h>

#include "Bifrost.h"

#define TEST_HEAP_MAX (sizeof(TestHeap) / sizeof(TestHeap[0]))

struct TestArg {
	const char *Filepath;
	const char *Dirname;
	const char *Basename;
	size_t Prefix;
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
	int Error = BifrostDirname(&Heap[1], Arg.Filepath, &Prefix);

	if (Error < 0) {
		(void)BifrostHeapWrite(
			&Heap[0],
			STDERR_FILENO,
			0,
			"[-] TEST FAILED: Failed to resolve `%s' dirname\n"
			"\t+=======================================================================================================+\n"
			"\t| Result.                                                                                               |\n"
			"\t+=======================================================================================================+\n"
			"\tErrNum: `%03d', Description: `%s'\n", Arg.Filepath, -Error, strerror(-Error)
		);
		return -1;
	}

	size_t Len = strlen(Arg.Dirname);

	if (Len != Heap[1].Len || strcmp(Arg.Dirname, Heap[1].Ptr) != 0 || Prefix != Arg.Prefix) {
		(void)BifrostHeapWrite(
			&Heap[0],
			STDERR_FILENO,
			0,
			"[-] TEST FAILED: Failed to resolve `%s' dirname\n"
			"\t+=======================================================================================================+\n"
			"\t| Expected Result.                                                                                      |\n"
			"\t+=======================================================================================================+\n"
			"\tLen: %zu, Prefix: %zu, Path: `%s'\n"
			"\t+=======================================================================================================+\n"
			"\t| Actual Result.                                                                                        |\n"
			"\t+=======================================================================================================+\n"
			"\tLen: %zu, Prefix: %zu, Path: `%s'\n", Arg.Filepath, Len, Arg.Prefix, Arg.Dirname, Heap[1].Len, Prefix, Heap[1].Ptr
		);
		return -1;
	}

	Error = BifrostBasename(&Heap[1], Arg.Filepath, &Prefix);

	if (Error < 0) {
		(void)BifrostHeapWrite(
			&Heap[0],
			STDERR_FILENO,
			0,
			"[-] TEST FAILED: Failed to resolve `%s' basename\n"
			"\t+=======================================================================================================+\n"
			"\t| Result.                                                                                               |\n"
			"\t+=======================================================================================================+\n"
			"\tErrNum: `%03d', Description: `%s'\n", Arg.Filepath, -Error, strerror(-Error)
		);
		return -1;
	}

	Len = strlen(Arg.Basename);

	if (Len != Heap[1].Len || strcmp(Arg.Basename, Heap[1].Ptr) != 0) {
		(void)BifrostHeapWrite(
			&Heap[0],
			STDERR_FILENO,
			0,
			"[-] TEST FAILED: Failed to resolve `%s' basename\n"
			"\t+=======================================================================================================+\n"
			"\t| Expected Result.                                                                                      |\n"
			"\t+=======================================================================================================+\n"
			"\tLen: %zu, Prefix: %zu, Path: `%s'\n"
			"\t+=======================================================================================================+\n"
			"\t| Actual Result.                                                                                        |\n"
			"\t+=======================================================================================================+\n"
			"\tLen: %zu, Prefix: %zu, Path: `%s'\n", Arg.Filepath, Len, Arg.Prefix, Arg.Basename, Heap[1].Len, Prefix, Heap[1].Ptr
		);
		return -1;
	}

	(void)BifrostHeapWrite(&Heap[0], STDERR_FILENO, 0, "[+] TEST PASSED: Path: `%s'\n", Arg.Filepath);
	return 0;
}

static void RunTest__(struct BifrostHeap *Heap) {
	(void)BifrostHeapWrite(
		&Heap[0],
		STDERR_FILENO,
		0,
		"+===============================================================================================================+\n"
		"| Running Bifrost{Base,Dir}name() tests.                                                                        |\n"
		"+===============================================================================================================+\n"
	);

	struct TestArg Args[] = {
		{
			.Filepath = "/home/user/Untitled",
			.Dirname  = "/home/user",
			.Basename = "Untitled",
			.Prefix = 1,
		},
		{
			.Filepath = "/home/user/Untitled/",
			.Dirname  = "/home/user",
			.Basename = "Untitled/",
			.Prefix = 1,
		},
		{
			.Filepath = "/home/user/Untitled////",
			.Dirname  = "/home/user",
			.Basename = "Untitled/",
			.Prefix = 1,
		},
		{
			.Filepath = "/bin////////////////////////////////////////////////////////////////////////////////",
			.Dirname  = "/",
			.Basename = "bin/",
			.Prefix = 1,
		},
		{
			.Filepath = "bin////////////////////////////////////////////////////////////////////////////////",
			.Dirname  = ".",
			.Basename = "bin/",
			.Prefix = 0,
		},
		{
			.Filepath = "/",
			.Dirname  = "/",
			.Basename = "/",
			.Prefix = 1,
		},
		{
			.Filepath = "//",
			.Dirname  = "//",
			.Basename = "//",
			.Prefix = 2,
		},
		{
			.Filepath = "///",
			.Dirname  = "/",
			.Basename = "/",
			.Prefix = 1,
		},
		{
			.Filepath = ".",
			.Dirname  = ".",
			.Basename = ".",
			.Prefix = 0,
		},
		{
			.Filepath = "..",
			.Dirname  = ".",
			.Basename = "..",
			.Prefix = 0,
		},
		{
			.Filepath = "../..",
			.Dirname  = "..",
			.Basename = "..",
			.Prefix = 0,
		},
		{
			.Filepath = "../../..",
			.Dirname  = "../..",
			.Basename = "..",
			.Prefix = 0,
		},
		{
			.Filepath = "../",
			.Dirname  = ".",
			.Basename = "../",
			.Prefix = 0,
		},
		{
			.Filepath = "../../",
			.Dirname  = "..",
			.Basename = "../",
			.Prefix = 0,
		},
		{
			.Filepath = "../../../",
			.Dirname  = "../..",
			.Basename = "../",
			.Prefix = 0,
		},
		{
			.Filepath = "./",
			.Dirname  = ".",
			.Basename = ".",
			.Prefix = 0,
		},
		{
			.Filepath = "././",
			.Dirname  = ".",
			.Basename = ".",
			.Prefix = 0,
		},
		{
			.Filepath = "./././",
			.Dirname  = ".",
			.Basename = ".",
			.Prefix = 0,
		},
		{
			.Filepath = ".",
			.Dirname  = ".",
			.Basename = ".",
			.Prefix = 0,
		},
		{
			.Filepath = "./.",
			.Dirname  = ".",
			.Basename = ".",
			.Prefix = 0,
		},
		{
			.Filepath = "././.",
			.Dirname  = ".",
			.Basename = ".",
			.Prefix = 0,
		},
		{
			.Filepath = "./..",
			.Dirname  = ".",
			.Basename = "..",
			.Prefix = 0,
		},
		{
			.Filepath = "./../",
			.Dirname  = ".",
			.Basename = "../",
			.Prefix = 0,
		},
		{
			.Filepath = "Test",
			.Dirname  = ".",
			.Basename = "Test",
			.Prefix = 0,
		},
		{
			.Filepath = "./Test",
			.Dirname  = ".",
			.Basename = "Test",
			.Prefix = 0,
		},
		{
			.Filepath = "././Test",
			.Dirname  = ".",
			.Basename = "Test",
			.Prefix = 0,
		},
		{
			.Filepath = "./././Test",
			.Dirname  = ".",
			.Basename = "Test",
			.Prefix = 0,
		},
		{
			.Filepath = "//Test",
			.Dirname  = "//",
			.Basename = "Test",
			.Prefix = 2,
		},
		{
			.Filepath = "Documents/Dir//file.txt",
			.Dirname  = "Documents/Dir",
			.Basename = "file.txt",
			.Prefix = 0,
		},
		{
			.Filepath = "Documents/file.txt",
			.Dirname  = "Documents",
			.Basename = "file.txt",
			.Prefix = 0,
		},
		{
			.Filepath = "/home//user///Documents//file.txt",
			.Dirname  = "/home/user/Documents",
			.Basename = "file.txt",
			.Prefix = 1,
		},
		{
			.Filepath = "//server/share/file",
			.Dirname  = "//server/share",
			.Basename = "file",
			.Prefix = 2,
		},
		{
			.Filepath = "/.bashrc",
			.Dirname  = "/",
			.Basename = ".bashrc",
			.Prefix = 1,
		},
		{
			.Filepath = ".bashrc",
			.Dirname  = ".",
			.Basename = ".bashrc",
			.Prefix = 0,
		},
		{
			.Filepath = "/home/user/.config/",
			.Dirname  = "/home/user",
			.Basename = ".config/",
			.Prefix = 1,
		},
		{
			.Filepath = "/home/user/..",
			.Dirname  = "/home/user",
			.Basename = "..",
			.Prefix = 1,
		},
		{
			.Filepath = "/home/user/../",
			.Dirname  = "/home/user",
			.Basename = "../",
			.Prefix = 1,
		},
		{
			.Filepath = "/home/user/Documents/.",
			.Dirname  = "/home/user",
			.Basename = "Documents/",
			.Prefix = 1,
		},
		{
			.Filepath = "/home/user/Documents/./.",
			.Dirname  = "/home/user",
			.Basename = "Documents/",
			.Prefix = 1,
		},
		{
			.Filepath = "/home/user/Saved Files/file 1.txt",
			.Dirname  = "/home/user/Saved Files",
			.Basename = "file 1.txt",
			.Prefix = 1,
		},
		{
			.Filepath = "Testing/Test1/Test2/../..",
			.Dirname  = "Testing/Test1/Test2/..",
			.Basename = "..",
			.Prefix = 0,
		},
		{
			.Filepath = "Does/Not//////////Exist////At////All",
			.Dirname  = "Does/Not/Exist/At",
			.Basename = "All",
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
