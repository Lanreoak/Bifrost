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
#include <string.h>

struct TestArg {
	const char *Filepath;
	const char *Dirname;
	const char *Basename;
};

static int TestDirname__(struct BifrostHeap *Heap, struct BifrostHeap *Reap, struct TestArg Arg) {
	int Error = BifrostDirname(Heap, Arg.Filepath);

	if (Error < 0) {
		(void)BifrostHeapWrite(Heap, STDERR_FILENO, 0,
			"[-] TEST FAILED: Failed to resolve '%s' dirname\n"
			"\t+=======================================================================================================+\n"
			"\t| Result.                                                                                               |\n"
			"\t+=======================================================================================================+\n"
			"\tErrNum: '%03d', Description: '%s'\n", Arg.Filepath, -Error, strerror(-Error)
		);
		return -1;
	}

	size_t Len = strlen(Arg.Dirname);

	if (Len != Heap->Len || strcmp(Arg.Dirname, Heap->Ptr) != 0) {
		(void)BifrostHeapWrite(Reap, STDERR_FILENO, 0,
			"[-] TEST FAILED: Failed to resolve '%s' dirname\n"
			"\t+=======================================================================================================+\n"
			"\t| Expected Result.                                                                                      |\n"
			"\t+=======================================================================================================+\n"
			"\tLen: %zu, Path: '%s'\n"
			"\t+=======================================================================================================+\n"
			"\t| Actual Result.                                                                                        |\n"
			"\t+=======================================================================================================+\n"
			"\tLen: %zu, Path: '%s'\n", Arg.Filepath, Len, Arg.Dirname, Heap->Len, Heap->Ptr
		);
		return -1;
	}

	Error = BifrostBasename(Heap, Arg.Filepath);

	if (Error < 0) {
		(void)BifrostHeapWrite(Heap, STDERR_FILENO, 0,
			"[-] TEST FAILED: Failed to resolve '%s' basename\n"
			"\t+=======================================================================================================+\n"
			"\t| Result.                                                                                               |\n"
			"\t+=======================================================================================================+\n"
			"\tErrNum: '%03d', Description: '%s'\n", Arg.Filepath, -Error, strerror(-Error)
		);
		return -1;
	}

	Len = strlen(Arg.Basename);

	if (Len != Heap->Len || strcmp(Arg.Basename, Heap->Ptr) != 0) {
		(void)BifrostHeapWrite(Reap, STDERR_FILENO, 0,
			"[-] TEST FAILED: Failed to resolve '%s' basename\n"
			"\t+=======================================================================================================+\n"
			"\t| Expected Result.                                                                                      |\n"
			"\t+=======================================================================================================+\n"
			"\tLen: %zu, Path: '%s'\n"
			"\t+=======================================================================================================+\n"
			"\t| Actual Result.                                                                                        |\n"
			"\t+=======================================================================================================+\n"
			"\tLen: %zu, Path: '%s'\n", Arg.Filepath, Len, Arg.Basename, Heap->Len, Heap->Ptr
		);
		return -1;
	}

	return BifrostHeapWrite(Heap, STDERR_FILENO, 0, "[+] TEST PASSED: Path: '%s'\n", Arg.Filepath), 0;
}

