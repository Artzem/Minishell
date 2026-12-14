#pragma once
#include "Command.h"
#include "JobManager.h"

class BgCommand : public Command {
public:
    BgCommand(vector<string> args, JobManager& manager);

    int execute() override;

    string name() const override {
        return "bg";
    }

private:
    JobManager& manager_;
};