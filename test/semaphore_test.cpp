#include <gtest/gtest.h>

#include "semaphore.h"

#include <array>
#include <cstdint>



TEST(SemaphoreTest, SemaphoreDefault)
{

    trainman::semaphore s1;
    std::stringstream ss;
    ss << s1;
    std::cout << ss.str() << std::endl;
    EXPECT_EQ(ss.str() , "red:off,yellow:off,green:off");
    // 1. Empty the underlying string buffer
}


TEST(SemaphoreTest, SemaphoreYellowTrue)
{

    trainman::semaphore s1;
    std::stringstream ss;
    s1.set_aspect(trainman::semaphore_light_color::yellow, true);
    ss << s1;
    std::cout << ss.str() << std::endl;
    assert(ss.str() == "red:off,yellow:on,green:off");
}