static void RunTest__(struct BifrostHeap *Heap) {
	(void)BifrostHeapWrite(Heap, STDERR_FILENO, 0,
		"+===============================================================================================================+\n"
		"| Running Bifrost{Base,Dir}name() tests.                                                                        |\n"
		"+===============================================================================================================+\n"
	);

	struct TestArg Args[] = {
		{
			.Filepath = "/home/user/Untitled",
			.Dirname  = "/home/user",
			.Basename = "Untitled",
		},
		{
			.Filepath = "/home/user/Untitled/",
			.Dirname  = "/home/user",
			.Basename = "Untitled/",
		},
		{
			.Filepath = "/home/user/Untitled////",
			.Dirname  = "/home/user",
			.Basename = "Untitled/",
		},
		{
			.Filepath = "/bin////////////////////////////////////////////////////////////////////////////////",
			.Dirname  = "/",
			.Basename = "bin/",
		},
		{
			.Filepath = "bin////////////////////////////////////////////////////////////////////////////////",
			.Dirname  = ".",
			.Basename = "bin/",
		},
		{
			.Filepath = "/",
			.Dirname  = "/",
			.Basename = "/",
		},
		{
			.Filepath = "//",
			.Dirname  = "//",
			.Basename = "//",
		},
		{
			.Filepath = "///",
			.Dirname  = "/",
			.Basename = "/",
		},
		{
			.Filepath = ".",
			.Dirname  = ".",
			.Basename = ".",
		},
		{
			.Filepath = "..",
			.Dirname  = ".",
			.Basename = "..",
		},
		{
			.Filepath = "../..",
			.Dirname  = "..",
			.Basename = "..",
		},
		{
			.Filepath = "../../..",
			.Dirname  = "../..",
			.Basename = "..",
		},
		{
			.Filepath = "../",
			.Dirname  = ".",
			.Basename = "../",
		},
		{
			.Filepath = "../../",
			.Dirname  = "..",
			.Basename = "../",
		},
		{
			.Filepath = "../../../",
			.Dirname  = "../..",
			.Basename = "../",
		},
		{
			.Filepath = "./",
			.Dirname  = ".",
			.Basename = ".",
		},
		{
			.Filepath = "././",
			.Dirname  = ".",
			.Basename = ".",
		},
		{
			.Filepath = "./././",
			.Dirname  = ".",
			.Basename = ".",
		},
		{
			.Filepath = ".",
			.Dirname  = ".",
			.Basename = ".",
		},
		{
			.Filepath = "./.",
			.Dirname  = ".",
			.Basename = ".",
		},
		{
			.Filepath = "././.",
			.Dirname  = ".",
			.Basename = ".",
		},
		{
			.Filepath = "./..",
			.Dirname  = ".",
			.Basename = "..",
		},
		{
			.Filepath = "./../",
			.Dirname  = ".",
			.Basename = "../",
		},
		{
			.Filepath = "Test",
			.Dirname  = ".",
			.Basename = "Test",
		},
		{
			.Filepath = "./Test",
			.Dirname  = ".",
			.Basename = "Test",
		},
		{
			.Filepath = "././Test",
			.Dirname  = ".",
			.Basename = "Test",
		},
		{
			.Filepath = "./././Test",
			.Dirname  = ".",
			.Basename = "Test",
		},
		{
			.Filepath = "//Test",
			.Dirname  = "//",
			.Basename = "Test",
		},
		{
			.Filepath = "Documents/Dir//file.txt",
			.Dirname  = "Documents/Dir",
			.Basename = "file.txt",
		},
		{
			.Filepath = "Documents/file.txt",
			.Dirname  = "Documents",
			.Basename = "file.txt",
		},
		{
			.Filepath = "/home//user///Documents//file.txt",
			.Dirname  = "/home/user/Documents",
			.Basename = "file.txt",
		},
		{
			.Filepath = "//server/share/file",
			.Dirname  = "//server/share",
			.Basename = "file",
		},
		{
			.Filepath = "/.bashrc",
			.Dirname  = "/",
			.Basename = ".bashrc",
		},
		{
			.Filepath = ".bashrc",
			.Dirname  = ".",
			.Basename = ".bashrc",
		},
		{
			.Filepath = "/home/user/.config/",
			.Dirname  = "/home/user",
			.Basename = ".config/",
		},
		{
			.Filepath = "/home/user/..",
			.Dirname  = "/home/user",
			.Basename = "..",
		},
		{
			.Filepath = "/home/user/../",
			.Dirname  = "/home/user",
			.Basename = "../",
		},
		{
			.Filepath = "/home/user/Documents/.",
			.Dirname  = "/home/user",
			.Basename = "Documents/",
		},
		{
			.Filepath = "/home/user/Documents/./.",
			.Dirname  = "/home/user",
			.Basename = "Documents/",
		},
		{
			.Filepath = "/home/user/Saved Files/file 1.txt",
			.Dirname  = "/home/user/Saved Files",
			.Basename = "file 1.txt",
		},
		{
			.Filepath = "Testing/Test1/Test2/../..",
			.Dirname  = "Testing/Test1/Test2/..",
			.Basename = "..",
		},
		{
			.Filepath = "Does/Not//////////Exist////At////All",
			.Dirname  = "Does/Not/Exist/At",
			.Basename = "All",
		},
	};

	struct BifrostHeap Reap = { 0 };

	for (size_t Index = 0; Index < sizeof(Args) / sizeof(Args[0]); Index += 1) {
		(void)TestDirname__(Heap, &Reap, Args[Index]);
	}

	BifrostFree(Reap.Ptr, Reap.Cap, 1, BIFROST_MEM_ZEROED);
}

int main(void) {
	struct BifrostHeap Heap = { 0 };
	return RunTest__(&Heap), BifrostFree(Heap.Ptr, Heap.Cap, 1, BIFROST_MEM_ZEROED), 0;
}

