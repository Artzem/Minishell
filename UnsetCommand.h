#pragma once

#include "Command.h"

#include <vector>
#include <string>

// echo <args> — prints its arguments separated by spaces.
class UnsetCommand : public BuiltinCommand {
public:
    // The output stream is injectable so unit tests can pass a std::ostringstream.
    explicit UnsetCommand(std::vector<std::string> args);

    int execute() override;
    std::string name() const override { return "unset"; }

};
