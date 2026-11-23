#include "version.h"
#include <iostream>
#include "logger.h"

void trainman::version::print_header(const std::string &appname)
{
    trainman::log_regular << ascii_hline << std::endl;
    trainman::log_regular << ascii_logo << std::endl;
    trainman::log_regular << ascii_hline << std::endl;
    trainman::log_regular << "Trainman " << appname << std::endl;
    trainman::log_regular << "Copyright (C) 2026-2027: Matt Kaminski " << std::endl;
    trainman::log_regular << "Version: " << major << '.' << minor;
    trainman::log_regular << " revision: " << git_revision << std::endl;
    trainman::log_regular << "Compiled on: " << __DATE__ << " at " << __TIME__ << std::endl;
    trainman::log_regular << "Build type: " << CMAKE_BUILD_TYPE << ", " << TRAINMAN_TARGET << std::endl;
    trainman::log_regular << "Compiler: " << COMPILER_PATH << " " << CMAKE_CXX_COMPILER_TARGET << std::endl;
    trainman::log_regular << "Compiler version: " << __VERSION__ << std::endl;

    trainman::log_regular << ascii_hline << std::endl;
}
