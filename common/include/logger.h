#pragma once
#include <ostream>
namespace trainman {

    extern std::ostream log_trace;
    extern std::ostream log_debug;
    extern std::ostream log_info;
    extern std::ostream log_warn;
    extern std::ostream log_error;
    extern std::ostream log_regular; // expected output - always printed
}