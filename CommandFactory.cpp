#include "CommandFactory.h"
#include "JobsCommand.h"
#include "CdCommand.h"
#include "Command.h"
#include "EchoCommand.h"
#include "PwdCommand.h"
#include "ExportCommand.h"
#include "UnsetCommand.h"
#include "ExitCommand.h"
#include "ExternalCommand.h"
#include <iostream>
#include "BgCommand.h"
#include "FgCommand.h"
#include "ExportCommand.h"
#include "ExitCommand.h"
#include "UnsetCommand.h"
using namespace std;


std::unique_ptr<Command> CommandFactory::create( ParsedCommand& parse, bool isBackground, JobManager& manager) const  {
    if (parse.name.empty()) {
        return nullptr;
    }

    // ParsedCommand command = parse.name[0];

    if (parse.name == "cd") {
        return make_unique<CdCommand>(parse.args);
    }
     if (parse.name == "echo") {
         return make_unique<EchoCommand>(parse.args);
     }
    if (parse.name == "pwd") {
    return make_unique<PwdCommand>(parse.args);
    }
    if (parse.name == "bg") {
        return make_unique<BgCommand>(parse.args, manager);
    }
    if (parse.name == "fg") {
        return make_unique<FgCommand>(parse.args, manager);
    }
    if (parse.name == "export") {
        return make_unique<ExportCommand>(parse.args);
    }
    if (parse.name == "unset") {
        return make_unique<UnsetCommand>(parse.args);
    }
    if (parse.name == "exit") {
        return make_unique<ExitCommand>(parse.args);
    }
    if (parse.name == "jobs") {
        return make_unique<JobsCommand>(manager);
    }


    // Internal Command Logic Here
    else { 
        return make_unique<ExternalCommand>(
       parse.name, parse.args, isBackground, manager);

    }


}
