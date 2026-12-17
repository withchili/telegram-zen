"""Static integration checks independent of Telegram credentials."""
from pathlib import Path
import plistlib
import subprocess
import tempfile

root = Path(__file__).resolve().parents[1]
src = root / 'Telegram/SourceFiles'
with tempfile.TemporaryDirectory() as tmp:
    exe = Path(tmp) / 'rules'
    subprocess.run(['c++', '-std=c++20', '-I', root, root / 'zen/test.cpp',
                    '-o', exe], check=True)
    subprocess.run([exe], check=True)

plist = plistlib.loads((root / 'Telegram/Telegram.plist').read_bytes())
assert 'CFBundleURLTypes' not in plist
assert 'io.withchili.telegramzen' in (root / 'Telegram/CMakeLists.txt').read_text()
assert 'RegisterUrlScheme(base::' not in (src / 'core/application.cpp').read_text()
for filename, patterns in {
    'history/history.cpp': ['History::shouldBeInChatList() const {\n\tif (!Zen::AllowsChat'],
    'window/notifications_manager.cpp': ['!Zen::AllowsChat(item->history()->peer)'],
    'window/window_session_controller.cpp': ['!Zen::AllowsChat(history->peer)', 'Zen::AllowsSearch'],
    'api/api_chat_invite.cpp': ['Zen::AllowsInvite'],
    'dialogs/dialogs_widget.cpp': ['Zen::AllowsSearch(searchInPeer()', '_search->hide()'],
    'media/view/media_view_overlay_widget.cpp': ['Zen::Feature::ProfileHistory'],
    'inline_bots/bot_attach_web_view.cpp': ['Zen::Feature::MiniApps'],
}.items():
    for pattern in patterns:
        assert pattern in (src / filename).read_text(), (filename, pattern)
for filename, patterns in {
    'dialogs/dialogs_widget.cpp': ['MTPmessages_SearchGlobal(', 'MTPchannels_SearchPosts('],
    'settings/sections/settings_advanced.cpp': ['advanced/auto_download_channels'],
    'settings/sections/settings_notifications.cpp': ['notifications/channels'],
    'settings/sections/settings_privacy_security.cpp': ['privacy/gifts', 'privacy/birthday'],
    'info/info_wrap_widget.cpp': ['Settings::Search::Id'],
}.items():
    for pattern in patterns:
        assert pattern not in (src / filename).read_text(), (filename, pattern)
print('Zen rules and static integration checks passed')

with tempfile.TemporaryDirectory() as tmp:
    for source, options in [
        ('archive_test.cpp', []),
        ('ghost_test.cpp', []),
        ('ghost_test.cpp', ['-DZEN_EXPERIMENTAL_GHOST']),
    ]:
        exe = Path(tmp) / 'test'
        subprocess.run(['c++', '-std=c++20', '-Wall', '-Wextra', '-Werror',
                        *options, '-I', root, root / 'zen' / source, '-o', exe], check=True)
        subprocess.run([exe], check=True)
        print(source, options, 'OK')

assert '1.4" OFF)' in (root / 'CMakeLists.txt').read_text()
for filename, patterns in {
    'data/data_session.cpp': ['zen().observe', 'zen().removedPrivate', 'zen().removed('],
    'data/data_peer.cpp': ['zen().clear(id.value)'],
    'data/data_histories.cpp': ['zen().holdRead', 'zen().clear'],
    'data/data_replies_list.cpp': ['zen().holdRead'],
    'main/main_session.cpp': ['_zen->logout()'],
    'core/zen_local.cpp': ['PrepareEncrypted', 'DecryptLocal', 'QSaveFile',
                           'passcodeLocked()', 'messagesTTL()', 'forbidsSaving()'],
    'api/api_updates.cpp': ['Zen::Signal::Online'],
    'api/api_send_progress.cpp': ['Zen::Signal::Recording', 'Zen::Signal::Uploading',
                                  'Zen::Signal::Typing'],
    'apiwrap.cpp': ['Zen::Signal::Voice', 'Zen::Signal::Video'],
}.items():
    for pattern in patterns:
        assert pattern in (src / filename).read_text(), (filename, pattern)
print('Archive and experimental wiring checks passed')

# Exercise the actual preprocessor guards without the unavailable Qt SDK.
for filename, token in {
    'core/zen_boxes.cpp': 'Ghost Mode',
    'core/zen_ghost.h': 'struct Ghost',
    'window/window_peer_menu.cpp': 'Mark as read on server',
    'api/api_send_progress.cpp': 'Zen::Signal::Uploading',
    'api/api_updates.cpp': 'Zen::Signal::Online',
    'apiwrap.cpp': 'HoldContents',
    'data/data_histories.cpp': 'holdRead',
    'data/data_replies_list.cpp': 'holdRead',
    'window/main_window.cpp': ' · Ghost',
}.items():
    source = '\n'.join(line for line in (src / filename).read_text().splitlines()
                       if not line.startswith(('#include', '#pragma once')))
    for enabled in (False, True):
        flags = ['-DZEN_EXPERIMENTAL_GHOST'] if enabled else []
        result = subprocess.run(['c++', '-E', '-P', '-x', 'c++', *flags, '-'],
                                input=source, text=True, capture_output=True, check=True)
        assert (token in result.stdout) == enabled, (filename, enabled)
print('Experimental UI and network guards passed')
