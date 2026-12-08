#include "JobManager.h"
#include <sys/wait.h>
using namespace std;


void JobManager::addJob(Job job) {
    job.id = counter;
    counter++;
    jobs_.push_back(job);
}

void JobManager::UpdateState(int JobId, JobState newState) {
   // "&" --> change original not change copy
    for (Job& job:jobs_) {
        if (job.id == JobId)
        {
            job.state = newState;
        }

    }

}

// runs and detects changes in status
void JobManager::UpdatedJobStatuses() {

    for (Job& job: jobs_) {
        // we only care if running or paused
        if (job.state == JobState::Done) continue; // dont run all below

        int status;
        pid_t result = waitpid(job.pid, &status, WNOHANG | WUNTRACED | WCONTINUED);

        if (result<=0) continue; // dont run code below

        // if stopped for some reason we change status
        if (WIFSTOPPED(status)) {
            UpdateState(job.id,JobState::Stopped );
        }
        // if running or unpaused for some reason we change status
        if (WIFCONTINUED(status)) {
            UpdateState(job.id,JobState::Running);
        }
        // if exited or signal change
        if (WIFEXITED(status) || WIFSIGNALED(status)) {
            UpdateState(job.id, JobState::Done);
        }





    }


}
