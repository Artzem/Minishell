#pragma once

#include "Command.h"
#include "JobManager.h"
using namespace std;

class ExternalCommand : public Command {

public:
    ExternalCommand(string commandName, vector<string> args,
                bool isBackground, JobManager& manager);

    int execute() override;
    string name() const override { return "External";}

private:
    string commandName_;
    bool isBackground_;
    JobManager& manager_;

};
