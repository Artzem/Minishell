#include "BgCommand.h"
#include <signal.h>

BgCommand::BgCommand(vector<string> args, JobManager& manager)
    : Command(std::move(args)), manager_(manager) {}

int BgCommand::execute() {

    if (args_.empty() || args_[0][0] != '%') {
        return 1;
    }

    int id;

    try {
        id = stoi(args_[0].substr(1));
    }
    catch (...) {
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

    return 1;
}