#include "FgCommand.h"
#include <sys/wait.h>
#include <signal.h>

FgCommand::FgCommand(vector<string> args, JobManager& manager)
    : Command(std::move(args)), manager_(manager) {}

int FgCommand::execute() {

    if (args_.empty()) {
        return 1;
    }
    // Convert "%2" into 2
    int id;

    try {
        id = stoi(args_[0].substr(1));
    }
    catch (...) {
        return 1;
    }
    for (Job& job : manager_.jobs_) {

        if (job.id == id && job.state != JobState::Done) {
            // Resume if stopped
            if (job.state == JobState::Stopped) {
                if (kill(job.pid, SIGCONT) == -1)
                    return 1;
                manager_.UpdateState(id, JobState::Running);
            }

            // Wait for process
            int status;

            if (waitpid(job.pid, &status, WUNTRACED) == -1)
                return 1;

            if (WIFSTOPPED(status)) {
                manager_.UpdateState(id, JobState::Stopped);
            }
            else {
                manager_.UpdateState(id, JobState::Done);
            }

            return 0;
        }
    }

    return 1;
}