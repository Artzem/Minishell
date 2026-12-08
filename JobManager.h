#pragma once
#include <vector>
#include <sys/types.h>
// #include <unordered_map>
using namespace std;

enum class JobState {Running, Stopped,Done};


// "Job" Type
struct Job {
    int id;  // used to identify it in a hashmap
    pid_t pid;
    JobState state;
    string commandName;
};


class JobManager {

public:
    void addJob(Job job);
    void UpdateState (int JobId,JobState newState);
    void UpdatedJobStatuses();
    vector <Job> jobs_; // array of jobs
    int counter = 1;
    // unordered_map<int, Job> jobMap; // HashMap so easier/faster to find details of a job

};


