#include "version.h"
#include <iostream>

            void trainman::version::print_header(const std::string & appname) {
                std::cout << ascii_hline << std::endl;
                std::cout << ascii_logo << std::endl;
                std::cout << ascii_hline << std::endl;
                std::cout << "Trainman " << appname << std::endl;
                std::cout << "Version: " << major << '.' << minor;
                std::cout << " revision: " << git_revision << std::endl;
                std::cout << ascii_hline << std::endl;

            }
