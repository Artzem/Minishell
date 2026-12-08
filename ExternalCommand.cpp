#include "Command.h"
#include "ExternalCommand.h"
#include "SignalHandler.h"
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

    // Fork Failed
    if (code == -1) {
        perror("fork");
        return 1;
    }
    // Child  Runs
    else if (code == 0) {

        setpgid(0, 0);
        SignalHandler::resetChild();
        // Error Checking
        if (execvp(commandName_.c_str(), argv.data()) == -1) {
            perror("execvp");
            exit(127);
        }
    }
    // Parent
    else {
        setpgid(code, code);
        // Parent background
        // we can write new commands
        if (isBackground_) {
            // add job/command to list
            manager_.addJob({0, code, JobState::Running, commandName_});
        }
        else {
            // parent foreground
            // have to wait for child to finnish

            // give child priority and it controls
            SignalHandler::giveTerminal(code);

            int status;

            pid_t result = waitpid(code, &status, WUNTRACED);

            SignalHandler::restoreTerminal();
          
            if (result == -1) {
                return 1;
            }

            if (WIFSTOPPED(status)) {
                manager_.addJob({0, code, JobState::Stopped, commandName_});
            }
        }
    }
 return 0;
}


