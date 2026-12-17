#include "Telegram/SourceFiles/core/zen.h"

struct Peer {
	bool channel = false;
	bool group = false;
	bool broadcast = false;
	constexpr bool isChannel() const { return channel; }
	constexpr bool isMegagroup() const { return group; }
	constexpr bool isBroadcast() const { return broadcast; }
};

constexpr Peer bot, group{true, true}, feed{true, false, true}, unknown{true};
constexpr const Peer *none = nullptr;
static_assert(Zen::AllowsChat(&bot));
static_assert(Zen::AllowsChat(&group));
static_assert(!Zen::AllowsChat(&feed));
static_assert(!Zen::AllowsChat(&unknown));
static_assert(!Zen::AllowsChat(none));
static_assert(!Zen::AllowsInvite(true, false, true));
static_assert(!Zen::AllowsInvite(true, false, false));
static_assert(Zen::AllowsInvite(true, true, false));
static_assert(Zen::AllowsInvite(false, false, false));
static_assert(Zen::AllowsSearch(&group, &group));
static_assert(!Zen::AllowsSearch(&group, &bot));
static_assert(!Zen::AllowsSearch(&group, none));
static_assert(!Zen::AllowsSearch(none, none));
static_assert(!Zen::AllowsSearch(&feed, &feed));
static_assert(!Zen::Available(Zen::Feature::GlobalSearch));
static_assert(!Zen::Available(Zen::Feature::MiniApps));
static_assert(!Zen::Available(Zen::Feature::Stories));
static_assert(!Zen::Available(Zen::Feature::ProfileHistory));
static_assert(!Zen::Available(Zen::Feature::SettingsSearch));
static_assert(Zen::TelegramHost("t.me"));
static_assert(Zen::TelegramHost("name.t.me."));
static_assert(Zen::TelegramHost("telegram.me"));
static_assert(!Zen::TelegramHost("example.org"));
static_assert(!Zen::TelegramHost("nottelegram.me"));
static_assert(!Zen::TelegramHost("t.me.example.org"));
int main() {}
