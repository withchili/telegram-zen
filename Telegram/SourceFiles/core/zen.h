// Unofficial Telegram Zen. See LEGAL.
#pragma once

#include <string_view>

namespace Zen {

template <typename Peer>
[[nodiscard]] constexpr bool AllowsChat(const Peer &peer) {
	return peer && (!peer->isChannel()
		|| (peer->isMegagroup() && !peer->isBroadcast()));
}

template <typename Peer>
[[nodiscard]] constexpr bool AllowsSearch(Peer target, Peer active) {
	return target == active && AllowsChat(target);
}

[[nodiscard]] constexpr bool AllowsInvite(
		bool channel,
		bool megagroup,
		bool broadcast) {
	return !broadcast && (!channel || megagroup);
}

[[nodiscard]] constexpr bool TelegramHost(std::string_view host) {
	while (host.ends_with('.')) {
		host.remove_suffix(1);
	}
	for (const auto domain : { "t.me", "telegram.me", "telegram.dog" }) {
		const auto suffix = std::string_view(domain);
		if (host == suffix || (host.ends_with(suffix)
			&& host[host.size() - suffix.size() - 1] == '.')) {
			return true;
		}
	}
	return false;
}

enum class Feature {
	Stories,
	MiniApps,
	GlobalSearch,
	ProfileHistory,
	SettingsSearch,
};

[[nodiscard]] constexpr bool Available(Feature) {
	return false;
}

} // namespace Zen
