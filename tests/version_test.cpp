#include "version.hpp"

#include <gtest/gtest.h>

TEST(VersionTest, MatchesProjectVersion)
{
    EXPECT_STREQ(EXPECTED_VERSION, echoferret::version);
}
