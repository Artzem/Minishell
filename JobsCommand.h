#pragma once

#include "Command.h"
#include "JobManager.h"

class JobsCommand : public Command {

public:
    explicit JobsCommand(JobManager& manager);

    int execute() override;

    string name() const override {
        return "jobs";
    }

private:
    JobManager& manager_;
};