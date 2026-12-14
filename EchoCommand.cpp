#include "EchoCommand.h"
#include <iostream>
using namespace std;

EchoCommand::EchoCommand(std::vector<std::string> args)
    : Command(std::move(args)) {}

int EchoCommand::execute() {
    for (int x = 0; x< args_.size();x++) {
        cout << args_[x] + " ";

    }
    cout << '\n';
    return 0;
}

