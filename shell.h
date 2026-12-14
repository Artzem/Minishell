#pragma once

#include "CommandFactory.h"
#include "Executor.h"
#include "parser.h"
#include "JobManager.h"
#include <string>

class shell {
public:
    // explicit Shell(std::string prompt = "minishell$ ");

    int run();

private:
    std::string prompt_;
    parser parser_;
    Executor executor_;
    JobManager manager_;
    CommandFactory factory_;
};
