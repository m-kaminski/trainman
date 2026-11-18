#pragma once

#include <string>
#include <cstdint>

namespace trainman
{
    namespace version
    {
        inline const std::string git_revision = TRAINMAN_GIT_REVISION;
        inline const uint32_t major = 0;
        inline const uint32_t minor = 1;

        inline const std::string ascii_logo =
            "              __________  ___    _____   ____  ______    _   __     \n"
            "             /_  __/ __ \\/   |  /  _/ | / /  |/  /   |  / | / /     \n"
            "              / / / /_/ / /| |  / //  |/ / /|_/ / /| | /  |/ /      \n"
            "             / / / _, _/ ___ |_/ // /|  / /  / / ___ |/ /|  /       \n"
            "            /_/ /_/ |_/_/  |_/___/_/ |_/_/  /_/_/  |_/_/ |_/        \n"
            "                            The Trainman Cometh                     ";
        inline const std::string ascii_hline =
            "============================================================================";

        void print_header(const std::string &appname);
    }
}