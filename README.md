# Enka Launcher

Компактный лаунчер Minecraft в духе Prism Launcher: **C++17 + Qt 6 + QML**, стиль Mesh Gradient.

## Возможности
- Экземпляры (instances): свои папки, имя, цвет обложки, память на экземпляр, время игры
- Все версии Mojang (release / snapshot / old), поиск по версии
- Vanilla и Fabric (загрузчик подтягивается автоматически)
- Загрузка библиотек, ассетов, natives; проверка SHA-1, докачка, параллельные загрузки
- Автопоиск Java; если подходящей нет — скачивает Temurin JRE нужной версии
- Моды с Modrinth: поиск, установка с обязательными зависимостями, вкл/выкл, удаление
- Скриншоты: просмотр скриншотов инстанса прямо в лаунчере
- Консоль игры, офлайн-аккаунт (UUID как в ванили)
- 4 цветовые темы; анимированный mesh-градиент на GPU-шейдере (половинное разрешение, ~30 fps, отключается в настройках и в фоне)
- Portable-режим: положите `portable.txt` рядом с exe — данные будут в `./data`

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
Только офлайн-аккаунт (вход Microsoft не реализован). Forge/NeoForge/Quilt не поддерживаются.

## Ассеты
`assets/` — фон (`bg.jpg`), иконки (`icons/`), котёнок (`cat.png`, `app.ico` для exe) и шрифт заголовков TT Runs (`TTRuns-Bold.ttf`, Trial-версия — для публичного релиза нужна лицензия).
Фон-картинку можно выключить в Настройки → Appearance → Background image.
