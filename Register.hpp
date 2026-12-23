/*
    This header files is to declare the LOGS of the functions calls
    The log files are saved in TXT format so are more readable
    format suggested: DD-MM-YYYY HH-MM-SS [TYPE] [FROM]: [DESCRIPTION]

    registers will be written in the arbritary place that APPDATA structre has defined for the first
    time (after validation) if not the first time then keeps using the same directory and file!
*/
#pragma once
#ifndef REGISTER
#define REGISTER
#include "Config.hpp"

void InitRegisterFile(const APPDATA &config);
void Register();

#endif