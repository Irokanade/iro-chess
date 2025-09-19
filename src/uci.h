#pragma once
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#ifdef WIN64
    #include <windows.h>
#else
    #include <sys/time.h>
    #include <sys/types.h>
    #include <sys/select.h>
#endif

#include "defs.h"
#include "board.h"
#include "hashkeys.h"
#include "hashkeys.h"

extern int starttime;
extern int stopped;

int get_time_ms();
void uci_loop();