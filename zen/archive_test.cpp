#include "Telegram/SourceFiles/core/zen_archive.h"
#include <cassert>

using namespace Zen;

int main() {
	auto a = Archive();
	auto b = Archive();
	const auto chat = Key{ 1, 100 };
	const auto other = Key{ 2, 100 };
	const auto topic = Key{ 2, 100, 8 };
	const auto first = Version{ 1, 0, "A" };
	const auto second = Version{ 2, 2, "B" };
	const auto last = Version{ 3, 3, "A" };
	assert(a.days == 30 && !a.edits && !a.deletions);
	assert(!a.observe(chat, 4, 1, first));
	a.edits = a.deletions = true;
	for (const auto key : { chat, other, topic }) {
		assert(a.observe(key, 4, 1, first));
		assert(!a.observe(key, 4, 1, first));
		assert(a.observe(key, 4, 1, second));
		assert(a.observe(key, 4, 1, last));
		assert(!a.observe(key, 4, 1, second));
		assert(a.rows.at(key).versions.size() == 3);
	}
	assert(b.rows.empty());
	assert(a.removed(1, 100, 5));
	assert(!a.removed(1, 100, 6));
	assert(!a.observe(chat, 4, 1, last));
	assert(a.rows.at(chat).deleted == 5 && !a.rows.at(other).deleted);
	assert(a.clear(2, 100) && a.rows.size() == 1);
	assert(!a.clear(1, 100, 2, 5));
	for (int days : { 7, 30, 90 }) {
		auto copy = a;
		copy.days = days;
		assert(copy.expire(days * 86400 + 2));
		assert(copy.rows.at(chat).versions.size() == 1);
		assert(copy.rows.at(chat).versions.front().gap);
		assert(copy.expire(days * 86400 + 3) && copy.rows.empty());
	}
	b.edits = true;
	b.observe(chat, 4, 1, first);
	b.observe(chat, 4, 1, second);
	b.removed(1, 100, 4);
	assert(b.rows.empty());
	b.deletions = true;
	b.edits = false;
	b.observe(chat, 4, 1, first);
	b.observe(chat, 4, 1, second);
	b.removed(1, 100, 4);
	assert(b.rows.at(chat).versions.size() == 1);
	assert(b.rows.at(chat).versions.front().text == "B");
	assert(b.clear() && b.rows.empty());
	b.edits = true;
	b.observe(chat, 4, 1, first);
	b.observe(chat, 4, 1, second);
	b.deletions = false;
	b.observe(chat, 4, 1, second);
	assert(b.rows.at(chat).versions.size() == 2);
	b.removed(1, 100, 4);
	assert(b.rows.empty());
	b.observe(chat, 4, 1, last);
	assert(b.rows.at(chat).versions.front().gap);
	b.deletions = true;
	b.removed(1, 100, 7);
	assert(b.rows.empty());
}
