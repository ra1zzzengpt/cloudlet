#include <gtest/gtest.h>
#include <cloudlet-protocol/utils/bytes_cast.hpp>

TEST(BytesValidation, BasicBytes)
{
    std::span<const std::byte> bytes = asBytes(1234);
    EXPECT_EQ(static_cast<int>(bytes[0]),0xd2);
}

TEST(BytesValidation, StringBytes)
{
    std::string test_string = "Hello";
    std::vector<std::byte> bytes = stringToBytes(test_string);
    const std::array<std::byte, 5> expected{
        std::byte{0x48}, std::byte{0x65}, std::byte{0x6C},
        std::byte{0x6C}, std::byte{0x6F}
    };
    EXPECT_TRUE(std::ranges::equal(bytes, expected));
}