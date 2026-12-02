#include "JobsCommand.h"
#include <iostream>

using namespace std;

JobsCommand::JobsCommand(JobManager& manager)
    : Command(vector<string>{}),
      manager_(manager) {}

int JobsCommand::execute() {


    for (const Job& job: manager_.jobs_) {
        cout << job.id << " " << job.commandName << " "  << job.pid << " ";

        if (job.state == JobState::Running) {
            cout << "Running";
        }
        else if (job.state == JobState::Stopped) {
            cout << "Stopped";
        }
        else if (job.state == JobState::Done) {
            cout << "Done";
        }

        cout << endl;
    }

    return 0;
    }





