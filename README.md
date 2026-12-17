# Unofficial Telegram Zen для macOS arm64

Экспериментальный клиент для переписки на базе Telegram API. База [v7.5.3](https://github.com/telegramdesktop/tdesktop/releases/tag/v7.5.3), `2ace1e894515be4cf8c9e9c69347346404effe42`. [Результаты и открытые проверки](zen/ACCEPTANCE.md). Сборка приложения не подтверждена. Ниже после раздела Zen сохранена документация оригинала. Ссылки на официальные загрузки ведут к другому приложению.

## Локальные функции Zen

В ветке второго этапа откройте **Настройки → Zen**. Сохранение удалённого текста и версий выключено по умолчанию. После включения текст может оставаться на Mac и после удаления собеседником. Хранение по умолчанию составляет 30 дней. В этом же разделе можно очистить архив аккаунта.

**Ghost Mode прямо запрещён [пунктом 1.4 условий Telegram API](https://core.telegram.org/api/terms).** Флаг `ZEN_EXPERIMENTAL_GHOST` по умолчанию выключен. Обычная сборка исключает код режима и его интерфейс. Не распространяйте экспериментальный клиент. Он не гарантирует невидимость. Подробности, источники AyuGram, сборочные команды, область ручного прочтения и ограничения проверки описаны в [руководстве второго этапа](zen/LOCAL.md).

## Сборка

Нужны Xcode, инструменты из [инструкции macOS](docs/building-mac.md) и место для библиотек и сборки (upstream оценивает примерно в 55 ГБ). Получите собственные реквизиты на [my.telegram.org](https://my.telegram.org). Вне репозитория в файле `$HOME/.config/telegram-zen/api.cmake` с правами 600 задайте `set(TDESKTOP_API_ID "ваш ID" CACHE STRING "" FORCE)` и аналогично `TDESKTOP_API_HASH`. Не размещайте этот файл, out, дампы, профили и логи в Git или артефактах CI. Используйте чистую папку сборки.

```sh
git clone --branch zen/local-history --recursive https://github.com/withchili/telegram-zen.git zen
cd zen
python3 zen/check.py
Telegram/build/prepare/mac.sh
Telegram/configure.sh -C "$HOME/.config/telegram-zen/api.cmake" -DCMAKE_OSX_ARCHITECTURES=arm64
cmake --build out --config Release --target Telegram
app="out/Release/Unofficial Telegram Zen.app"
lipo -archs "$app/Contents/MacOS/Unofficial Telegram Zen"
plutil -p "$app/Contents/Info.plist"
```

Для архива начните с распакованного корня, пропустив clone и cd. До запуска проверьте arm64, идентификатор `io.withchili.telegramzen`, отсутствие CFBundleURLTypes и подпись. Откройте отдельный .app и войдите заново. Каталог Zen — `~/Library/Application Support/Unofficial Telegram Zen/`. Не копируйте tdata. Сохраните официальный клиент и его данные на месте.

## Обновление и откат

После ревью основной PR вливается в zen-stable. Отдельный workflow должен попасть в dev. Для запуска разрешите Actions в форке, для создания PR включите Allow GitHub Actions to create and approve pull requests. Запустите Zen upstream review вручную из dev. Еженедельная проверка в понедельник в 06:17 UTC. Сверьте SHA стабильного тега, gitlink и изменения CI, изучите отчёт о конфликтах, обновите подмодули на проверенных ревизиях и повторите тесты. Не запускайте чужой код с секретами. Если токен не может записать изменения workflow, подготовьте merge вручную в отдельной ветке от zen-stable. Автослияния и выпуска нет.

Перед обновлением закройте Zen и сделайте локальную защищённую резервную копию только его каталога. Для отката восстановите предыдущий проверенный Zen .app и соответствующий ему снимок данных. Не открывайте новый формат старой версией без совместимого снимка.

## Подготовка выпуска

Сохраните SHA коммита, вывод `git submodule status --recursive`, архив всех отслеживаемых исходников и контрольные суммы. В чистом клоне после проверки всех gitlink используйте `git ls-files --recurse-submodules -z | COPYFILE_DISABLE=1 tar -czf ../zen-source.tar.gz --null -T -` и `shasum -a 256 ../zen-source.tar.gz`. Сохраните GPLv3, исключение OpenSSL, LEGAL и уведомления зависимостей. Раздавайте соответствующий исходный код вместе с бинарником.

После проверок подпишите вложенные библиотеки и вспомогательные приложения изнутри наружу сертификатом Developer ID Application с hardened runtime и timestamp. Проверьте права каждого компонента. Для основного пакета используйте `codesign --force --options runtime --timestamp --entitlements Telegram/Telegram/Telegram.entitlements --sign "$IDENTITY" "$app"`, затем `codesign --verify --deep --strict "$app"`. Упакуйте через `ditto -c -k --keepParent "$app" Zen.zip`. После отдельного разрешения на отправку в Apple выполните `xcrun notarytool submit Zen.zip --keychain-profile Zen --wait`. При Accepted выполните `xcrun stapler staple "$app"`, `xcrun stapler validate "$app"`, `spctl -a -vv "$app"`. Пересоберите ZIP и вычислите SHA-256. Эта процедура не проверялась.

[Условия Telegram API](https://core.telegram.org/api/terms), пункты 1.3–1.4 и 2.1–2.4, требуют проверки основных функций, корректных статусов, собственных реквизитов и прозрачного брендинга. Оставлены online, last seen, набор и прочтение. Используются неофициальное название и собственный графитовый знак. Отключение каналов, поиска, историй и Mini Apps может конфликтовать с требованием сохранить базовые функции. Согласование с Telegram не получено. До выпуска проверьте также раздел 3 о рекламе, остальные логотипы внутри клиента и описание в магазине.

---

# [Telegram Desktop][telegram_desktop] – Official Messenger

This is the complete source code and the build instructions for the official [Telegram][telegram] messenger desktop client, based on the [Telegram API][telegram_api] and the [MTProto][telegram_proto] secure protocol.

[![Version](https://badge.fury.io/gh/telegramdesktop%2Ftdesktop.svg)](https://github.com/telegramdesktop/tdesktop/releases)
[![Build Status](https://github.com/telegramdesktop/tdesktop/workflows/Windows./badge.svg)](https://github.com/telegramdesktop/tdesktop/actions)
[![Build Status](https://github.com/telegramdesktop/tdesktop/workflows/MacOS./badge.svg)](https://github.com/telegramdesktop/tdesktop/actions)
[![Build Status](https://github.com/telegramdesktop/tdesktop/workflows/Linux./badge.svg)](https://github.com/telegramdesktop/tdesktop/actions)
[![Built with Depot](https://img.shields.io/badge/Built%20with-Depot.dev-46A75A)](https://depot.dev)

[![Preview of Telegram Desktop][preview_image]][preview_image_url]

The source code is published under GPLv3 with OpenSSL exception, the license is available [here][license].

## Supported systems

The latest version is available for

* [Windows 7 and above (64 bit)](https://telegram.org/dl/desktop/win64) ([portable](https://telegram.org/dl/desktop/win64_portable))
* [Windows 7 and above (32 bit)](https://telegram.org/dl/desktop/win) ([portable](https://telegram.org/dl/desktop/win_portable))
* [macOS 10.13 and above](https://telegram.org/dl/desktop/mac)
* [Linux static build for 64 bit](https://telegram.org/dl/desktop/linux)
* [Snap](https://snapcraft.io/telegram-desktop)
* [Flatpak](https://flathub.org/apps/details/org.telegram.desktop)

## Old system versions

Version **4.9.9** was the last that supports older systems

* [macOS 10.12](https://github.com/telegramdesktop/tdesktop/releases/tag/v4.9.9)
* [Linux with glibc < 2.28 static build](https://github.com/telegramdesktop/tdesktop/releases/tag/v4.9.9)

Version **2.4.4** was the last that supports older systems

* [OS X 10.10 and 10.11](https://updates.tdesktop.com/tosx/tsetup-osx.2.4.4.dmg)
* [Linux static build for 32 bit](https://updates.tdesktop.com/tlinux32/tsetup32.2.4.4.tar.xz)

Version **1.8.15** was the last that supports older systems

* [Windows XP and Vista](https://updates.tdesktop.com/tsetup/tsetup.1.8.15.exe) ([portable](https://updates.tdesktop.com/tsetup/tportable.1.8.15.zip))
* [OS X 10.8 and 10.9](https://updates.tdesktop.com/tmac/tsetup.1.8.15.dmg)
* [OS X 10.6 and 10.7](https://updates.tdesktop.com/tmac32/tsetup32.1.8.15.dmg)

## Third-party

* Qt 6 ([LGPL](http://doc.qt.io/qt-6/lgpl.html)) slightly patched
* OpenSSL 3.2.1 ([Apache License 2.0](https://openssl-library.org/source/license/apache-license-2.0.txt))
* WebRTC ([New BSD License](https://github.com/desktop-app/tg_owt/blob/master/LICENSE))
* zlib ([zlib License](http://www.zlib.net/zlib_license.html))
* LZMA SDK 9.20 ([public domain](http://www.7-zip.org/sdk.html))
* liblzma ([public domain](http://tukaani.org/xz/))
* Google Breakpad ([License](https://chromium.googlesource.com/breakpad/breakpad/+/master/LICENSE))
* Google Crashpad ([Apache License 2.0](https://chromium.googlesource.com/crashpad/crashpad/+/master/LICENSE))
* GYP ([BSD License](https://github.com/bnoordhuis/gyp/blob/master/LICENSE))
* Ninja ([Apache License 2.0](https://github.com/ninja-build/ninja/blob/master/COPYING))
* OpenAL Soft ([LGPL](https://github.com/kcat/openal-soft/blob/master/COPYING))
* Opus codec ([BSD License](http://www.opus-codec.org/license/))
* FFmpeg ([LGPL](https://www.ffmpeg.org/legal.html))
* Guideline Support Library ([MIT License](https://github.com/Microsoft/GSL/blob/master/LICENSE))
* Range-v3 ([Boost License](https://github.com/ericniebler/range-v3/blob/master/LICENSE.txt))
* Open Sans font ([Apache License 2.0](http://www.apache.org/licenses/LICENSE-2.0.html))
* Vazirmatn font ([SIL Open Font License 1.1](https://github.com/rastikerdar/vazirmatn/blob/master/OFL.txt))
* Emoji alpha codes ([MIT License](https://github.com/emojione/emojione/blob/master/extras/alpha-codes/LICENSE.md))
* xxHash ([BSD License](https://github.com/Cyan4973/xxHash/blob/dev/LICENSE))
* QR Code generator ([MIT License](https://github.com/nayuki/QR-Code-generator#license))
* CMake ([New BSD License](https://github.com/Kitware/CMake/blob/master/Copyright.txt))
* Hunspell ([LGPL](https://github.com/hunspell/hunspell/blob/master/COPYING.LESSER))
* zxcvbn-c ([MIT License](https://github.com/tsyrogit/zxcvbn-c/blob/master/LICENSE.txt))
* twidget ([BSD 3-Clause License](https://github.com/TelegramMessenger/twidget/blob/main/LICENSE))
* litehtml ([BSD 3-Clause License](https://github.com/litehtml/litehtml/blob/master/LICENSE))
* Gumbo ([Apache License 2.0](https://github.com/google/gumbo-parser/blob/master/COPYING))
* Nova ([Mozilla Public License 2.0](https://github.com/trynova/nova/blob/main/LICENSE.md))
* FrequencyWords by Hermit Dave ([Creative Commons Attribution-ShareAlike 4.0](https://creativecommons.org/licenses/by-sa/4.0/))

## Build instructions

* [Windows][win]
* [macOS][mac]
* [GNU/Linux using Docker][linux]

[//]: # (LINKS)
[telegram]: https://telegram.org
[telegram_desktop]: https://desktop.telegram.org
[telegram_api]: https://core.telegram.org
[telegram_proto]: https://core.telegram.org/mtproto
[license]: LICENSE
[win]: docs/building-win.md
[mac]: docs/building-mac.md
[linux]: docs/building-linux.md
[preview_image]: https://github.com/telegramdesktop/tdesktop/blob/dev/docs/assets/preview.png "Preview of Telegram Desktop"
[preview_image_url]: https://raw.githubusercontent.com/telegramdesktop/tdesktop/dev/docs/assets/preview.png

## Thanks to

<a href="https://depot.dev">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="https://depot.dev/assets/brand/1693758816/depot-logo-horizontal-on-dark.svg">
    <source media="(prefers-color-scheme: light)" srcset="https://depot.dev/assets/brand/1693758816/depot-logo-horizontal-on-light.svg">
    <img alt="Depot" src="https://depot.dev/assets/brand/1693758816/depot-logo-horizontal-on-light.svg" width="150">
  </picture>
</a>

CI infrastructure sponsored by [Depot](https://depot.dev) — fast GitHub Actions runners.

