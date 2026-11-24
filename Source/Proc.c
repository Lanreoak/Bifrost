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

#if !defined(_POSIX_C_SOURCE)
	#define _POSIX_C_SOURCE (200809L)
#endif

#include <Bifrost.h>
#include <errno.h>
#include <fcntl.h>
#include <string.h>
#include <sys/wait.h>

//+=============================================================================================================+
//| Anonymous pipes to the standard streams of a child process.                                                 |
//+=============================================================================================================+
struct BifrostPipe__ {
	//+=====================================================================================================+
	//| The stdio structure returned to the parent process.                                                 |
	//+=====================================================================================================+
	struct BifrostStdio *Ptr;

	//+=====================================================================================================+
	//| The read end of the pipe.                                                                           |
	//+=====================================================================================================+
	int RdEnd;

	//+=====================================================================================================+
	//| The write end of the pipe.                                                                          |
	//+=====================================================================================================+
	int WrEnd;
};

//+=============================================================================================================+
//| Validates BifrostStdio structure parameters.                                                                |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| - Stdinp:                                                                                                   |
//|   The standard input file descriptor of the child process. Stdinp must be passed in as a non-NULL pointer   |
//|   and Stdinp->Flag must contain either of the BIFROST_STDIO_* constants.                                    |
//|                                                                                                             |
//| - Stderr:                                                                                                   |
//|   The standard error file descriptor of the child process. Stderr must be passed in as a non-NULL pointer   |
//|   and Stderr->Flag must contain either of the BIFROST_STDIO_* constants.                                    |
//|                                                                                                             |
//| - Stdout:                                                                                                   |
//|   The standard output file descriptor of the child process. Stdout must be passed in as a non-NULL pointer  |
//|   and Stdout->Flag must contain either of the BIFROST_STDIO_* constants.                                    |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and on errors, this function will return a negative number that     |
//| corresponds to the detected error, i.e., -errno.                                                            |
//+=============================================================================================================+
static int BifrostValidate__(struct BifrostStdio *Stdinp, struct BifrostStdio *Stderr, struct BifrostStdio *Stdout) {
	struct BifrostStdio *Stdio[] = { Stdinp, Stderr, Stdout };

	for (size_t Index = 0; Index < sizeof(Stdio) / sizeof(Stdio[0]); Index += 1) {
		if (Stdio[Index] != NULL && ((Stdio[Index]->Flag == BIFROST_STDIO_USERFD && Stdio[Index]->File >= 0) || Stdio[Index]->Flag == BIFROST_STDIO_ASPIPE || Stdio[Index]->Flag == BIFROST_STDIO_PARENT)) {
			continue;
		}

		return -EINVAL;
	}

	return 0;
}

