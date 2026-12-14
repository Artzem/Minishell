#include "BgCommand.h"
#include <signal.h>
#include <iostream>

BgCommand::BgCommand(vector<string> args, JobManager& manager)
    : Command(std::move(args)), manager_(manager) {}

int BgCommand::execute() {

    if (args_.empty() || args_[0][0] != '%') {
        cerr << "bg: invalid job ID\n";
        return 1;
    }

    int id;

    try {
        id = stoi(args_[0].substr(1));
    }
    catch (...) {
        cerr << "bg: invalid job ID\n";
        return 1;
    }

    for (Job& job : manager_.jobs_) {

        if (job.id == id && job.state == JobState::Stopped) {

            if (kill(-job.pid, SIGCONT) == -1) {
                return 1;
            }

            manager_.UpdateState(id, JobState::Running);

            return 0;
        }
    }
    cerr << "bg: job not found or already completed\n";  
    return 1;
}