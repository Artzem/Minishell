# include "parser.h"
#include <sstream>
#include <glob.h>
using namespace std;

ParsedType parser::parse(string line) {
    // object that will store the user input
    ParsedType result;

    // the whole message is currently in "ss"
    istringstream ss(line);
    string token;

    // the command wanted by user
    if(ss >> token) {
        result.name = token;
    }

    // args
    // 1 by 1 if ss--> token (then push to array)
    while (ss >> token) {

        if (token == ">") {
            result.isOutput = true;

            // next token should be the file name
            if (ss >> token) {
                result.filePath = token;
            }
        }
        else if (token == ">>") {
            result.isOutputEnd = true;
            // next token should be the file name
            if (ss >> token) {
                result.filePath = token;
            }
        }
        else  if (token == "<") {
            result.isInput = true;

          if (ss >> token){result.filePath = token;}
        }
        else  if (token == "|") {
            result.isPipe = true;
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


            if (value != nullptr) result.args.emplace_back(value);

        }
        else if (token.find('*') != string::npos) {
            glob_t matches{};

            if (glob(token.c_str(), 0, nullptr, &matches) == 0) {
                for (size_t i = 0; i < matches.gl_pathc; i++) {
                    result.args.emplace_back(matches.gl_pathv[i]);
                }
            } else {
                result.args.push_back(token);
            }

            globfree(&matches);
        }
        // if not those chain commands add rest as args
        else {
            result.args.push_back(token);
        }
    }



    // return the result
    return result;
    
};