//+=============================================================================================================+
//| Creates non-blocking pipes for the standard streams of the child process.                                   |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| - InpPipe:                                                                                                  |
//|   The structure containing file descriptors to the standard input of the child process. InpPipe must be     |
//|   passed in as a non-NULL pointer.                                                                          |
//|                                                                                                             |
//| - ErrPipe:                                                                                                  |
//|   The structure containing file descriptors to the standard error of the child process. ErrPipe must be     |
//|   passed in as a non-NULL pointer.                                                                          |
//|                                                                                                             |
//| - OutPipe:                                                                                                  |
//|   The structure containing file descriptors to the standard output of the child process. OutPipe must be    |
//|   passed in as a non-NULL pointer.                                                                          |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and on errors, this function will return a negative number that     |
//| corresponds to the detected error, i.e., -errno.                                                            |
//+=============================================================================================================+
static int BifrostCreatePipes__(struct BifrostPipe__ *InpPipe, struct BifrostPipe__ *ErrPipe, struct BifrostPipe__ *OutPipe) {
	int Pipe[2] = { -1, -1 };

	if (InpPipe->Ptr->Flag == BIFROST_STDIO_ASPIPE) {
		if (pipe(Pipe) < 0 || fcntl(InpPipe->RdEnd = Pipe[0], F_SETFL, O_RDONLY | O_NONBLOCK) < 0 || fcntl(InpPipe->WrEnd = Pipe[1], F_SETFL, O_WRONLY | O_NONBLOCK) < 0) {
			return -errno;
		}
	}

	if (ErrPipe->Ptr->Flag == BIFROST_STDIO_ASPIPE) {
		if (pipe(Pipe) < 0 || fcntl(ErrPipe->RdEnd = Pipe[0], F_SETFL, O_RDONLY | O_NONBLOCK) < 0 || fcntl(ErrPipe->WrEnd = Pipe[1], F_SETFL, O_WRONLY | O_NONBLOCK) < 0) {
			return -errno;
		}
	}

	if (OutPipe->Ptr->Flag == BIFROST_STDIO_ASPIPE) {
		if (pipe(Pipe) < 0 || fcntl(OutPipe->RdEnd = Pipe[0], F_SETFL, O_RDONLY | O_NONBLOCK) < 0 || fcntl(OutPipe->WrEnd = Pipe[1], F_SETFL, O_WRONLY | O_NONBLOCK) < 0) {
			return -errno;
		}
	}

	return 0;
}

//+=============================================================================================================+
//| Closes all the pipes opened by BifrostProcInit() and returns Error.                                         |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| - InpPipe:                                                                                                  |
//|   The structure containing file descriptors to the standard input of the child process.                     |
//|                                                                                                             |
//| - ErrPipe:                                                                                                  |
//|   The structure containing file descriptors to the standard error of the child process.                     |
//|                                                                                                             |
//| - OutPipe:                                                                                                  |
//|   The structure containing file descriptors to the standard output of the child process.                    |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return whatever value was provided for Error.                                            |
//+=============================================================================================================+
static int BifrostClosePipes__(struct BifrostPipe__ InpPipe, struct BifrostPipe__ ErrPipe, struct BifrostPipe__ OutPipe, int Error) {
	if (InpPipe.Ptr->Flag == BIFROST_STDIO_ASPIPE) {
		if (InpPipe.RdEnd != -1) {
			(void)close(InpPipe.RdEnd);
		}

		if (InpPipe.WrEnd != -1) {
			(void)close(InpPipe.WrEnd);
		}
	}

	if (ErrPipe.Ptr->Flag == BIFROST_STDIO_ASPIPE) {
		if (ErrPipe.RdEnd != -1) {
			(void)close(ErrPipe.RdEnd);
		}

		if (ErrPipe.WrEnd != -1) {
			(void)close(ErrPipe.WrEnd);
		}
	}

	if (OutPipe.Ptr->Flag == BIFROST_STDIO_ASPIPE) {
		if (OutPipe.RdEnd != -1) {
			(void)close(OutPipe.RdEnd);
		}

		if (OutPipe.WrEnd != -1) {
			(void)close(OutPipe.WrEnd);
		}
	}

	return Error;
}

