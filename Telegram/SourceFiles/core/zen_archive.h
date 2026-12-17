// Unofficial Telegram Zen. See LEGAL.
#pragma once

#include <algorithm>
#include <compare>
#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace Zen {

struct Key {
	uint64_t peer = 0;
	int64_t id = 0;
	int64_t topic = 0;
	auto operator<=>(const Key &) const = default;
};

struct Version {
	int64_t received = 0;
	int64_t edited = 0;
	std::string text;
	bool gap = false;
};

struct Record {
	uint64_t author = 0;
	int64_t sent = 0;
	int64_t deleted = 0;
	bool eligible = false;
	std::vector<Version> versions;
};

struct Archive {
	bool deletions = false;
	bool edits = false;
	int days = 30;
	std::map<Key, Record> rows;

	bool observe(Key key, uint64_t author, int64_t sent, Version value) {
		if (!deletions && !edits) {
			return false;
		}
		auto &row = rows[key];
		if (row.deleted) {
			return false;
		}
		auto &list = row.versions;
		if (list.empty()) {
			row.author = author;
			row.sent = sent;
			value.gap = value.edited != 0;
		} else {
			const auto &last = list.back();
			if (last.edited > value.edited) {
				return false;
			}
			if (last.text == value.text) {
				if (last.edited == value.edited && row.eligible == deletions) {
					return false;
				}
				row.eligible = deletions;
				list.back().edited = value.edited;
				return true;
			}
			if (!edits) {
				list.clear();
			}
		}
		row.eligible = deletions;
		list.push_back(std::move(value));
		return true;
	}

	bool removed(uint64_t peer, int64_t id, int64_t when) {
		auto changed = false;
		for (auto i = rows.lower_bound({peer, id}); i != rows.end()
				&& i->first.peer == peer && i->first.id == id;) {
			auto &row = i->second;
			if (row.deleted) {
				++i;
				continue;
			}
			changed = true;
			if (!deletions || !row.eligible) {
				i = rows.erase(i);
			} else {
				if (!edits) {
					row.versions.erase(row.versions.begin(), row.versions.end() - 1);
				}
				row.deleted = when;
				++i;
			}
		}
		return changed;
	}

	bool clear(uint64_t peer = 0, int64_t id = 0,
			int64_t from = 0, int64_t till = INT64_MAX) {
		auto changed = false;
		for (auto i = rows.lower_bound({peer, id}); i != rows.end()
				&& (!peer || i->first.peer == peer) && (!id || i->first.id == id);) {
			if (i->second.sent >= from && i->second.sent <= till) {
				i = rows.erase(i);
				changed = true;
			} else {
				++i;
			}
		}
		return changed;
	}

	bool expire(int64_t now) {
		const auto cutoff = now - days * 86400LL;
		auto changed = false;
		for (auto i = rows.begin(); i != rows.end();) {
			auto &list = i->second.versions;
			if (std::erase_if(list, [&](const Version &v) {
				return v.received <= cutoff;
			})) {
				changed = true;
				if (list.empty()) {
					i = rows.erase(i);
					continue;
				}
				list.front().gap = true;
			}
			++i;
		}
		return changed;
	}
};

} // namespace Zen
