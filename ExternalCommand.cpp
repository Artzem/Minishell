#include "Command.h"
#include "ExternalCommand.h"
#include <iostream>
#include<unistd.h>
#include <sys/wait.h>
#include <cstdlib>
using namespace std;

ExternalCommand::ExternalCommand(string commandName,
                                 vector<string> args,
                                 bool isBackground,
                                 JobManager& manager)
    : Command(std::move(args)),
      commandName_(std::move(commandName)),
      isBackground_(isBackground),
      manager_(manager) {}

int ExternalCommand::execute() {
    // Convert vector<string> into a vector<char*>.
    vector<char*> argv;
    argv.push_back(commandName_.data());
    for (string& arg : args_) { argv.push_back(arg.data());}
    argv.push_back(nullptr);





    // Creates the child fork
    pid_t code = fork();
    // Error Checking
    if (code == -1) {
        perror("fork");
        return 1;
    }
    // Child Work Runs
    else if (code == 0) {
        // Error Checking
        if (execvp(commandName_.c_str(), argv.data()) == -1) {
            perror("execvp");
            exit(127);
        }


    }
    
    else {
        if (isBackground_) {
            manager_.addJob({0, code, JobState::Running, commandName_});
        }
        else {
            waitpid(code, nullptr, 0);
        }
    }
 return 0;
}


