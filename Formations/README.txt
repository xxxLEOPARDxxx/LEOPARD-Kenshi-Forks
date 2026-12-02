Formations — строй отрядов как в Bannerlord

Release 5 / Выпуск 5

English

- Form up and finish marches on the selected floor. Slots beyond that floor are skipped, and a stopped leader no longer triggers a final formation before reaching the destination.
- Military and Caravan in the AI tab now select the layouts shown by their labels. Existing saves and per-squad choices remain compatible.
- Reduced repeated work while previewing formations and when medics have no active rally task. Improved cleanup of preview markers when the interface or world reloads.

Русский

- Отряд строится и завершает марш на выбранном этаже. Точки за краем этого этажа пропускаются. Если ведущий остановился раньше цели, отряд не перестраивается на месте остановки.
- Военный и караванный строй во вкладке ИИ теперь соответствуют своим подписям. Существующие сохранения и настройки строя отдельных отрядов совместимы.
- Снижена нагрузка при предпросмотре строя и простое медиков без активной задачи сбора. Улучшена очистка меток предпросмотра при перезагрузке интерфейса или мира.

Floor sampling during a drag is limited to 20 Hz. A stationary preview
reuses its slot heights and only updates changed widgets. March and rescue
state use native character handles and reset with the world. The native
save-path cleanup is enabled only on a verified game binary.

Требуется RE_Kenshi.

ВЕРСИЯ 2 / VERSION 2

- Исправлен язык при установке из Steam Workshop: страница MCM и игровые
  подписи используют язык settings.cfg игры независимо от папки DLL.
- Steam Workshop installations now use the game's language for the MCM page
  and in-game readout, independently of the DLL's installation folder.
- Поддержаны обычный запуск и вложенный EXE RE_Kenshi. Личные настройки
  и выбор строя в сохранениях не меняются.
- Both normal and nested RE_Kenshi executable paths are supported. Personal
  settings and formations stored in saves remain unchanged.


КАК ПОЛЬЗОВАТЬСЯ

Выделите бойцов, зажмите модификатор (по умолчанию ALT) и протяните
правой кнопкой мыши по поверхности — отряд встанет вдоль линии в текущей
фигуре. Модификатор + 1…4 — фигура (линия, круг, прямоугольник, клин),
+ 5 — плотный/свободный строй, + X — отступление, + V — точка сбора.
При удержании модификатора список клавиш примыкает сверху к выдвижной
панели персонажа, двигается вместе с ней и использует текущую тему игры.
Построенным включается кнопка игры «Держать» (снимается ею же или NUM1),
если не выключена настройка «Держать позицию после построения».

Модификатор + простой щелчок правой кнопкой (без протягивания) — марш:
к точке ведёт самый медленный боец, остальные идут за ним фигурой и на
месте в неё встают («Держать строй на марше»; выключено — толпой).

Модификатором может быть любая клавиша или сочетание (F, CTRL+B, NUM5).
SHIFT лучше не ставить: это очередь приказов самой игры, и чуть
смазанный щелчок с ним строит отряд.


СТРОЙ ПРИ СЛЕДОВАНИИ

Вкладка ИИ в окне карты, список «Следовать строем»: кроме игровых
Случайным / Военным / Караванным - Алмазом, Каре, Клещами, Клином,
Колонной по двое, Кольцом, Линией, Мотыльком, Ромбом, Шевроном (по
алфавиту, без прокрутки). Это строй по умолчанию для всех отрядов
игрока. В MCM (страница Formations, раздел «Отряды - строй при
следовании») каждому отряду загруженного сейва можно дать свою фигуру.
Бегут отряды сами, движком игры: подменяется только место бойца
относительно ведущего (Blackboard::getFormationPositionOffset), никаких
своих приказов. Выбор хранится в папке сейва, файл Formations.save;
игровое значение строя при этом всегда остаётся 0-2 (наша фигура -
«Военным»), так что без плагина сейв вернётся к игровому строю.


НАСТРОЙКИ

Файл Formations_settings.txt рядом с DLL (описание каждой строки — в
самом файле). То же самое — во вкладке MCM окна «Настройки», если
установлен мод ModConfigMenu: модификатор, интервал, фигура по
умолчанию, свободный строй, «Держать» после построения, строй на марше, показ мест при
перетаскивании, высота метки сбора и все семь клавиш. Изменения
применяются сразу и пишутся в тот же файл. Язык страницы — как у игры
(английский, русский, китайский; берётся из settings.cfg игры).


СБОРКА

D:\DEV\Kenshi\build_formations.ps1 (MSVC 2022, /utf-8). KenshiLib не
линкуется: всё достаётся через GetProcAddress. Заголовок MCM —
..\..\shared\ModConfigMenu.h.


ИЗМЕНЕНИЯ 16.10.2026

- Модификатор — любая клавиша или сочетание: в MCM нажать на поле и
  клавишу (раньше только ALT/CTRL/SHIFT). В файле — тем же текстом,
  что пишет MCM; старые alt/ctrl/shift читаются.
- Новая настройка Hold / «Держать позицию после построения»: выключите,
  и строй не трогает кнопку «Держать».
- Понятнее подсказки «Свободный строй» и «Держать строй на марше».

ИЗМЕНЕНИЯ 17.10.2026

- Строй при следовании (Follow.h): 12 фигур вместо 3, список на
  вкладке ИИ по алфавиту и во всю высоту, своя фигура для каждого
  отряда в MCM (нужен ModConfigMenu с API v6), хранение в
  Formations.save в папке сейва.

## Release 3 / Выпуск 3

English

- Formation shortcuts appear in a game-themed popup attached just above the retractable character panel. The popup follows the panel and uses the active HUD theme.
- Detailed logging is optional and off by default. The Mod Config Menu setting applies immediately. Errors are still recorded.

Русский

- Подсказка с клавишами построений оформлена в игровом стиле и примыкает к верхнему краю выдвижной панели персонажа. Она следует за панелью и использует активную тему HUD.
- Подробный журнал по умолчанию выключен. Настройка в Mod Config Menu применяется сразу. Ошибки по-прежнему записываются.

Release 4 / Выпуск 4

English

- Reduced startup work for handling movement orders and computing formation positions from the camera.

Русский

- Ускорена стартовая настройка обработки приказов движения и расчёта позиции построения по камере.
