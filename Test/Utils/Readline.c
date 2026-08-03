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
#include <string.h>

int main(void) {
	struct BifrostHeap Heap = { 0 };
	(void)BifrostHeapWrite(&Heap, STDERR_FILENO, 0, "What message do you want to display? ");

	for (int Error = 0; /* ( x _ x ) */; /* ( x _ x) */) {
		Heap.Len = 0;

	TryReadAgain:
		Error = BifrostRead(&Heap, 0, STDIN_FILENO, BIFROST_IO_READLINE);

		if (Error < 0) {
			if (Error != -EAGAIN && Error != -EWOULDBLOCK) {
				(void)BifrostHeapWrite(&Heap, STDERR_FILENO, 0, "Failed to read from the standard input: %s\n", strerror(-Error));
				break;
			}

			if (Heap.Len == 0) {
				goto TryReadAgain;
			}
		}

	TryWriteAgain:
		Error = BifrostWrite(Heap.Ptr, Heap.Len, STDOUT_FILENO, 0);

		if (Error < 0) {
			if (Error == -EAGAIN || Error == -EWOULDBLOCK) {
				goto TryWriteAgain;
			}

			(void)BifrostHeapWrite(&Heap, STDERR_FILENO, 0, "Failed to write to standard output: %s\n", strerror(-Error));
			break;
		}

		if (strncmp(Heap.Ptr, "exit", Heap.Len - 1) == 0) {
			break;
		}
	}

	return BifrostMemFree(Heap.Ptr, Heap.Cap, 1, BIFROST_MEM_ZEROED), 0;
}