//+=============================================================================================================+
//| Redirects the file descriptors for the standard IO streams of the child process.                            |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| - InpPipe:                                                                                                  |
//|   The structure containing file descriptors to the standard input of the child process. InpPipe must be     |
//|   passed in as a non-NULL pointer.                                                                          |
//|                                                                                                             |
//| - ErrPipe:                                                                                                  |
//|   The structure containing file descriptors to the standard error of the child process. ErrPipe must be     |
//|   passed in as a non-NULL pointer.                                                                          |
//|                                                                                                             |
//| - OutPipe:                                                                                                  |
//|   The structure containing file descriptors to the standard output of the child process. OutPipe must be    |
//|   passed in as a non-NULL pointer.                                                                          |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return 0 on success, and on errors, this function will return a negative number that     |
//| corresponds to the detected error, i.e., -errno.                                                            |
//+=============================================================================================================+
static int BifrostDuplicatePipes__(struct BifrostPipe__ *InpPipe, struct BifrostPipe__ *ErrPipe, struct BifrostPipe__ *OutPipe) {
	int Error = 0;

	switch (InpPipe->Ptr->Flag) {
		case BIFROST_STDIO_ASPIPE:
			if (dup2(InpPipe->RdEnd, STDIN_FILENO) < 0) {
				Error = -errno;
			}

			(void)close(InpPipe->RdEnd), InpPipe->RdEnd = -1;
			(void)close(InpPipe->WrEnd), InpPipe->WrEnd = -1;
			break;

		case BIFROST_STDIO_USERFD:
			if (dup2(InpPipe->Ptr->File, STDIN_FILENO) < 0) {
				Error = -errno;
			}

			break;
	}

	switch (ErrPipe->Ptr->Flag) {
		case BIFROST_STDIO_ASPIPE:
			if (dup2(ErrPipe->WrEnd, STDERR_FILENO) < 0) {
				Error = -errno;
			}

			(void)close(ErrPipe->RdEnd), ErrPipe->RdEnd = -1;
			(void)close(ErrPipe->WrEnd), ErrPipe->WrEnd = -1;
			break;

		case BIFROST_STDIO_USERFD:
			if (dup2(ErrPipe->Ptr->File, STDERR_FILENO) < 0) {
				Error = -errno;
			}

			break;
	}

	switch (OutPipe->Ptr->Flag) {
		case BIFROST_STDIO_ASPIPE:
			if (dup2(OutPipe->WrEnd, STDOUT_FILENO) < 0) {
				Error = -errno;
			}

			(void)close(OutPipe->RdEnd), OutPipe->RdEnd = -1;
			(void)close(OutPipe->WrEnd), OutPipe->WrEnd = -1;
			break;

		case BIFROST_STDIO_USERFD:
			if (dup2(OutPipe->Ptr->File, STDOUT_FILENO) < 0) {
				Error = -errno;
			}

			break;
	}

	return Error;
}

