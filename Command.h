#pragma once
#include <utility>
#include <string>
#include <vector>

// Abstract base class: every command (built-in or external) implements execute().
// It cannot be instantiated because execute() is pure virtual.
class Command {
public:
    explicit Command(std::vector<std::string> args) : args_(std::move(args)) {}

    // Virtual destructor: deleting a derived command through a Command*
    // (or a std::unique_ptr<Command>) calls the derived destructor correctly.
    virtual ~Command() = default;

    // Returns the exit status (0 = success), like a real shell command.
    virtual int execute() = 0;

    virtual std::string name() const = 0;

protected:
    std::vector<std::string> args_;
};

// Intermediate abstract class for commands that run inside the shell process
// (no fork/exec). Still abstract: it does not implement execute().
class BuiltinCommand : public Command {
public:
    using Command::Command;
};
