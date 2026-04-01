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
#include <stdlib.h>
#include <string.h>

int main(void) {
	(void)fprintf(
		stderr,
		"\n"
		"+===============================================================================================================+\n"
		"| Running BifrostSwap() tests.                                                                                  |\n"
		"+===============================================================================================================+\n"
	);
	
	{
		int A = 23;
		int B = 46;
		BifrostSwap(&A, &B, sizeof(A));

		if (A != 46 || B != 23) {
			(void)fprintf(stderr, "Fatal error in File: '%s', Line: '%d'\n", __FILE__, __LINE__);
			abort();
		}

		(void)fprintf(stderr, "[+] TEST PASSED: Swapped integers '%d' -> '%d'\n", A, B);
	}

	{
		float A = 12.23;
		float B = 72.112;
		BifrostSwap(&A, &B, sizeof(A));

		if ((int)A != 72 || (int)B != 12) {
			(void)fprintf(stderr, "Fatal error in File: '%s', Line: '%d'\n", __FILE__, __LINE__);
			abort();
		}

		(void)fprintf(stderr, "[+] TEST PASSED: Swapped floats '%f' -> '%f'\n", A, B);
	}

	{
		double A = 122.23;
		double B = 712.112;
		BifrostSwap(&A, &B, sizeof(A));

		if ((int)A != 712 || (int)B != 122) {
			(void)fprintf(stderr, "Fatal error in File: '%s', Line: '%d'\n", __FILE__, __LINE__);
			abort();
		}

		(void)fprintf(stderr, "[+] TEST PASSED: Swapped double '%f' -> '%f'\n", A, B);
	}

	{
		char *A = "Sds";
		char *B = "Understand";
		BifrostSwap(&A, &B, sizeof(A));

		if (strcmp(A, "Understand") != 0 || strcmp(B, "Sds") != 0) {
			(void)fprintf(stderr, "Fatal error in File: '%s', Line: '%d'\n", __FILE__, __LINE__);
			abort();
		}

		(void)fprintf(stderr, "[+] TEST PASSED: Swapped pointers '%s' -> '%s'\n", A, B);
	}

	{
		char A[] = "Unreal";
		char B[] = "Fathomably";
		BifrostSwap(&A, &B, sizeof(A) - 1);

		if (strcmp(A, "Fathom") != 0 || strcmp(B, "Unrealably") != 0) {
			(void)fprintf(stderr, "Fatal error in File: '%s', Line: '%d'\n", __FILE__, __LINE__);
			abort();
		}

		(void)fprintf(stderr, "[+] TEST PASSED: Swapped array '%s' -> '%s'\n", A, B);
	}

	return EXIT_SUCCESS;
}
