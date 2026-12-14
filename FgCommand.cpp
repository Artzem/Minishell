#include "FgCommand.h"
#include "SignalHandler.h"
#include <sys/wait.h>
#include <signal.h>
#include <iostream>

FgCommand::FgCommand(vector<string> args, JobManager& manager)
    : Command(std::move(args)), manager_(manager) {}

int FgCommand::execute() {

    if (args_.empty() || args_[0][0] != '%') {
        cerr << "fg: invalid job ID\n";
        return 1;
    }

    int id;

    try {
        id = stoi(args_[0].substr(1));
    }
    catch (...) {
        cerr << "fg: invalid job ID\n";
        return 1;
    }

    for (Job& job : manager_.jobs_) {

        if (job.id == id && job.state != JobState::Done) {

            SignalHandler::giveTerminal(job.pid);

            // Resume if stopped
            if (job.state == JobState::Stopped) {

                if (kill(-job.pid, SIGCONT) == -1) {
                    SignalHandler::restoreTerminal();
                    return 1;
                }

                manager_.UpdateState(id, JobState::Running);
            }

            // Wait for process
            int status;
            pid_t result = waitpid(job.pid, &status, WUNTRACED);

            SignalHandler::restoreTerminal();

            if (result == -1) {
                return 1;
            }

            if (WIFSTOPPED(status)) {
                manager_.UpdateState(id, JobState::Stopped);
            }
            else {
                manager_.UpdateState(id, JobState::Done);
            }

            return 0;
        }
    }
    cerr << "fg: job not found or already completed\n";
    return 1;
}