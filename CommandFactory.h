// #pragma once

// #include "Command.h"
// #include "Parser.h"

// #include <memory>

// // Decides which concrete Command subclass to build from the parser's output.
// // Adding a new command = one new class + one new branch here.
// class CommandFactory {
// public:
//     // Returns nullptr if the command is unknown.
//     std::unique_ptr<Command> create(const ParsedCommand& parsed) const;
// };


#pragma once
#include <memory>
#include "parser.h"
#include "Command.h"
#include "JobManager.h"
using namespace std;

class CommandFactory{

public:
    std::unique_ptr<Command> create(ParsedCommand& parse, bool isBackground, JobManager& manager) const;

};


