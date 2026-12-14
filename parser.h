#pragma once
#include <vector>
#include <string>
using namespace std;

struct ParsedCommand {
    std::string name;
    std::vector<std::string> args;
};
// creating a new Type
struct ParsedType {

    string name;
    vector <string> args;

    // if need redirection
    bool isOutput = false; // "eg: echo Artem > file.txt (replace current text)"
    bool isOutputEnd = false; // >> (appends) / adds output to the end of the file 
    bool isInput = false; // "<" prints from file
    bool isPipe = false; // "|"
    bool isBackground = false;
    string filePath;
    string inputFile;
    string outputFile;
    vector<ParsedCommand> commands;
    bool empty() const {
        return commands.empty();
    }

    bool isError = false; 

};


class parser {

public:
    ParsedType parse(string line);
};