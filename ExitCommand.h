#pragma once

#include "Command.h"

#include <iostream>
#include <ostream>

// echo <args> — prints its arguments separated by spaces.
class ExitCommand : public BuiltinCommand {
public:
    // The output stream is injectable so unit tests can pass a std::ostringstream.
    explicit ExitCommand(std::vector<std::string> args);

    int execute() override;
    std::string name() const override { return "exit"; }
};
