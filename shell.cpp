#include "shell.h"
#include "JobManager.h"
#include "CommandFactory.h"
#include "SignalHandler.h"
#include <iostream>
#include <cstdlib>
#include <string>
#include <readline/readline.h>
#include <vector>


int shell::run() {
    int statusCode = 0;
    std::string line;
    SignalHandler::setup();
    const char* home = getenv("HOME");
    string historyPath = string(home) + "/.minishell_history";
    read_history(historyPath.c_str());
    while (true) {
        // create a char pointer
        char* buff = readline(">> ");

        if (buff == nullptr)break;

        line = buff;

        if (!line.empty()) {
            add_history(buff);
        }
        free(buff);
        if (line == "exit") break;
        if (line.empty()) {
            continue; }

        // variable parsed separtes and stores user input(echo hello | world)
        ParsedType parsed = parser_.parse(line);

        if (parsed.name.empty()) {
            continue;
        }

        if (parsed.isError) {
            continue;
        }
    
        manager_.UpdatedJobStatuses();

        statusCode = executor_.run(factory_, parsed, manager_);
    }

    write_history(historyPath.c_str());
    return statusCode;
}

