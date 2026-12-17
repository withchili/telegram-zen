// Unofficial Telegram Zen. See LEGAL.
#include "core/zen_local.h"

#include "base/random.h"
#include "core/application.h"
#include "core/zen.h"
#include "data/data_peer.h"
#include "data/data_session.h"
#include "history/history.h"
#include "history/history_item.h"
#include "history/history_item_components.h"
#include "main/main_session.h"
#include "mainwidget.h"
#include "dialogs/dialogs_key.h"
#include "data/data_forum_topic.h"
#include "ui/rp_widget.h"
#include "storage/details/storage_file_utilities.h"
#include "storage/serialize_common.h"
#include "window/window_session_controller.h"

#include <QtCore/QDateTime>
#include <QtCore/QSaveFile>
#include <QtCore/QTimer>
#include <QtWidgets/QLabel>

namespace Zen {
namespace {

using namespace Storage::details;
constexpr auto kLimit = 64 * 1024 * 1024;

} // namespace

Local::Local(not_null<Main::Session*> session)
: _session(session)
, _path(session->local().basePath() + u"zen.local"_q)
, _flush([=] { save(); })
, _expiry([=] { expire(); }) {
	_failed = !load();
	_expiry.callEach(60000);
	expire();
}

Local::~Local() {
	if (_flush.isActive()) {
		save();
	}
}

bool Local::load() {
	QFile file(_path);
	if (!file.exists()) {
		return true;
	}
	const auto root = _session->local().peekLegacyLocalKey();
	if (!root || !file.open(QIODevice::ReadOnly) || file.size() > kLimit) {
		return false;
	}
	auto envelope = EncryptedDescriptor();
	if (!DecryptLocal(envelope, file.readAll(), root)) {
		return false;
	}
	auto version = quint32();
	auto owner = quint64();
	envelope.stream >> version >> owner;
	if (version != 1 || owner != _session->userId().bare) {
		return false;
	}
	auto raw = Serialize::read<MTP::AuthKey::Data>(envelope.stream);
	auto encrypted = QByteArray();
	envelope.stream >> encrypted;
	if (!envelope.stream.atEnd()) {
		envelope.stream >> _extension;
	}
#ifdef ZEN_EXPERIMENTAL_GHOST
	if (!_extension.isEmpty()) {
		auto state = QDataStream(_extension);
		state.setVersion(QDataStream::Qt_5_1);
		state >> ghost.enabled >> ghost.mask;
		while (!state.atEnd()) {
			auto scope = Ghost::Scope();
			auto id = int64();
			state >> scope.first >> scope.second >> id;
			if (!scope.first || id <= 0 || state.status() != QDataStream::Ok) {
				return false;
			}
			ghost.positions.emplace(scope, id);
		}
		if (state.status() != QDataStream::Ok) {
			return false;
		}
	}
#endif
	if (envelope.stream.status() != QDataStream::Ok || !envelope.stream.atEnd()) {
		return false;
	}
	_key = std::make_shared<MTP::AuthKey>(raw);
	auto payload = EncryptedDescriptor();
	if (!DecryptLocal(payload, encrypted, _key)) {
		return false;
	}
	auto &in = payload.stream;
	auto archive = Archive();
	in >> archive.deletions >> archive.edits >> archive.days;
	if (archive.days != 7 && archive.days != 30 && archive.days != 90) {
		return false;
	}
	while (!in.atEnd()) {
		auto key = Key();
		auto row = Record();
		auto count = quint32();
		in >> key.peer >> key.id >> key.topic
			>> row.author >> row.sent >> row.deleted >> row.eligible >> count;
		if (!count || count > 100000 || !key.peer || key.id <= 0) {
			return false;
		}
		for (auto j = quint32(); j != count; ++j) {
			auto v = Version();
			auto text = QByteArray();
			in >> v.received >> v.edited >> v.gap >> text;
			if (in.status() != QDataStream::Ok || text.isEmpty()) {
				return false;
			}
			v.text = text.toStdString();
			row.versions.push_back(std::move(v));
		}
		if (!archive.rows.emplace(key, std::move(row)).second) {
			return false;
		}
	}
	if (in.status() != QDataStream::Ok) {
		return false;
	}
	_archive = std::move(archive);
	return true;
}

bool Local::save() {
	_flush.cancel();
	if (_closed || _failed) {
		return false;
	}
	if (!_key) {
		auto bytes = MTP::AuthKey::Data();
		base::RandomFill(bytes.data(), bytes.size());
		_key = std::make_shared<MTP::AuthKey>(bytes);
	}
	auto payload = EncryptedDescriptor(256);
	auto &out = payload.stream;
	out << _archive.deletions << _archive.edits << _archive.days;
	for (const auto &[key, row] : _archive.rows) {
		out << key.peer << key.id << key.topic << row.author
			<< row.sent << row.deleted << row.eligible << quint32(row.versions.size());
		for (const auto &v : row.versions) {
			out << v.received << v.edited << v.gap << QByteArray::fromStdString(v.text);
		}
	}
	auto envelope = EncryptedDescriptor(512);
	envelope.stream << quint32(1) << quint64(_session->userId().bare);
	_key->write(envelope.stream);
	envelope.stream << PrepareEncrypted(payload, _key);
#ifdef ZEN_EXPERIMENTAL_GHOST
	{
		auto state = QDataStream(&_extension, QIODevice::WriteOnly | QIODevice::Truncate);
		state.setVersion(QDataStream::Qt_5_1);
		state << ghost.enabled << ghost.mask;
		for (const auto &[scope, id] : ghost.positions) {
			state << scope.first << scope.second << id;
		}
	}
#endif
	envelope.stream << _extension;
	const auto root = _session->local().peekLegacyLocalKey();
	auto file = QSaveFile(_path);
	if (root && out.status() == QDataStream::Ok
		&& envelope.stream.status() == QDataStream::Ok
		&& envelope.data.size() < kLimit - 32
		&& file.open(QIODevice::WriteOnly)) {
		const auto data = PrepareEncrypted(envelope, root);
		if (file.write(data) == data.size() && file.commit()) {
			return true;
		}
	}
	_failed = true;
	return false;
}

#ifdef ZEN_EXPERIMENTAL_GHOST
bool Local::holdRead(Ghost::Scope scope, int64 id) {
	const auto was = ghost.local(scope);
	const auto held = ghost.read(scope, id);
	if (was != ghost.local(scope)) {
		dirty();
	}
	return held;
}

void Local::confirmed(Ghost::Scope scope, int64 id) {
	const auto was = ghost.local(scope);
	ghost.confirmed(scope, id);
	if (was != ghost.local(scope)) {
		dirty();
	}
}
#endif

void Local::dirty() {
	if (!_closed && !_failed && !_flush.isActive()) {
		_flush.callOnce(750);
	}
}

void Local::expire() {
	if (_archive.expire(QDateTime::currentSecsSinceEpoch())) {
		_invalidated.fire({});
		save();
	}
}

void Local::logout() {
	_invalidated.fire({});
	_closed = true;
	_flush.cancel();
	_expiry.cancel();
	_archive = {};
	_key.reset();
	QFile::remove(_path);
}

Key Local::key(not_null<const HistoryItem*> item) {
	return { item->history()->peer->id.value, item->id.bare, item->topicRootId().bare };
}

void Local::observe(not_null<HistoryItem*> item, bool gap) {
	if (_closed || _failed || !IsServerMsgId(item->id)
		|| (!_archive.deletions && !_archive.edits && _archive.rows.empty())) {
		return;
	}
	const auto peer = item->history()->peer;
	const auto k = key(item);
	if (!AllowsChat(peer) || peer->messagesTTL() || !peer->allowsForwarding()) {
		clear(k.peer);
		return;
	}
	if (!item->isRegular() || item->isService() || item->media()
		|| item->isEphemeral() || item->isFakeHistoryItem() || item->isSponsored()
		|| item->ttlDestroyAt() || item->forbidsSaving()
		|| item->originalText().text.isEmpty()) {
		clear(k.peer, k.id);
		return;
	}
	const auto edit = item->Get<HistoryMessageEdited>();
	if (_archive.observe(k, item->author()->id.value, item->date(), {
		QDateTime::currentSecsSinceEpoch(),
		edit ? edit->date : 0,
		item->originalText().text.toStdString(),
		gap,
	})) {
		dirty();
	}
}

void Local::unloadedEdit(uint64 peer, int64 id, int64 edited, const QString &text) {
	if (_closed || _failed || _archive.rows.empty()) {
		return;
	}
	const auto i = _archive.rows.lower_bound({ peer, id });
	if (i == _archive.rows.end() || i->first.peer != peer || i->first.id != id
		|| i->second.deleted) {
		return;
	}
	const auto chat = _session->data().peerLoaded(PeerId(peer));
	if (!AllowsChat(chat) || chat->messagesTTL() || !chat->allowsForwarding()
		|| text.isEmpty()) {
		clear(peer, id);
		return;
	}
	if (_archive.observe(i->first, i->second.author, i->second.sent, {
		QDateTime::currentSecsSinceEpoch(), edited, text.toStdString(), true,
	})) {
		dirty();
	}
}

void Local::removed(uint64 peer, int64 id) {
	if (!_failed && _archive.removed(peer, id, QDateTime::currentSecsSinceEpoch())) {
		dirty();
		const auto i = _archive.rows.lower_bound({ peer, id });
		if (i == _archive.rows.end() || i->first.peer != peer || i->first.id != id
			|| !available({ peer, 0, i->first.topic })) {
			return;
		}
		for (const auto controller : _session->windows()) {
			const auto chat = controller->activeChatCurrent();
			if (!chat.peer() || chat.peer()->id.value != peer
				|| (chat.topic() && chat.topic()->rootId().bare != i->first.topic)) {
				continue;
			}
			const auto parent = controller->content();
			if (!parent->isVisible() || !parent->isActiveWindow()) {
				continue;
			}
			const auto banner = Ui::CreateChild<Ui::RpWidget>(parent);
			const auto label = new QLabel(banner);
			label->setTextFormat(Qt::PlainText);
			label->setAutoFillBackground(true);
			label->setFrameStyle(QFrame::StyledPanel);
			label->setMargin(12);
			label->setWordWrap(true);
			label->setText(Text(u"Deleted · local copy"_q, u"Удалено · локальная копия"_q)
				+ '\n' + QString::fromStdString(i->second.versions.back().text));
			label->setFixedWidth(std::min(400, parent->width()));
			label->adjustSize();
			banner->resize(label->size());
			banner->move(parent->width() - banner->width(), 64);
			banner->show();
			const auto hide = [=] {
				banner->hide();
				banner->deleteLater();
			};
			controller->activeChatChanges() | rpl::on_next(hide, banner->lifetime());
			_invalidated.events() | rpl::on_next(hide, banner->lifetime());
			Core::App().passcodeLockChanges() | rpl::on_next(hide, banner->lifetime());
			QTimer::singleShot(8000, banner, hide);
		}
	}
}

void Local::removedPrivate(int64 id) {
	auto match = uint64();
	for (const auto &[k, row] : _archive.rows) {
		if (k.id == id && !peerIsChannel(PeerId(k.peer))) {
			if (match && match != k.peer) {
				return;
			}
			match = k.peer;
		}
	}
	if (match) {
		removed(match, id);
	}
}

void Local::clear(uint64 peer, int64 id, int64 from, int64 till) {
	if (_archive.clear(peer, id, from, till)) {
		_invalidated.fire({});
		dirty();
	}
}

bool Local::available(Key key) const {
	if (_closed || _failed || Core::App().passcodeLocked()) {
		return false;
	}
	const auto peer = _session->data().peerLoaded(PeerId(key.peer));
	if (!AllowsChat(peer) || peer->messagesTTL() || !peer->allowsForwarding()) {
		return false;
	}
	if (key.id) {
		const auto i = _archive.rows.find(key);
		return i != _archive.rows.end() && i->second.versions.size() > 1;
	}
	for (const auto &[k, row] : _archive.rows) {
		if (k.peer == key.peer && row.deleted && (!key.topic || key.topic == k.topic)) {
			return true;
		}
	}
	return false;
}

} // namespace Zen
