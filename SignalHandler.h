#pragma once
#include <sys/types.h>

class SignalHandler {

public:
    static void setup();
    static void resetChild();
    static void giveTerminal(pid_t pid);
    static void restoreTerminal();

};

