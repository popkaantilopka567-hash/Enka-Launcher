# Enka Launcher

Компактный лаунчер Minecraft в духе Prism Launcher: **C++17 + Qt 6 + QML**, стиль Mesh Gradient.

## Возможности
- Компактное безрамочное окно, интерфейс на русском; фон — анимированный mesh-градиент (шейдер на GPU, ~30 fps, отключается в настройках и в фоне)
- Сборки (instances): имя, цвет плитки, память на сборку, время игры; общее время в шапке
- Все версии Mojang (релизы / снапшоты / старые), поиск по версии
- Загрузчики: **Fabric, Quilt, Forge, NeoForge** (версия подбирается автоматически под выбранный Minecraft; в диалоге видно, поддерживается ли сочетание)
- Аккаунты: **официальный Microsoft** (вход по коду) и офлайн; несколько аккаунтов, аватар из скина
- Загрузка библиотек, ассетов, natives; проверка SHA-1, докачка, параллельные загрузки
- Автопоиск Java; если подходящей нет — скачивает Temurin JRE нужной версии
- Моды с Modrinth: поиск под загрузчик сборки (Quilt видит и Fabric-моды), установка с зависимостями, вкл/выкл, удаление
- Скриншоты сборки, консоль игры
- Portable-режим: положите `portable.txt` рядом с exe — данные будут в `./data`

## Вход через Microsoft (важно)
Microsoft/Mojang не дают «общий» ключ для лаунчеров, поэтому нужен свой:
1. https://portal.azure.com → Microsoft Entra ID → App registrations → New registration. Supported account types: **Personal Microsoft accounts only**.
2. Authentication → **Allow public client flows = Yes**.
3. Скопируйте **Application (client) ID**.
4. Подайте заявку на одобрение приложения в Mojang: https://aka.ms/AppRegInfo (без одобрения вход упрётся в ошибку «Invalid app registration»).
5. В лаунчере: Аккаунты → вставьте Client ID → «Войти через Microsoft» → введите код на открывшейся странице.

Токены хранятся локально в `accounts.json` в папке данных (в открытом виде) — не делитесь этим файлом.

## Загрузчики: как устанавливаются
- Fabric / Quilt — готовый профиль с meta-серверов.
- Forge / NeoForge — скачивается официальный installer и запускается без окна (`--installClient`, с запасным вариантом флага); для Forge до 1.12 профиль берётся из самого installer. Нужна Java подходящей версии (найдётся или скачается сама). Вывод установщика виден в консоли.
- NeoForge поддерживает 1.20.2 и новее (для 1.20.1 у него другой артефакт — не реализовано).

## Сборка
Нужно: Qt 6.4+ (Core, Gui, Qml, Quick, QuickControls2, Network, Concurrent, ShaderTools, а также Qt6::GuiPrivate), CMake 3.21+, C++17.

    cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build -j
    ./build/bin/EnkaLauncher

Ubuntu/Debian: `apt install qt6-base-dev qt6-base-private-dev qt6-declarative-dev qt6-shadertools-dev qml6-module-qtquick-controls qml6-module-qtquick-layouts qml6-module-qtquick-templates qml6-module-qtquick-window`

### Windows
1. Поставьте Visual Studio 2022 (Build Tools, «Desktop development with C++»), CMake и Ninja.
2. Через Qt Online Installer поставьте Qt 6.7+ → **MSVC 2019 64-bit** (модуль Qt Shader Tools входит в базу).
3. Откройте «x64 Native Tools Command Prompt for VS 2022», перейдите в папку проекта, при необходимости поправьте путь `QT_DIR` и запустите `build_windows.bat`.
4. Готовая папка `dist\` со всеми DLL — это можно запускать и переносить.

Без установки Qt: залейте проект на GitHub — workflow `.github/workflows/windows.yml` соберёт `EnkaLauncher-windows` (вкладка Actions → Artifacts).

## Структура
- `src/` — ядро (Config, Versions, Instances, Downloader, Installer, JavaManager, Game, Modrinth)
- `qml/` — интерфейс; `shaders/mesh.frag` — шейдер градиента (собирается в .qsb при сборке)

## Ограничения
Загрузчики и вход Microsoft написаны по документации сервисов и не проверялись на живых серверах из среды разработки (там нет интернета) — при ошибках смотрите консоль.

## Ассеты
`assets/` — фон (`bg.jpg`), иконки (`icons/`), котёнок (`cat.png`, `app.ico` для exe) и шрифт заголовков TT Runs (`TTRuns-Bold.ttf`, Trial-версия — для публичного релиза нужна лицензия).
Фон-картинку можно выключить в Настройки → Appearance → Background image.
