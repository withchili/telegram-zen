// Unofficial Telegram Zen. See LEGAL.
#include "core/zen_local.h"

#include "core/application.h"
#include "data/data_peer.h"
#include "data/data_session.h"
#include "lang/lang_keys.h"
#include "main/main_session.h"
#include "ui/boxes/confirm_box.h"
#include "ui/layers/generic_box.h"
#include "ui/widgets/buttons.h"
#include "ui/widgets/checkbox.h"
#include "ui/widgets/labels.h"
#include "window/window_session_controller.h"
#include "styles/style_layers.h"

#include <QtCore/QDateTime>

namespace Zen {
namespace {

using Controller = not_null<Window::SessionController*>;
using Panel = not_null<Ui::GenericBox*>;

QString Time(int64 value) {
	return QDateTime::fromSecsSinceEpoch(value).toString(u"yyyy-MM-dd HH:mm:ss"_q);
}

void Label(Panel box, const QString &text) {
	box->addRow(object_ptr<Ui::FlatLabel>(box, text, st::boxLabel));
}

void Button(Panel box, QString text, Fn<void()> callback) {
	box->addRow(object_ptr<Ui::SettingsButton>(
		box,
		rpl::single(std::move(text))))->setClickedCallback(std::move(callback));
}

void Protect(Panel box) {
	Core::App().passcodeLockChanges() | rpl::on_next([=](bool locked) {
		if (locked) {
			box->closeBox();
		}
	}, box->lifetime());
}

} // namespace

QString Text(QString english, QString russian) {
	return Lang::Id().startsWith(u"ru"_q) ? russian : english;
}

void Local::settings(Controller controller) {
	if (_closed || Core::App().passcodeLocked()) {
		return;
	}
	controller->show(Box([=](Panel box) {
		Protect(box);
		box->setTitle(rpl::single(u"Zen"_q));
		box->addButton(tr::lng_cancel(), [=] { box->closeBox(); });
		const auto wipe = [=] {
			controller->show(Ui::MakeConfirmBox({
				.text = Text(u"Delete this account’s local archive?"_q,
					u"Удалить весь локальный архив этого аккаунта?"_q),
				.confirmed = crl::guard(_session, [=](Fn<void()> close) {
					clear();
					save();
					close();
				}),
			}));
		};
		if (_failed) {
			Label(box, Text(u"Archive unavailable. Check storage and restart Zen."_q,
				u"Архив недоступен. Проверьте диск и перезапустите Zen."_q));
			return;
		}
		Label(box, Text(
			u"Only ordinary text received on this Mac is stored. Copies can remain here after the sender deletes a message. Retention starts when each version is received."_q,
			u"На этом Mac сохраняется только полученный обычный текст. Копии могут остаться после удаления сообщения отправителем. Срок отсчитывается с получения каждой версии."_q));
		const auto check = [=](QString title, bool value) {
			return box->addRow(object_ptr<Ui::Checkbox>(box, title, value));
		};
		const auto deletions = check(Text(u"Save deleted text"_q,
			u"Сохранять удалённый текст"_q), _archive.deletions);
		const auto edits = check(Text(u"Save edit history"_q,
			u"Сохранять историю изменений"_q), _archive.edits);
		const auto days = box->lifetime().make_state<int>(_archive.days);
		const auto duration = [=] {
			return Text(u"Retention in days"_q, u"Срок хранения в днях"_q)
				+ u" · "_q + QString::number(*days);
		};
		const auto label = box->addRow(object_ptr<Ui::FlatLabel>(box, duration(), st::boxLabel));
		Button(box, u"7  →  30  →  90"_q, [=] {
			*days = (*days == 7) ? 30 : (*days == 30) ? 90 : 7;
			label->setText(duration());
		});
		if (!_archive.rows.empty()) {
			Button(box, Text(u"Clear account archive"_q, u"Очистить архив аккаунта"_q), wipe);
		}
		box->addButton(tr::lng_settings_save(), [=] {
			const auto offer = (_archive.deletions && !deletions->checked())
				|| (_archive.edits && !edits->checked());
			_archive.deletions = deletions->checked();
			_archive.edits = edits->checked();
			_archive.days = *days;
			_archive.expire(QDateTime::currentSecsSinceEpoch());
			if (!save()) {
				controller->showToast(Text(u"Could not save Zen settings"_q,
					u"Не удалось сохранить настройки Zen"_q));
				return;
			}
			const auto ask = offer && !_archive.rows.empty();
			box->closeBox();
			if (ask) {
				wipe();
			}
		});
	}));
}

void Local::show(Controller controller, Key key) {
	expire();
	if (!available(key)) {
		return;
	}
	controller->show(Box([=](Panel box) {
		Protect(box);
		box->setTitle(rpl::single(key.id
			? Text(u"Edit history"_q, u"История изменений"_q)
			: Text(u"Deleted messages"_q, u"Удалённые сообщения"_q)));
		box->addButton(tr::lng_box_ok(), [=] { box->closeBox(); });
		const auto erase = [=](int64 id) {
			controller->show(Ui::MakeConfirmBox({
				.text = id
					? Text(u"Delete this local copy and its versions?"_q,
						u"Удалить локальную копию и её версии?"_q)
					: Text(u"Clear all local copies and versions in this chat, including topics?"_q,
						u"Очистить копии и версии всего чата, включая темы?"_q),
				.confirmed = crl::guard(box, [=](Fn<void()> close) {
					clear(key.peer, id);
					save();
					close();
					box->closeBox();
				}),
			}), Ui::LayerOption::KeepOther);
		};
		Button(box, Text(u"Clear chat archive"_q, u"Очистить архив чата"_q),
			[=] { erase(0); });
		for (const auto &[k, row] : _archive.rows) {
			if (key.peer != k.peer || (key.topic && key.topic != k.topic)
				|| (key.id ? k != key : !row.deleted)) {
				continue;
			}
			const auto author = _session->data().peerLoaded(PeerId(row.author));
			Label(box, (author ? author->name() : QString::number(row.author))
				+ u" · "_q + Time(row.sent));
			if (row.deleted) {
				Label(box, Text(u"Deleted · detected "_q, u"Удалено · обнаружено "_q)
					+ Time(row.deleted));
			}
			for (const auto &v : row.versions) {
				if (!key.id && &v != &row.versions.back()) {
					continue;
				}
				if (v.gap) {
					Label(box, Text(u"Earlier changes may be missing"_q,
						u"Возможен пропуск предыдущих изменений"_q));
				}
				Label(box, Time(v.edited ? v.edited : row.sent) + '\n'
					+ QString::fromStdString(v.text));
			}
			if (!key.id && row.versions.size() > 1) {
				Button(box, Text(u"Edit history"_q, u"История изменений"_q),
					[=, copy = k] { show(controller, copy); });
			}
			Button(box, Text(u"Remove local copy"_q, u"Удалить локальную копию"_q),
				[=, id = k.id] { erase(id); });
		}
	}));
}

} // namespace Zen
