#include "SignalHandler.h"
#include <unistd.h>
// allows us to use 'signal' method
#include <signal.h>

void SignalHandler::setup() {
    // if 1st arg then --> 2nd arg
    // "ctrl+c"
    signal(SIGINT,SIG_IGN);
    // "ctrl+z"
    signal(SIGTSTP,SIG_IGN);
    signal(SIGTTOU, SIG_IGN);
    signal(SIGTTIN, SIG_IGN);
}

// Child inherits parents "ignore" signal
// but we dont want that
void SignalHandler::resetChild() {
    signal(SIGINT, SIG_DFL);
    signal(SIGTSTP, SIG_DFL);
    signal(SIGTTOU, SIG_DFL);
    signal(SIGTTIN, SIG_DFL);
}

void SignalHandler::giveTerminal(pid_t pid) {
    // if a terminal exists
    if (isatty(0)) {
        // hand over input to process passed in
        tcsetpgrp(0,pid);
    }

}

void SignalHandler::restoreTerminal() {
    giveTerminal(getpgrp());
}
