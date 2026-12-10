#pragma once

#include "Command.h"

#include <string>
#include <vector>

// echo <args> — prints its arguments separated by spaces.
class ExportCommand : public BuiltinCommand {
public:
    // The output stream is injectable so unit tests can pass a std::ostringstream.
    explicit ExportCommand(std::vector<std::string> args);

    int execute() override;
    std::string name() const override { return "export"; }

};
