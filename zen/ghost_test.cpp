#include "Telegram/SourceFiles/core/zen_ghost.h"

#include <cassert>
#include <vector>

#ifdef ZEN_EXPERIMENTAL_GHOST
using namespace Zen;

struct Transport {
	std::vector<Signal> sent;

	void activity(const Ghost &ghost, Signal s) {
		if (!ghost.blocks(s)) sent.push_back(s);
	}
	void read(Ghost &ghost, Ghost::Scope chat, int64_t till) {
		if (!ghost.read(chat, till)) sent.push_back(Signal::Messages);
	}
	void manual(Ghost &ghost, Ghost::Scope chat, int64_t till, bool accepted) {
		if (!accepted) return;
		sent.push_back(Signal::Messages);
		ghost.confirmed(chat, till);
	}
};
#endif

int main() {
#ifdef ZEN_EXPERIMENTAL_GHOST
	const auto all = { Signal::Messages, Signal::Voice, Signal::Video,
		Signal::Online, Signal::Typing, Signal::Recording, Signal::Uploading };
	auto a = Ghost();
	auto b = Ghost();
	auto net = Transport();
	for (const auto option : all) {
		a.mask = uint32_t(option);
		a.enabled = false;
		net.activity(a, option);
		assert(net.sent.size() == 1);
		net.sent.clear();
		a.enabled = true;
		for (const auto s : all) net.activity(a, s);
		assert(net.sent.size() == all.size() - 1);
		assert(std::find(net.sent.begin(), net.sent.end(), option) == net.sent.end());
		net.sent.clear();
	}
	const auto chat = Ghost::Scope{ 123, 0 };
	const auto topic = Ghost::Scope{ 123, 7 };
	a.mask = uint32_t(Signal::Messages);
	net.read(a, chat, 80);
	net.read(a, chat, 79);
	net.read(a, topic, 91);
	assert(a.local(chat) == 80 && a.local(topic) == 91);
	a.enabled = false;
	assert(a.selected(Signal::Messages));
	net.read(a, chat, 80);
	assert(net.sent.empty());
	net.read(b, chat, 80);
	assert(net.sent.size() == 1 && !b.local(chat));
	net.sent.clear();
	net.manual(a, chat, 80, false);
	assert(net.sent.empty());
	net.read(a, chat, 85);
	net.manual(a, chat, 80, true);
	assert(a.local(chat) == 85);
	net.manual(a, chat, 85, true);
	assert(net.sent.size() == 2 && !a.local(chat) && a.local(topic) == 91);
	net.read(a, chat, 86);
	assert(net.sent.size() == 3);
#endif
}
