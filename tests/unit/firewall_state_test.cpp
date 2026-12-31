#include "nexus/system/firewall_state.hpp"

#include <gtest/gtest.h>

using nexus::system::FirewallState;
using nexus::system::firewallStateFrom;
using nexus::system::firewallWord;

namespace {

constexpr long long kSecond = 1000000;
constexpr long long kNow = 1000 * kSecond;

std::string unit(const std::string& active, long long since = 0, const std::string& job = "") {
    return "Job=" + job + "\nActiveState=" + active +
           "\nActiveEnterTimestampMonotonic=" + std::to_string(since) + "\n";
}

}  // namespace

TEST(FirewallStateTest, RunningIsOn) {
    EXPECT_EQ(firewallStateFrom("running\n", unit("active", kNow - kSecond), kNow), FirewallState::On);
    EXPECT_EQ(firewallStateFrom("running", "", kNow), FirewallState::On);
}

TEST(FirewallStateTest, OffOnlyWhenBothSayItDoesNotRun) {
    EXPECT_EQ(firewallStateFrom("not running\n", unit("inactive"), kNow), FirewallState::Off);
    EXPECT_EQ(firewallStateFrom("not running\n", unit("failed"), kNow), FirewallState::Off);
    EXPECT_NE(firewallStateFrom("not running\n", "", kNow), FirewallState::Off);
    EXPECT_NE(firewallStateFrom("", unit("inactive"), kNow), FirewallState::Off);
}

// The Asus, 31 Dec 2026: launched, "active" for systemd, no answer yet.
TEST(FirewallStateTest, LaunchedButNotAnsweringYetIsStartingNotOff) {
    EXPECT_EQ(firewallStateFrom("not running\n", unit("active", kNow - 3 * kSecond), kNow),
              FirewallState::Starting);
    EXPECT_EQ(firewallStateFrom("not running\n", unit("activating"), kNow), FirewallState::Starting);
    // systemd has it in line and has not got to it.
    EXPECT_EQ(firewallStateFrom("not running\n", unit("inactive", 0, "214"), kNow), FirewallState::Starting);
}

TEST(FirewallStateTest, SilentForMinutesIsUnknownNotStartingForever) {
    EXPECT_EQ(firewallStateFrom("not running\n", unit("active", kNow - 121 * kSecond), kNow),
              FirewallState::Unknown);
}

TEST(FirewallStateTest, AnyOtherAnswerIsUnknown) {
    for (const char* answer : {"failed\n", "", "Authorization failed.\n", "Traceback (most recent call last):\n"})
        EXPECT_EQ(firewallStateFrom(answer, unit("active", kNow - 900 * kSecond), kNow), FirewallState::Unknown)
            << answer;
    EXPECT_EQ(firewallStateFrom("not running\n", unit("active", 99999999999999), kNow), FirewallState::Unknown);
    EXPECT_EQ(firewallStateFrom("not running\n", "ActiveState=active\nActiveEnterTimestampMonotonic=x\n", kNow),
              FirewallState::Unknown);
}

// Word for word from a real start of the image, 31 December 2026.
TEST(FirewallStateTest, WaitingOnDbusIsNotAnAnswer) {
    const std::string waiting = "Waiting on dbus connection...\n";
    EXPECT_EQ(firewallStateFrom(waiting + "not running\n", unit("inactive"), kNow), FirewallState::Off);
    EXPECT_EQ(firewallStateFrom(waiting + "running\n", unit("active", kNow - kSecond), kNow), FirewallState::On);
    EXPECT_EQ(firewallStateFrom(waiting + "not running\n", unit("active", kNow - kSecond), kNow),
              FirewallState::Starting);
    EXPECT_NE(firewallStateFrom(waiting, unit("inactive"), kNow), FirewallState::Off);
}

TEST(FirewallStateTest, WordsForPeople) {
    EXPECT_EQ(firewallWord(FirewallState::On), "on");
    EXPECT_EQ(firewallWord(FirewallState::Off), "off");
    EXPECT_EQ(firewallWord(FirewallState::Starting), "starting");
    EXPECT_EQ(firewallWord(FirewallState::Unknown), "unknown");
}
