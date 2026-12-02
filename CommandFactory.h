# pragma once
#include <memory>
#include "parser.h"
#include "Command.h"
#include "JobManager.h"
using namespace std;

class CommandFactory{

public:
 
    unique_ptr<Command> create(ParsedType& parse, JobManager& manager) const;

};
