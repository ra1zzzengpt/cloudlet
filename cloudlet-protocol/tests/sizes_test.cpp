#include <gtest/gtest.h>
#include <cloudlet-protocol/package/package.hpp>

TEST(SizesTest, MaximumSizes)
{
    EXPECT_TRUE(MAXIMUM_HEADER_SIZE < MAXIMUM_PAYLOAD_SIZE);
    EXPECT_TRUE(MAXIMUM_PAYLOAD_SIZE >= MINIMUM_PAYLOAD_SIZE);
    EXPECT_TRUE(MAXIMUM_UNAUTH_PAYLOAD_SIZE <= MAXIMUM_PAYLOAD_SIZE);
}