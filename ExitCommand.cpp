#include "ExitCommand.h"

ExitCommand::ExitCommand(std::vector<std::string> args)
    : Command(std::move(args)) {}

int ExitCommand::execute() {
    int exitCode = 0;

    if (!args_.empty()) {
        exitCode = atoi(args_[0].c_str());
    }
    exit(exitCode);
}
