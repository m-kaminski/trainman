#include "version.h"
#include <iostream>

void trainman::version::print_header(const std::string &appname)
{
    std::cout << ascii_hline << std::endl;
    std::cout << ascii_logo << std::endl;
    std::cout << ascii_hline << std::endl;
    std::cout << "Trainman " << appname << std::endl;
    std::cout << "Version: " << major << '.' << minor;
    std::cout << " revision: " << git_revision << std::endl;
    std::cout << "Compiled on: " << __DATE__ << " at " << __TIME__ << std::endl;
    std::cout << "Build type: " << CMAKE_BUILD_TYPE << ", " << TRAINMAN_TARGET << std::endl;
    std::cout << "Compiler: " << COMPILER_PATH << " " << CMAKE_CXX_COMPILER_TARGET << std::endl;
    std::cout << "Compiler version: " << __VERSION__ << std::endl;

    std::cout << ascii_hline << std::endl;
}
