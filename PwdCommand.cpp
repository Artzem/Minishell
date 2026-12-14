#include "PwdCommand.h"
#include <iostream>
#include <unistd.h>

PwdCommand::PwdCommand(std::vector<std::string> args)
    : Command(std::move(args)) {}


// #include <unistd.h>
// #include "PwdCommand.h"
// #include <iostream>
// using namespace std;

// logic for the code
int PwdCommand::execute() {

    char buffer[PATH_MAX];
    
    if (getcwd(buffer,PATH_MAX)!= NULL) {
        std::cout << "Current Working Directory: " << buffer<< "\n";
    }
    else {
        std::cerr <<"Error Getting Directory";
    }

    return 0;
}

