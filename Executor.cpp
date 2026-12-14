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

    if (parse.isOutput) {
        // logic for >

        int saved = dup(1);

        if (saved == -1) {
            return -1;
        }

        int df = open(parse.outputFile.c_str(),O_RDWR | O_CREAT| O_TRUNC,0644);
        // eror check
        if (df == -1) {
            std::cerr << "minishell: redirection failed\n";
            close(saved);
            return -1; 
        }

        if (dup2(df, 1) == -1) {
            close(df);
            close(saved);
            return -1;
        }
        int status = factory.create(parse.commands[0],parse.isBackground, manager)->execute();

        dup2(saved,1);
        close(df);
        close(saved);
        return status;
    }

    if (parse.isOutputEnd) {
        //   logic for >>
        int saved = dup(1);

        if (saved == -1) {
            return -1;
        }

        int df = open(parse.outputFile.c_str(),O_RDWR | O_CREAT | O_APPEND,0644);

        // eror check
        if (df == -1) {
            std::cerr << "minishell: redirection failed\n";
            close(saved);
            return -1; 
        }

        if (dup2(df, 1) == -1) {
            close(df);
            close(saved);
            return -1;
        }

        int status = factory.create(parse.commands[0],parse.isBackground, manager)->execute();

        dup2(saved,1);
        close(df);
        close(saved);
        return status;
    }

    int saved = -1;
    if (parse.isInput) {
        //   logic for <

        saved = dup(0);
        if (saved == -1) {
            return -1;
        }

        int df = open(parse.inputFile.c_str(),O_RDONLY);
        // error check
        if (df == -1) {
            std::cerr << "minishell: redirection failed\n";
            close(saved);
            return -1; 
        }

        if (dup2(df, 0) == -1) {
            close(df);
            close(saved);
            return -1;
        }
        close(df);

    }

    if (parse.isPipe) {
    
    int prev = -1;
    int status = 0;

    for (int i = 0; i < parse.commands.size(); i++) {
        int fd[2];

        if (i < parse.commands.size() - 1) {
            if (pipe(fd) == -1) return -1;
        }

        int child = fork();

        if (child == -1) return -1;

        if (child == 0) {
            if (prev != -1) {
                dup2(prev, 0);
                close(prev);
            }

            if (i < parse.commands.size() - 1) {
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

        if (prev != -1) close(prev);

        if (i < parse.commands.size() - 1) {
            close(fd[1]);
            prev = fd[0];
        }
    }

    if (prev != -1) close(prev);

    for (int i = 0; i < parse.commands.size(); i++) {
        wait(nullptr);
    }
    if (saved != -1) {
        dup2(saved, 0);
        close(saved);
    }

    return status;
}
    int status;
    if (!command) {
        std::cerr << "minishell: command not found\n";
        status = 127;
    } else {
        status = command->execute();
    }
    if (saved != -1) {
        dup2(saved, 0);
        close(saved);
    }
    return status;
}