//+=============================================================================================================+
//| Executes the specified program as a child process.                                                          |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| - Argv:                                                                                                     |
//|   The command line of the program to execute. Argv must be passed in as a non-NULL pointer to a NULL        |
//|   terminated array of NUL terminated strings. Argv[0] must contain an absolute filepath.                    |
//|                                                                                                             |
//| - Envp:                                                                                                     |
//|   The environment of the program to execute. If Envp is passed in as NULL, the environment of the           |
//|   parent process will be inherited by the child process. If Envp is non-NULL, it must refer to a NULL       |
//|   terminated array of NUL terminated strings in the form 'NAME=CONTENT'.                                    |
//|                                                                                                             |
//| - Cwd:                                                                                                      |
//|   The current working directory of the program to execute. If Cwd is passed in as NULL, the current         |
//|   working directory of the parent process will be inherited by the child process. If Cwd is non-NULL,       |
//|   it must refer to a non-empty, NUL terminated string.                                                      |
//|                                                                                                             |
//| - Stdinp:                                                                                                   |
//|   The standard input file descriptor of the child process. Stdinp must be passed in as a non-NULL           |
//|   pointer, and Stdinp->File must contain a valid file descriptor opened for reading if Stdinp->Flag is      |
//|   BIFROST_STDIO_USERFD.                                                                                     |
//|                                                                                                             |
//| - Stderr:                                                                                                   |
//|   The standard error file descriptor of the child process. Stderr must be passed in as a non-NULL           |
//|   pointer, and Stderr->File must contain a valid file descriptor opened for writing if Stderr->Flag is      |
//|   BIFROST_STDIO_USERFD.                                                                                     |
//|                                                                                                             |
//| - Stdout:                                                                                                   |
//|   The standard output file descriptor of the child process. Stdout must be passed in as a non-NULL          |
//|   pointer, and Stdout->File must contain a valid file descriptor opened for writing if Stdout->Flag is      |
//|   BIFROST_STDIO_USERFD.                                                                                     |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return the Process ID of the child process on success, and on errors, this function      |
//| will return a negative number that corresponds to the detected error, i.e., -errno.                         |
//+=============================================================================================================+
int BifrostProcInit(char *Argv[], char *Envp[], const char *Cwd, struct BifrostStdio *Stdinp, struct BifrostStdio *Stderr, struct BifrostStdio *Stdout) {
	if (Argv == NULL || Argv[0] == NULL || Argv[0][0] != BIFROST_PATHSEP[0] || (Cwd != NULL && Cwd[0] == '\0') || BifrostValidate__(Stdinp, Stderr, Stdout) < 0) {
		return -EINVAL;
	}

	struct BifrostPipe__ InpPipe = { .Ptr = Stdinp, .RdEnd = -1, .WrEnd = -1 };
	struct BifrostPipe__ ErrPipe = { .Ptr = Stderr, .RdEnd = -1, .WrEnd = -1 };
	struct BifrostPipe__ OutPipe = { .Ptr = Stdout, .RdEnd = -1, .WrEnd = -1 };

	int Error = BifrostCreatePipes__(&InpPipe, &ErrPipe, &OutPipe);

	if (Error < 0) {
		return BifrostClosePipes__(InpPipe, ErrPipe, OutPipe, Error);
	}

	switch (Error = fork()) {
		case -1:
			return BifrostClosePipes__(InpPipe, ErrPipe, OutPipe, -errno);

		case 0:
			Error = BifrostDuplicatePipes__(&InpPipe, &ErrPipe, &OutPipe);

			if (Cwd != NULL) {
				Error = (chdir(Cwd) < 0) ? -errno : 0;
			}

			if (Error == 0) {
				extern char **environ;
				Error = (execve(Argv[0], Argv, (Envp == NULL) ? environ : Envp) < 0) ? -errno : 0;
			}

			_exit(Error);

		default:
			if (Stdinp->Flag == BIFROST_STDIO_ASPIPE) {
				(void)close(InpPipe.RdEnd), InpPipe.RdEnd = -1, Stdinp->File = InpPipe.WrEnd;
			}

			if (Stderr->Flag == BIFROST_STDIO_ASPIPE) {
				(void)close(ErrPipe.WrEnd), ErrPipe.WrEnd = -1, Stderr->File = ErrPipe.RdEnd;
			}

			if (Stdout->Flag == BIFROST_STDIO_ASPIPE) {
				(void)close(OutPipe.WrEnd), OutPipe.WrEnd = -1, Stdout->File = OutPipe.RdEnd;
			}

			return Error;
	}
}

//+=============================================================================================================+
//| Waits on a child process spawned by BifrostProcInit().                                                      |
//+=============================================================================================================+
//| PARAMETERS                                                                                                  |
//+=============================================================================================================+
//| - Pid:                                                                                                      |
//|   The process ID of the child process to wait for. Pid must refer to a valid child process spawned by       |
//|   BifrostProcInit().                                                                                        |
//+=============================================================================================================+
//| RETURN VALUE                                                                                                |
//+=============================================================================================================+
//| This function will return the exit code of the child process on success, and on errors, this function       |
//| will return a negative number that corresponds to the detected error, i.e., -errno.                         |
//+=============================================================================================================+
int BifrostProcWait(int Pid) {
	if (Pid <= 0) {
		return -EINVAL;
	}

	for (int Error = 0; /* (* ~ *) */; /* ( * .*) */) {
		if (waitpid((pid_t)Pid, &Error, 0) < 0) {
			return -errno;
		}

		if (WIFEXITED(Error) == 1) {
			return (signed char)WEXITSTATUS(Error);
		}

		if (WIFSIGNALED(Error) == 1) {
			return 1;
		}
	}
}
