#include "UnsetCommand.h"
#include "iostream"
using namespace std;

UnsetCommand::UnsetCommand(std::vector<std::string> args)
    : BuiltinCommand(std::move(args)) {}

int UnsetCommand::execute() {
    if (args_.empty()) {
        std::cerr << "unset: missing variable name\n";
        return 1;
    }
    if (args_.size() != 1) {
    std::cerr << "unset: too many arguments\n";
    return 1;
    }       

    int x = unsetenv(args_[0].c_str());

    if (x == 0) {
        return 0;
    }
    else {
        std::cerr << "failed to unset " << args_[0] << "\n";
        return -1;
    }
}