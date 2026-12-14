// #include "Parser.h"

// #include <sstream>

// ParsedCommand Parser::parse(const std::string& line) const {
//     ParsedCommand result;
//     std::istringstream stream(line);
//     std::string token;

//     if (stream >> token) {
//         result.name = token;
//     }
//     while (stream >> token) {
//         result.args.push_back(token);
//     }
//     return result;
// }


#include "parser.h"
#include <sstream>
#include <iostream>
#include <glob.h>
using namespace std;

ParsedType parser::parse(string line) {
    // object that will store the user input
    ParsedType result;

    // the whole message is currently in "ss"
    istringstream ss(line);
    string token;

    // bool pipe = false;

    // the command wanted by user

    // args
    // 1 by 1 if ss--> token (then push to array)
    // stores temporary command in pipeline 
    ParsedCommand pipe;
    while (ss >> token) {

        if (token == ">") {
            result.isOutput = true;

            // next token should be the file name
            if (ss >> token) {
                result.outputFile = token;
            }
        }
        else if (token == ">>") {
            result.isOutputEnd = true;
            // next token should be the file name
            if (ss >> token) {
                result.outputFile = token;
            }
        }
        else  if (token == "<") {
            result.isInput = true;

          if (ss >> token) {
            result.inputFile = token;
        }
        }
        else  if (token == "|" || token == "||") {
            if (pipe.name.empty() || token == "||") {
                cout << "Invalid command syntax\n";
                result.isError = true;
                // return result;
            }
            result.commands.push_back(pipe);
            pipe = ParsedCommand();
            result.isPipe = true;
            // result.isPipe = true;
            // result.name = "";
            // pipe = true;
        }

        else if (token == "&") {
          result.isBackground = true;
        }
        else if (token.substr(0,1) == "$") {
            // extract env var value
            string sub = token.substr(1);
            // convert into C-syle string for getenv()
            const char* inpt =  sub.c_str();
            char* value = getenv(inpt);


            if (value != nullptr) {
                if (pipe.name.empty()) {
                    pipe.name = value;
                }
                else {
                    pipe.args.emplace_back(value);
                }
            }

        }
        else if (token.find('*') != string::npos) {
            glob_t matches{};

            if (glob(token.c_str(), 0, nullptr, &matches) == 0) {
                for (size_t i = 0; i < matches.gl_pathc; i++) {
                    pipe.args.emplace_back(matches.gl_pathv[i]);
                }
            } else {
                pipe.args.push_back(token);
            }

            globfree(&matches);
        }
        
        else {
            // if (result.name.empty()) {
            // result.name = token;
            // }
            // else {
            //     result.args.push_back(token);
            // }
            // checks whether the current command has a name yet
            if (pipe.name.empty()) {
                pipe.name = token;
            }
            else {
                pipe.args.push_back(token);
            }
        }

        // not my line 
        // else {
        //     result.args.push_back(token);
        // }

    }
    // checks whether there's a final command to save after the loop ends.
    if (!pipe.name.empty()) {
        result.commands.push_back(pipe);
    }
    if (result.isPipe && pipe.name.empty()) {
        cout << "Invalid command syntax\n";
        result.isError = true;
        return result;
    }
    if (result.isOutput && result.outputFile.empty()) {
        cout << "Missing output filename\n";
        result.isError = true;
    }

    if (result.isOutputEnd && result.outputFile.empty()) {
        cout << "Missing output filename\n";
        result.isError = true;
    }

    if (result.isInput && result.inputFile.empty()) {
        cout << "Missing input filename\n";
        result.isError = true;
    }



    // return the result
    if (!result.commands.empty()) {
        result.name = result.commands[0].name;
        result.args = result.commands[0].args;
    }

    return result;
    
};
