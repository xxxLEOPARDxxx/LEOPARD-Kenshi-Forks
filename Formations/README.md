# Formations (LEOPARD fork)

Bannerlord-style squad formations for Kenshi - an RE_Kenshi plugin.

Original: **Formations - Squad Formations** by **Slinkysalmon03**
([Steam Workshop](https://steamcommunity.com/sharedfiles/filedetails/?id=3795714050)), GPLv3 (see
`LICENSE`). The author ships the source with the mod and keeps no repository; the first commit of this
folder is that source unchanged.

## What the fork adds

- **Follow formations.** The squad keeps a shape while it follows its leader, not only where a drag
  ends. The game's "Follow Formation" list on the AI tab gets ten shapes besides Random, Military and
  Caravan: Wedge, Line, Ring, Rhombus, Square, Column of two, Pincers, Diamond, Moth, Chevron (sorted,
  shown without scrolling). It is the default for every player squad; in Mod Config Menu each squad of
  the loaded game can have its own. Only the follower's offset from the leader is replaced
  (`Blackboard::getFormationPositionOffset`) - the game's own follow does the walking and pathfinding,
  no orders of our own. The choice travels with the save as `Formations.save` in the save folder; the
  game's own value stays 0-2, so a save played without the plugin falls back to the game's shapes.
- **The same shapes for the drag.** Square, Rhombus, Column of two, Pincers, Diamond, Moth and Chevron
  join Line, Circle, Rectangle and Wedge (default keys 6 7 8 9 0 - =).
- **Any modifier key.** Any key or combination, captured in Mod Config Menu (was ALT/CTRL/SHIFT only).
- **Hold is optional.** "Hold position after forming up" - off, and a formation no longer switches the
  game's Hold on.
- Settings page in Mod Config Menu (en/ru/zh), readout in the game's language.
- Hold the modifier to see formation shortcuts attached above the retractable
  character panel. The readout uses the active HUD theme and follows the panel.

## Release 5 / Выпуск 5

English

- Form up and finish marches on the selected floor. Slots beyond that floor are skipped, and a stopped leader no longer triggers a final formation before reaching the destination.
- Military and Caravan in the AI tab now select the layouts shown by their labels. Existing saves and per-squad choices remain compatible.
- Reduced repeated work while previewing formations and when medics have no active rally task. Improved cleanup of preview markers when the interface or world reloads.

Русский

- Отряд строится и завершает марш на выбранном этаже. Точки за краем этого этажа пропускаются. Если ведущий остановился раньше цели, отряд не перестраивается на месте остановки.
- Военный и караванный строй во вкладке ИИ теперь соответствуют своим подписям. Существующие сохранения и настройки строя отдельных отрядов совместимы.
- Снижена нагрузка при предпросмотре строя и простое медиков без активной задачи сбора. Улучшена очистка меток предпросмотра при перезагрузке интерфейса или мира.

## Version 2

- Fixed language selection for Steam Workshop installations. The MCM page and
  in-game readout use the game's settings, regardless of the DLL's location.
- Normal and nested RE_Kenshi executable paths are supported. No working-directory
  changes or polling were added; language is read when the UI is initialized.
- Personal settings and formations stored in saves remain unchanged.

Версия 2: исправлен выбор языка при установке через Steam Workshop. Страница
MCM и игровые подписи используют настройки игры независимо от расположения DLL,
включая вложенный EXE RE_Kenshi. Личные настройки и строй в сейвах не изменяются.

Validation: five checks compile the production language reader against local,
Workshop, nested executable and missing-settings fixtures. No frame-loop work,
world pointers or persistent file handles are added.

## Source and build

- [Formations v5 source](https://github.com/xxxLEOPARDxxx/LEOPARD-Kenshi-Forks/tree/57b576411b2186bcd62dc0df8fc7f8d1e99a00cd/Formations)
- [Shared headers](https://github.com/xxxLEOPARDxxx/LEOPARD-Kenshi-Plugins/tree/fcdacfa704a16b38d370407311e72fbcaa80a2e1/shared)

Build from the Formations source directory in an x64 MSVC 2022 developer prompt.
Point the include path at the shared headers linked above.

```bat
cl /nologo /LD /O2 /MT /EHa /utf-8 /std:c++17 /D_CRT_SECURE_NO_WARNINGS /I"path\to\shared" Formations.cpp /Fe:Formations.dll /link kernel32.lib user32.lib
```

The per-squad page needs Mod Config Menu with API v6.

## Release 3 / Выпуск 3

English

- Formation shortcuts appear in a game-themed popup attached just above the retractable character panel. The popup follows the panel and uses the active HUD theme.
- Detailed logging is optional and off by default. The Mod Config Menu setting applies immediately. Errors are still recorded.

Русский

- Подсказка с клавишами построений оформлена в игровом стиле и примыкает к верхнему краю выдвижной панели персонажа. Она следует за панелью и использует активную тему HUD.
- Подробный журнал по умолчанию выключен. Настройка в Mod Config Menu применяется сразу. Ошибки по-прежнему записываются.

## Release 4 / Выпуск 4

English

- Reduced startup work for handling movement orders and computing formation positions from the camera.

Русский

- Ускорена стартовая настройка обработки приказов движения и расчёта позиции построения по камере.
