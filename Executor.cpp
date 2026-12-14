#include "parser.h"
#include "Executor.h"
#include <iostream>

// For OS calls
#include <sys/wait.h>
#include <vector>
#include <fcntl.h>
#include <unistd.h>


int Executor::run(const CommandFactory& factory, ParsedType& parse, JobManager& manager) const {
    // Virtual dispatch: calls EchoCommand::execute(), or any other override.
    if (parse.commands.empty()) {
        std::cerr << "minishell: invalid command\n";
        return 127;
    }
    std::unique_ptr<Command> command = // factory.create(parse, manager);
    factory.create(parse.commands[0], parse.isBackground, manager);

    int savedInput = -1;
    if (parse.isInput) {
        //   logic for <

        savedInput = dup(0);
        if (savedInput == -1) {
            return -1;
        }

        int df = open(parse.inputFile.c_str(),O_RDONLY);
        // error check
        if (df == -1) {
            std::cerr << "minishell: redirection failed\n";
            close(savedInput);
            return -1;
        }

        if (dup2(df, 0) == -1) {
            close(df);
            close(savedInput);
            return -1;
        }
        close(df);

    }

    // Flush earlier built-in output before redirecting or forking.
    std::cout.flush();
    int status = 0;
    int savedOutput = -1;
    if (parse.isOutput || parse.isOutputEnd) {
        int flags = O_WRONLY | O_CREAT;
        if (parse.isOutput) {
            flags |= O_TRUNC;
        } else {
            flags |= O_APPEND;
        }

        savedOutput = dup(1);
        if (savedOutput == -1) {
            status = -1;
        } else {
            int df = open(parse.outputFile.c_str(), flags, 0644);
            if (df == -1 || dup2(df, 1) == -1) {
                std::cerr << "minishell: redirection failed\n";
                status = -1;
            }
            if (df != -1) close(df);
        }
    }

    if (status == 0 && parse.isPipe) {
        int prev = -1;
        int started = 0;

        for (int i = 0; i < parse.commands.size(); i++) {
            int fd[2];
            bool hasNext = i < parse.commands.size() - 1;

            if (hasNext && pipe(fd) == -1) {
                status = -1;
                break;
            }

            int child = fork();
            if (child == -1) {
                if (hasNext) {
                    close(fd[0]);
                    close(fd[1]);
                }
                status = -1;
                break;
            }

            if (child == 0) {
                if (prev != -1) {
                    dup2(prev, 0);
                    close(prev);
                }

                if (hasNext) {
                    close(fd[0]);
                    dup2(fd[1], 1);
                    close(fd[1]);
                }

                std::unique_ptr<Command> command = factory.create(parse.commands[i], parse.isBackground, manager);
                if (!command) {
                    std::cerr << "minishell: command not found\n";
                    _exit(127);
                }
                int status = command->execute();
                std::cout.flush();
                _exit(status);
            }

            started++;
            if (prev != -1) close(prev);
            prev = -1;
            if (hasNext) {
                close(fd[1]);
                prev = fd[0];
            }
        }

        if (prev != -1) close(prev);
        for (int i = 0; i < started; i++) {
            wait(nullptr);
        }
    } else if (status == 0) {
        if (!command) {
            std::cerr << "minishell: command not found\n";
            status = 127;
        } else {
            status = command->execute();
        }
    }

    if (savedOutput != -1) {
        std::cout.flush();
        dup2(savedOutput, 1);
        close(savedOutput);
    }
    if (savedInput != -1) {
        dup2(savedInput, 0);
        close(savedInput);
    }
    return status;
}
