#include <unistd.h>
#include <cstdlib>
#include "CdCommand.h"
#include "Command.h"
using namespace std;


CdCommand::CdCommand(vector<string>args)
:Command(std::move(args)) {

}

//  Logic for the Cd Command
int CdCommand::execute() {

    if (args_.empty()) {
        const char* home = getenv("HOME");
        if (home == nullptr) { 
            return -1; }
        return chdir(home);
    }
    int result = chdir(args_[0].c_str());



    if (result == 0) {
        return 0;
    }
    else {
        return -1;
    }
}


