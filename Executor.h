#pragma once
#include "Command.h"
#include "CommandFactory.h"
#include "parser.h"
#include "JobManager.h"
using namespace std;

class Executor {
public:
    int run(const CommandFactory& factory, ParsedType& parse, JobManager& manager) const;
};
