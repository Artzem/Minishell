#include "ExitCommand.h"

ExitCommand::ExitCommand(std::vector<std::string> args)
    : BuiltinCommand(std::move(args)) {}

// int ExitCommand::execute() {
//     for (std::size_t i = 0; i < args_.size(); ++i) {
//         if (i > 0) out_ << ' ';
//         out_ << args_[i];
//     }
//     out_ << '\n';
//     return 0;
// }

int ExitCommand::execute() {
    int exitCode = 0;

    // if (args_.size() > 1) {
    //     std::cerr << "Too many arguments\n";
    //     return 1;
    // }

    if (!args_.empty()) {
        exitCode = atoi(args_[0].c_str());
    }
    exit(exitCode);
}

// Done 