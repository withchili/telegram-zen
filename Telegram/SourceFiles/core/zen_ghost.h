// Unofficial Telegram Zen. Experimental builds only. See LEGAL.
#pragma once

#ifdef ZEN_EXPERIMENTAL_GHOST

#include <algorithm>
#include <cstdint>
#include <map>

namespace Zen {

enum class Signal : uint32_t {
	Messages = 1,
	Voice = 2,
	Video = 4,
	Online = 8,
	Typing = 16,
	Recording = 32,
	Uploading = 64,
};

struct Ghost {
	using Scope = std::pair<uint64_t, int64_t>;
	bool enabled = false;
	uint32_t mask = 0;
	std::map<Scope, int64_t> positions;

	[[nodiscard]] bool selected(Signal s) const {
		return (mask & uint32_t(s)) != 0;
	}
	[[nodiscard]] bool blocks(Signal s) const {
		return enabled && selected(s);
	}
	[[nodiscard]] int64_t local(Scope scope) const {
		const auto i = positions.find(scope);
		return i == positions.end() ? 0 : i->second;
	}
	[[nodiscard]] bool holds(Scope scope) const {
		return blocks(Signal::Messages) || local(scope) > 0;
	}
	bool read(Scope scope, int64_t id) {
		if (!holds(scope)) {
			return false;
		}
		if (id > local(scope)) {
			positions[scope] = id;
		}
		return true;
	}
	void confirmed(Scope scope, int64_t id) {
		if (local(scope) <= id) {
			positions.erase(scope);
		}
	}
};

} // namespace Zen

#endif
