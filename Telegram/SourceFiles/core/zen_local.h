// Unofficial Telegram Zen. See LEGAL.
#pragma once

#include "core/zen_archive.h"
#include "core/zen_ghost.h"
#include "base/timer.h"
#include <rpl/event_stream.h>
#include "mtproto/mtproto_auth_key.h"

class HistoryItem;
class PeerData;
namespace Main { class Session; }
namespace Window { class SessionController; }

namespace Zen {

[[nodiscard]] QString Text(QString english, QString russian);

class Local final {
public:
	explicit Local(not_null<Main::Session*> session);
	~Local();
#ifdef ZEN_EXPERIMENTAL_GHOST
	Ghost ghost;
	bool holdRead(Ghost::Scope scope, int64 id);
	void confirmed(Ghost::Scope scope, int64 id);
	void confirmRead(not_null<Window::SessionController*> controller, Key key);
#endif

	void observe(not_null<HistoryItem*> item, bool gap = false);
	void unloadedEdit(uint64 peer, int64 id, int64 edited, const QString &text);
	void removed(uint64 peer, int64 id);
	void removedPrivate(int64 id);
	void clear(uint64 peer = 0, int64 id = 0,
		int64 from = 0, int64 till = INT64_MAX);
	void logout();
	void settings(not_null<Window::SessionController*> controller);
	void show(not_null<Window::SessionController*> controller, Key key);
	[[nodiscard]] bool available(Key key) const;
	[[nodiscard]] static Key key(not_null<const HistoryItem*> item);

private:
	bool load();
	bool save();
	void dirty();
	void expire();

	const not_null<Main::Session*> _session;
	const QString _path;
	MTP::AuthKeyPtr _key;
	Archive _archive;
	QByteArray _extension;
	base::Timer _flush;
	base::Timer _expiry;
	bool _failed = false;
	bool _closed = false;
	rpl::event_stream<> _invalidated;
};

} // namespace Zen
