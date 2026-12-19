#pragma once
enum call {
    PID, TID, OUTPUT, YIELD, SLEEP, EXIT, GROW, THREAD, THREAD_EXIT, CLOCK, SPAWN, WAIT, KILL, INPUT
};
enum error {
    IO_ERROR=-5, DENIED = -1, AGAIN = -11, NO_MEMORY = -12, BAD_ADDRESS = -14,
    INVALID = -22, UNKNOWN = -38
};
enum { SHIFT=1, CTRL=2, ALT=4, CAPS=8, KEY=1, POINTER=2 };
struct event { unsigned type,code,down,mods,ch,x,y,buttons; };
