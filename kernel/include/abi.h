#pragma once
enum call {
    PID, TID, OUTPUT, YIELD, SLEEP, EXIT, GROW, THREAD, THREAD_EXIT, CLOCK, SPAWN, WAIT, KILL
};
enum error {
    DENIED = -1, AGAIN = -11, NO_MEMORY = -12, BAD_ADDRESS = -14,
    INVALID = -22, UNKNOWN = -38
};
