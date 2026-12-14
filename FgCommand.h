#pragma once
#include "Command.h"
#include "JobManager.h"

class FgCommand : public Command {
public:
    FgCommand(vector<string> args, JobManager& manager);

    int execute() override;

    string name() const override {
        return "fg";
    }

private:
    JobManager& manager_;
};