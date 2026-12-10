#include "ExportCommand.h"
#include <iostream>

ExportCommand::ExportCommand(std::vector<std::string> args)
    : BuiltinCommand(std::move(args)) {}

int ExportCommand::execute() {
    if (args_.empty()) {
        std::cerr << "missing argument\n";
        return -1;
    }
    if (args_.size() != 1) {
        std::cerr << "Invalid number of arguments\n";
        return -1;
    }

    size_t x = args_[0].find("=");
    if (x == std::string::npos || x == 0) {
        std::cerr << "Invalid argument\n";
        return -1;
    }

    int y = setenv(args_[0].substr(0,x).c_str(), args_[0].substr(x+1).c_str(), 1);

    if (y == 0) {
        return 0;
    } else {
        return -1;
    }
}
