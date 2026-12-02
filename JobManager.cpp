#include "JobManager.h"
using namespace std;


void JobManager::addJob(Job job) {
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

