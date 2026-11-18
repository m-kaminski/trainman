#include <gtest/gtest.h>


#include <cstdint>
#include "../common/include/train_semaphore.h"



TEST(train_semaphoreTest, train_semaphoreDefault)
{
    trainman::train_semaphore s1(5);
    std::stringstream ss;
    ss << s1;
    std::cout << ss.str() << std::endl;
    EXPECT_EQ(ss.str() , "Semaphore 5: red:off,yellow:off,green:off");
    // 1. Empty the underlying string buffer
}


TEST(train_semaphoreTest, train_semaphoreYellowTrue)
{
    trainman::train_semaphore s1;
    std::stringstream ss;
    s1.set_aspect(trainman::train_semaphore_light_color::yellow, true);
    ss << s1;
    std::cout << ss.str() << std::endl;
    assert(ss.str() == "Semaphore 0: red:off,yellow:on,green:off");
}
