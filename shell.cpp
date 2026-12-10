#include <filesystem>
using namespace std;

#include <readline/readline.h>

#include <cstdlib>
#include <readline/history.h>
#include <iostream>
#include "shell.h"
#include "Executor.h"
#include "SignalHandler.h"
#include <sstream>



        // Create Parser object
        parser parseObj;
        // Create a CommandFactory object
        CommandFactory factoryObj;
        // Create Executor object
        Executor executorObj;

        JobManager manager;

      int shell::run() {
            int statusCode = 0;
          string line;
          SignalHandler::setup();

          const char* home = getenv("HOME");
          string historyPath = string(home) + "/.minishell_history";
          read_history(historyPath.c_str());
          while (true) {

              // create a char pointer
              char* buff = readline(">> ");

              if (buff == nullptr)break;

              line = buff;

              if (!line.empty()) {
                  add_history(buff);
              }
              free(buff);
              if (line == "exit") break;
              if (line.empty()) continue;

              // parse the input and return an ParsedType
              ParsedType result = parseObj.parse(line);

              // Pass in the "result" to the command factory and returns a ptr
              unique_ptr<Command> command = factoryObj.create(result, manager);
              manager.UpdatedJobStatuses();


              write_history(historyPath.c_str());
              // execute the command
             statusCode = executorObj.run(*command,result);
          }

            return statusCode;

      }