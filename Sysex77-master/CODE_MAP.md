# CODE_MAP — Sysex77

**Обновлено:** 2026-07-01
**Изменения с прошлой версии:** первичная карта

---

## Назначение и стек

Sysex77 — desktop-редактор параметров MIDI SysEx для синтезатора **Yamaha SY99** (с частичной
поддержкой SY77/TG77 через `DeviceModel`). Приложение не является VST-плагином и не генерирует
звук: вся синтезация происходит на аппаратном синтезаторе, редактор только читает/пишет параметры
голоса по MIDI (SysEx/CC/PC) и отображает их в UI.

Стек: C++ (JUCE 8.0.12), **header-only** архитектура (~67 заголовков в `Source/`, единицы `.cpp` —
`Main.cpp` и парные `.cpp` к нескольким `Sy99*` заголовкам), Windows 10/11 x64, Visual Studio 2022
(toolset v143), проект генерируется Projucer (`Sysex77.jucer`) → `Builds/VisualStudio2022/*.sln|*.vcxproj`.
Оригинальный автор — nseaSeb (github.com/nseaSeb/Sysex77), companyName `NseaProtector`, версия
jucer-проекта `0.0.4`. Класс приложения называется `Application`, `getApplicationName()` возвращает
историческое имя `"MidiDemo"` (не "Sysex77").

Помимо самого JUCE-приложения в проекте есть локальный HTTP REST API (`Sy99ParamApiServer`,
`127.0.0.1:8765`) и набор статических HTML-инструментов в корне репозитория
(`sy99_test_console.html`, `sy99_dump_inspector.html`, `mockup_*.html`), которые обращаются к этому
API и/или служат визуальными эталонами для планируемого редизайна UI (упомянут также
`http://localhost:5173` — вероятно, dev-сервер планируемого React SPA).

Текущая задача проекта (см. `AGENTS.md`, `CLAUDE.md`, `PLAN_redesign_migration.md`) — поэтапный
редизайн UI Voice-страницы в стиле ANA/Serum (Этапы 0–8), без изменения логики MIDI/SysEx и EG-калибровки.

---

## Карта модулей

| Модуль / файл | Назначение | Ключевые классы/методы | Зависит от |
|---|---|---|---|
| `Source/MidiDemo.h` | Главный god-object: UI вкладок, MIDI I/O, echo-guards, троттлинг SysEx | `class MidiDemo`, `handleIncomingMidiMessage` (~968), `handleAsyncUpdate` (~1086), `sendSysexHardware`, `recordIncomingParamFrame`/`isEchoOfIncoming` (~1516/1529) | `Values.h`, `EgPlayhead.h`, `LiveSynthState.h`, `EditorPatchDirtyGate.h`, `Sy99HardwareMappingRuntime.h`, `Config.h`, `Voice.h`, `Librairie.h`, `MidiObjects.h`, `MidiSysex.h` (текстовый include), `Constructeur.h`/`Redraw.h` (не подключены — см. риски) |
| `Source/MidiObjects.h` | Библиотека UI-виджетов, привязанных к OSC/SysEx | `MidiSlider`, `MidiButton`, `MidiRadio`, `MidiCombo`, `MidiKeyDraw`, `MidiPath`, `ElementComponent` | глобальный `valueSysexIn` (объявлен в `MidiDemo.h:129`), `LookAndFeel.h` |
| `Source/MidiSysex.h` | Фрагмент методов `MidiDemo` (не самостоятельный файл): OSC-мост UI↔SysEx | `addOscListener()`, `oscMessageReceived()`, `sendSysex()`, `isRecentEcho()`, `sendRaw()` | текстово включён в `MidiDemo.h:682`, использует глобалы `MidiDemo.h` |
| `Source/Controller.h` | Страница Foot/Mod Controller (XML-таблица контроллеров) | `struct ControllerPage` | `BinaryData::TableData_xml`, глобали `adresseOscFoot/Mod` |
| `Source/LiveSynthState.h` | Отдельное хранилище "живых" параметров от синта (не заменяет ValueTree) | `struct LiveSynthState`, `ingestParameterFrame`, `ingestLm8101/0040FromSysexMessages`, `gLiveSynthState` | `YamahaLmVoiceDump.h`, `Sy99DumpRequest.h`, `DeviceModel.h` |
| `Source/ValueTrees.h` | Фрагмент методов `VoicePage` (не схема дерева, вопреки названию) | `keyPressed`, `valueTreePropertyChanged`, `timerCallback` | текстово включён в `Voice.h:210` |
| `Source/Values.h` | Идентификаторы ValueTree-свойств + глобальный корень дерева | `namespace IDs` (`DECLARE_ID`, ~150 идентификаторов), `ValueTree valueTreeVoice ("Sysex77")` (строка 410) | только JUCE `Identifier`/`ValueTree` |
| `Source/Declarations.h` | Legacy-поля UI/MIDI (не класс) | набор глобальных переменных | **нигде не `#include`-тся — orphan-файл** |
| `Source/DeviceModel.h` | Синглтон текущего устройства (SY77/TG77/SY99) | `class DeviceModel`, `getVoiceCount()`, `getSysExDeviceID()` | нет |
| `Source/Sy99MidiTransport.h` | Потокобезопасный RX/TX транспорт для синка библиотеки | `class Sy99MidiTransport` (singleton), `postReceive`, `tryTakeCompleteFrame`, `send` | `Sy99BulkLibraryCapture.h` |
| `Source/Sy99MessageThread.h` | Синхронный вызов функции на message thread с таймаутом | `sy99RunOnMessageThread<Fn>(fn, timeoutMs=5000)` | нет |
| `Source/MidiStreamLogger.h` | Файловый лог входящих/исходящих SysEx | `class MidiStreamLogger` (`beginSession/logIncoming/logOutgoing/logSyncTiming`) | нет |
| `Source/Voice.h` | Voice-страница: 4 элемента + Common-панель + микшер | `struct VoicePage`, `struct VoiceCommonPage`, `resized()` (~1617), `setNombreElements()` (~1598), `buildCommonPanel()` (~2069), `setupMixerEl*` (~2100-2260) | `Element.h`, `MixerSection.h`, `LiveSynthState.h`, `Sy99ParamRegistry.h`, `Sy99Lazy0040Fetch.h`, `VoicesTableModel.h`, `Volume.h` (мёртвый код), `VoiceMode.h` (мёртвый код) |
| `Source/Element.h` | Компонент одного элемента голоса (Wave/Filter/VCA/Pan/Volume) | `class Element`, `setOpNumber(int, UndoManager&)` (~184) | `Pitch.h`, `WaveVue.h`, `FilterVue.h`, `AfmVue.h` |
| `Source/Pitch.h` | Питч-панель элемента (Note Shift/Fine/Fixed) | `class Pitch`, `setOperator(int, UndoManager&)` (~51) | `MidiObjects.h` |
| `Source/Pan.h` | Pan EG + Pan Source/Depth панель элемента | `class Pan : ElementComponent`, `setElementNumber(int, UndoManager&) override` (~293) | `ADSR.h` (даёт `SADSR`, `ElementComponent`) |
| `Source/Operator.h` | AFM-алгоритм + Op EG элемента | `class Operator : ElementComponent`, `setElementNumber` (~67) | `AlgoDraw.h` |
| `Source/Oscillator.h` | 6 AFM-осцилляторов элемента | `class Oscillator : ElementComponent`, `setElementNumber` (~157) | — |
| `Source/MixerSection.h` | Микшер-полосы (Level/Detune/NoteShift/Limits/Output/EffectSend) | `MixerOutputGroupBinding`, `MixerEffectSendSelectBinding`, `MixerElementStrip`, `class MixerSection` (`setActiveStripCount`, `getStrip`) | `MidiObjects.h`, `FilterControls.h`, `VoicesTableModel.h` |
| `Source/VoiceMode.h` | `enum class VoiceMode` + утилиты числа элементов | `VoiceModeUtils::getAfmElementCount/getAwmElementCount` | **включён из `Voice.h`, но нигде не вызывается — мёртвый код**, дублирует свой локальный `enum voiceMode` внутри `VoicePage` |
| `Source/ToggleBar.h` | Фрагмент методов (`buttonClicked` и т.п.) | — | **нигде не `#include`-тся — orphan-файл** |
| `Source/Volume.h` | Устаревший редактор Volume EG элемента | `class Volume`, `setElementNumber(int)` | включён из `Voice.h`, но **класс нигде не инстанцируется — мёртвый код** |
| `Source/AlgoDraw.h` | Отрисовка топологии FM-алгоритма (45 раскладок) | `class AlgoDraw`, `setAlgo(int)`, `class FMOperator` | используется из `Operator.h` |
| `Source/ADSR.h` | EG-граф (SADSR) — базовый виджет для всех EG (Volume/Pitch/Filter/Pan) | `class SADSR`, `addSegment`, `setModeHold/setRampMode/setRampHold`, `rateValueToAttackMs(int)` (static) | `Hook.h` (`Segment`), `EgPlayhead.h`, `Theme.h` |
| `Source/EgPlayhead.h` | Потокобезопасное состояние текущей ноты для playhead-анимации | `namespace egph`: `noteOn/noteOff`, атомарные `gNoteNumber/gVelocity/gNoteOn/...` | `<atomic>` |
| `Source/WaveEg.h` | UI AWM Amplitude EG (Volume EG) элемента | `class WaveEg`, `setElementNumber`, `syncRampSegments`, `sendPaegmd` | `ADSR.h` |
| `Source/PitchEG.h` | UI Pitch EG элемента | `class PitchEg`, `setElementNumber`, `syncSegmentsFromSliders` | `ADSR.h` |
| `Source/Filter1.h` | UI EG Filter 1 элемента (6 сегментов) | `class Filter1`, `setElementNumber` | `ADSR.h` |
| `Source/Filter2.h` | UI EG Filter 2 элемента (дубликат Filter1 со сдвигом адреса) | `class Filter2`, `setElementNumber` | `ADSR.h` |
| `Source/FilterControls.h` | Векторные LookAndFeel фильтра (крутилка/кнопка/3-позиц. переключатель) | `FiltreControlLookAndFeel::drawRotarySlider` (~76), `ButtonFilterLookAndFeel`, `SwitchFilter` | `Theme.h` (прямой include) |
| `Source/CommonFilter.h` | Общая вкладка настроек фильтра (не per-EG) | `class CommonFilter`, `setElementNumber` | `FilterControls.h` |
| `Source/FilterVue.h` | Контейнер вкладок Filter (Common/Filter1/Filter2/Close) | `TabFilter`, `class FilterVue`, `setElementNumber` | `ADSR.h`, `Filter1.h`, `Filter2.h`, `CommonFilter.h` |
| `Source/FilterVue copie.h` | Дубликат-черновик `FilterVue.h` | `class FilterVue` (второе объявление) | **нигде не `#include`-тся — orphan-файл (риск ODR при случайном включении)** |
| `Source/AfmVue.h` | Контейнер вкладок AFM-раздела | `TabAFM`, `class AFMVue`, `setTabVolume`, `setElementNumber` | `Operator.h`, `Pan.h` (транзитивно) |
| `Source/AWMVue.h` | Таблица выбора AWM-волны + панель Wave-параметров | `TableTutorialComponent`, `class AWMVue`, `setElementNumber` | `BinaryData::SY77Waves_xml`/`SY99Waves_xml` |
| `Source/WaveVue.h` | Контейнер вкладок Wave-раздела | `TabWave`, `class WaveVue`, `setTabVolume`, `setElementNumber` | `AWMVue.h`, `WaveEg.h`, `PitchEG.h`, `Pan.h` |
| `Source/LookAndFeel.h` | Legacy LookAndFeel (крутилки по спрайту/векторные) — параллельная система теме | `AfmOscLookAndFeel`, `CustomLookAndFeel`, `CustomLookAndFeelV2` | статические `SYColBackground/SYColAlt/SYColLabel/SYColSelected` (объявлены здесь же, **не** из `Theme.h`) |
| `Source/Theme.h` | Централизованная новая палитра (эталон `mockup_vision_wide.html`) | `namespace Theme` (`bg/panel/raised/line/track/text/dim/accent/cyan/blue/purple/pink/green/amber/on`) | только JUCE |
| `Source/Config.h` | Страница настроек приложения (модель/engine ID/legacy-тема/автосинк) | `struct ConfigPage`, `getState/setState`, `syncSysExEngineFromCombo` | `Theme.h` (только как fallback-дефолты для legacy `SYCol*`), `DeviceModel.h`, `LiveSynthState.h`, `Sy99LibrarySession.h` |
| `Source/Librairie.h` | UI вкладки "Библиотека" (банки, сетка A–D, синк с железом) | `struct LibrairiePage`, `beginBulkCapture`, `beginBankClick0040Fetch`, `beginFullLibraryStartupSync` | `BankTableModel.h`, `VoicesTableModel.h`, `Sy99BulkLibraryCapture.h`, `Sy99LibrarySyncEngine.h`, `Sy99Lazy0040Fetch.h`, `Sy99InvokeBulkLoad.h`, `Sy99LibrarySession.h`, `Sy99LibraryApi.h` |
| `Source/BankTableModel.h` | Левая таблица банков (captures + виртуальный SY-99) | `class BankTableModel`, `loadBank`, `activateSy99LibrarySession`, `importSyxFileToCapturesAndActivate` | `YamahaLmVoiceDump.h`, `Sy99LibrarySession.h`, `VoicesTableModel.h` |
| `Source/VoicesTableModel.h` | Модель сетки голосов A–D + вся навигация библиотеки + editor dirty-gate | `enum Sy99LibraryContentPage`, `BankATableModel..BankDTableModel`, `LibraryVoiceProgramChangeEchoGuard` (~459), `editorPatchDirty()` (~478), `tryLeaveEditorContext` | `LiveSynthState.h`, `Sy99Lazy0040Fetch.h`, `Sy99ParamRegistry.h` |
| `Source/Sy99LibrarySyncEngine.h` | Фоновый поток пейсинга MIDI-запросов синка библиотеки | `class Sy99LibrarySyncEngine : Thread`, `Sy99LibrarySyncHost` | `Sy99BulkLibraryCapture.h`, `Sy99MidiTransport.h`, `Sy99DumpRequest.h` |
| `Source/Sy99LibraryNavigation.h` | Состояние навигации (страница+mm 0..63) для outbound/inbound recall | `LibraryInboundCommittedState`, `LibraryInboundNavCcBatch`, `LibraryRecallContext` | `Sy99Ui.h` |
| `Source/Sy99LibraryBulkRead.h` | Доверенное чтение полей 8101/0040 по метаданным биндинга | `read8101Field/read0040Field`, `bindingAllowsParsed8101/0040` | `Sy99MasterCatalog.h` (через registryId) |
| `Source/Sy99LibrarySession.h` | Модель виртуального банка "SY-99" из AUTOSYNC-захватов | `struct Sy99LibrarySession`, `selectLibrarySlotWithEditor`, `sy99TryRestoreLibraryFromPersistenceOnce` | `Sy99BulkLibraryCapture.h`, `Sy99VoiceCaptureIndexCache.h`, `Sy99BankClickSlot.h` |
| `Source/Sy99LibraryApi.h/.cpp` | REST JSON-билдеры для библиотеки (React-браузер) | `libraryTreeToJsonVar`, `libraryPageVoicesFromSlug`, `libraryVoiceDetailFromSlug` | `Sy99ParamRegistry.h`, `YamahaLmVoiceDump.h` |
| `Source/Sy99LibraryReviewApi.h/.cpp` | CRUD ревью (проверка соответствия параметров) | `createReviewFromJsonBody`, `listReviewsToJsonVar`, `deleteReview` | `appDirPath` |
| `Source/Sy99MasterCatalog.h/.cpp` | Справочник параметров из `sy99_master_catalog.json` + биндинги | `Sy99MasterCatalog::Entry`, `formatAddressForElement`, `bindStatusFor` | JSON-файлы на диске |
| `Source/Sy99VoiceCaptureIndexCache.h/.cpp` | Дисковый манифест `.syx.idx` + RAM LRU индекс голосов | `Sy99CaptureManifest`, `sy99GetCaptureManifest` | `YamahaLmVoiceDump.h` |
| `Source/Sy99BankClickSlot.h` | Хвост клика по слоту библиотеки (побочные эффекты открытия) | `sy99FinishBankVoiceSlotOpen`, `sy99OpenVoiceSlotFromCapture` | `Sy99Lazy0040Fetch.h`, `Sy99InvokeBulkLoad.h`, `VoicesTableModel.h` |
| `Source/Sy99BulkLibraryCapture.h` | Приём bulk-дампов + движок Auto-Sync64/Full Library Sync | `Sy99AutoSync64Session`, `Sy99FullLibrarySyncSession`, `sy99FullLibrarySyncPhases()` (13 фаз) | `LiveSynthState.h`, `Sy99VoiceCaptureIndexCache.h` |
| `Source/Sy99InvokeBulkLoad.h` | SYM7-style TX bulk 8101VC+0040VC+EFMODE в edit-buffer | `Sy99InvokeBulkLoadPlayer`, `sy99BeginInvokeBulkLoadFromSyxFile` | `Sy99Lazy0040Fetch.h` |
| `Source/Sy99Lazy0040Fetch.h` | Ленивый запрос 0040VC при BankClick (guard/defer/generation) | `sy99BankClick0040CaptureActive`, `sy99BankClick0040FetchGeneration`, `sy99MaybeRequestBankClick0040Fetch` | `LiveSynthState.h`, `Sy99DumpRequest.h` |
| `Source/Sy99DumpRequest.h` | Сборка bulk dump-request SysEx-кадров | `buildSy99Lm0040DumpRequest`, `sendSy99InternalVoiceDumpRequest`, `kSy99InternalVoiceCount=64` | только JUCE |
| `Source/YamahaLmVoiceDump.h` | Парсер блоков LM 8101VC/0040VC | `parseLm8101VcMinimal`, `parseLm0040VcMinimal`, `findLmBlock` | только JUCE |
| `Source/Sy99ControllerTemplateStore.h/.cpp` | JSON-персистентность шаблонов MIDI-контроллера | `namespace Sy99ControllerTemplates`, `createTemplate/upsertTemplate` | `LiveSynthState.h`, `Sy99ParamRegistry.h` |
| `Source/Sy99HardwareMappingStore.h/.cpp` | JSON-персистентность CC↔шаблон биндингов устройства | `namespace Sy99HardwareMappings`, `createMapping/upsertMapping` | `Sy99ControllerTemplateStore.h` |
| `Source/Sy99HardwareMappingRuntime.h/.cpp` | Рантайм CC↔ControllerTemplate↔SysEx (двусторонний) | `handleIncomingCc`, `onLiveParameterSysex`, `sendParameterSysexFrame` | `Sy99HardwareMappingStore.h`, `Sy99ParamRegistry.h` |
| `Source/Sy99ParamApiServer.h/.cpp` | Локальный HTTP REST API (127.0.0.1:8765) | `class Sy99ParamApiServer` (`kDefaultPort=8765`), роутер `/api/params`, `/api/library/*`, `/api/controller-templates`, `/api/hardware-mappings` | `Sy99LibraryApi.h`, `Sy99ParamRegistry.h` |
| `Source/Sy99ParamRegistry.h/.cpp` | Центральный реестр параметров Common/Mixer (адреса, диапазоны, приоритет источника) | `enum class Id` (36 значений), `resolveParam`, `buildLiveParameterSysexFrame` | `LiveSynthState.h`, `EditorPatchDirtyGate.h` |
| `Source/EditorPatchDirtyGate.h` | Колбэки dirty/exit-gate редактора (разрыв цикла зависимостей) | `editorPatchDirtyMarkCallback`, `editorFollowElementVolumeEgCallback` | только `<functional>` |
| `Source/Sy99Ui.h` | Централизованные строки UI (RU, UTF-8) | `namespace Sy99Ui::tr`, `midiInOutNotOpen`, `dumpRequestNoReply` | только JUCE |
| `Source/Hook.h` | UI-примитив маркера огибающей + сегмент (используется `SADSR`) | `class Hook`, `class Segment` | используется из `ADSR.h` |
| `Source/Main.cpp` | Точка входа JUCE-приложения | `class Application : JUCEApplication`, `class MainWindow : DocumentWindow` | `MidiDemo.h`, `Sy99ParamApiServer.h`, `Sy99ControllerTemplateStore.h`, `Sy99HardwareMappingStore.h`, `Sy99HardwareMappingRuntime.h` |
| `Source/Constructeur.h` | Фрагмент тела конструктора `MidiDemo` | инициализация полей (ledMidiIn/Out, midiKeyboard, ...) | **нигде не `#include`-тся — orphan-файл, не компилируется** |
| `Source/Redraw.h` | Фрагмент `paint()`/`resized()` для `MidiDemo` | — | **нигде не `#include`-тся — orphan-файл, не компилируется** |
| `Source/labo.h` | JUCE-туториальный компонент (таблица) | `TableTutorialComponent`, закомментированный `MainComponent` | **нигде не `#include`-тся — orphan-файл** |

---

### MidiDemo.h — публичные сущности (ключевой god-object)

- `MidiDemo::handleIncomingMidiMessage(source, message)` — точка входа всех входящих MIDI/SysEx на MIDI-потоке; диспетчеризация в library-sync/live-read/монитор.
- `MidiDemo::handleAsyncUpdate()` — разбор очереди на UI-потоке; парсинг 9-байтных параметрических SysEx, обновление `valueSysexIn`/`gLiveSynthState`.
- `MidiDemo::sendSysexHardware(msg)` — единая точка отправки SysEx в железо с TX-echo-guard.
- `MidiDemo::sendToOutputs(msg)` / `sendMidiMessagesToOutputsShunted(messages)` — отправка MIDI с подавлением эха через `boolStopReceive`.
- `MidiDemo::recordIncomingParamFrame(d)` / `isEchoOfIncoming(d)` — TX echo-guard по адресу+значению (окно 500 мс).
- `MidiDemo::isRecentEcho(incoming[4])` (метод из `MidiSysex.h`) — echo-guard по адресу (окно 50 мс).
- `static Value valueSysexIn` (строка 129) — глобальная шина "последнее входящее значение параметра", слушают `MidiSlider/MidiButton/MidiCombo`.
- `static bool boolStopReceive` (строка 130) — флаг "не обрабатывать входящий MIDI, пока сами шлём".
- `static uint8 sysexEngine` — байт device-ID для исходящих SysEx (дефолт `0x10`).

### MidiObjects.h — публичные сущности

- `MidiSlider::valueChanged(value)` (~110) — сверяет байты адреса [3..6] с `sysexData[3..6]`, декодирует значение (несколько схем: symmetric12, mixer-effect-send-signed7, note-shift-signed, legacy bitwise).
- `MidiSlider::sliderValueChanged(slider)` (~247) — кодирует значение обратно и шлёт через `OSCSender` на `/SYSEX`, `127.0.0.1:9001`.
- `MidiSlider::setMidiSysex(int[9])` (~283) — задаёт 9-байтный sysex-адрес слайдера.
- `MidiButton`/`MidiRadio`/`MidiCombo` — аналогичные привязки для кнопки/радиогруппы/комбобокса.

### Voice.h — публичные сущности

- `VoicePage::resized()` (~1617) — раскладка топ-бара и 4 элементов (`element1..4.setBounds`, `hGrid=(getHeight()-58)/nombreElements`), плюс `commonPanel` справа.
- `VoicePage::setNombreElements(int)` (~1598) — управляет видимостью element2/3/4 (element1 всегда виден), значение по умолчанию `nombreElements=1`.
- `VoicePage::syncVoiceModeElementLayoutFromRaw(int raw)` (~1384) — по значению ELMODE настраивает число активных элементов и режим (AFMmono/AFMPoly/AWM).
- `VoicePage::buildCommonPanel()` (~2069) — строит Voice Common Params (адреса SysEx `02 00 00 28..43`).
- `VoicePage::setupMixerEl*` (~2100–2260) — семейство методов на каждый параметр микшера (Level/NoteLimit/VelocityLimit/Detune/NoteShift/Outsel/Efsendsel/Efsendlvl), вызывается вручную по 4 раза (offset 0x00/0x20/0x40/0x60), без цикла.
- `VoicePage::followSynthElementVolumeEg(int element)` — показывает Volume EG активного элемента 1..4 (используется для "следования" редактора за синтом).
- `VoiceCommonPage::resized()` (~2672) — отдельная раскладка Common-вкладки (Mixer + перенесённые панели).

### Element.h / Pitch.h / Pan.h — привязка per-element к ValueTree

- `Element::setOpNumber(int operatorNumber, UndoManager&)` (~184) — жёсткие `if(operatorID==1..4)`, привязывает `sliderVolume` к `IDs::ELEMENTnVOLUME` и SysEx `{0x43,0x10,0x34,0x03,offset,...}` (offset = 0x00/0x20/0x40/0x60), вызывает `pitch.setOperator(...)`.
- `Pitch::setOperator(int opNumber, UndoManager&)` (~51) — привязывает Note Shift/Fine/Fixed к `IDs::ELEMENTnPITCH/FINE/FIXED`, sysex-блок `0x03`.
- `Pan::setElementNumber(int element, UndoManager&) override` (~293) — привязывает Pan EG к элементу через **строковые ключи** ValueTree (`"EGPAN_L0_E" + String(element)`, а не через `IDs::`), sysex-блок `0x0A`.
- Три разных метода (`setOpNumber`, `setOperator`, `setElementNumber`) реализуют одну и ту же концепцию "привязать компонент к элементу 1..4" под разными именами в разных классах (`Operator.h`/`Oscillator.h` также используют `setElementNumber`).

### ADSR.h / EgPlayhead.h — EG-граф и playhead

- `SADSR::addSegment/setModeHold/setRampMode/setRampHold/setStartLevelPct/setRateScaling/setHoldTime/setLoopPoint/setKeyOffSegment/setRelease/setName` — конфигурация одного EG-графика.
- `SADSR::rateValueToAttackMs(int rate)` (static) — таблица калибровки Rate(0..63)→мс атаки, дословная копия `sy99_rate_calibration.md`.
- `egph::noteOn(note, velocity, nowMs)` / `egph::noteOff(nowMs)` — атомарная фиксация времени ноты (пишет MIDI-поток, читает GUI VBlank-тик).
- Комментарии в коде прямо ссылаются на `sy99_rate_calibration.md` как источник калибровочных чисел (ось уровня в дБ: `dB = -1.5*(63-level)`, ось времени логарифмическая, PARS `эфф_рейт = base + RS*0.46*октавы` — приближённая модель, `kRsRefNote=36` и `0.46` помечены как approximate).

### FilterControls.h / LookAndFeel.h / Theme.h / Config.h — крутилки и палитра

- `FiltreControlLookAndFeel::drawRotarySlider` — векторная крутилка в теме `Theme::*`; явный комментарий в файле: "Палитра централизована — литералы цвета в этом файле не держим".
- `LookAndFeel.h` — **отдельная, старая** система цвета: статические `SYColBackground/SYColAlt/SYColLabel/SYColSelected`, не использует `Theme.h` вообще; изменяется пользователем через `ConfigPage` и сохраняется в `SYSEX77.xml`.
- `Theme.h` — `namespace Theme` с константами `bg/panel/raised/line/track/text/dim/accent/cyan/blue/purple/pink/green/amber/on`; подключается напрямую (`#include "Theme.h"`), **не требует** `Config.h`.
- `Config.h` подключает `Theme.h`, но использует его константы только как **fallback-дефолты** для legacy `SYCol*`, если `SYSEX77.xml` ещё не создан (`SYColAlt = Theme::panel;` и т.д.) — то есть `Theme::` не является единственным источником цвета для всего UI, сосуществует с `LookAndFeel.h`-системой.

### MixerSection.h / Sy99ParamRegistry.h / Sy99LibrarySyncEngine.h — прочие крупные модули

- `MixerSection::setActiveStripCount(int)` — показывает 0..4 полосы; `MixerOutputGroupBinding`/`MixerEffectSendSelectBinding::attachForElement(elementOffset, ...)` — байт-адресация `elementOffset = stripIndex * 0x20`.
- `Sy99ParamRegistry::resolveParam(state, id, elementIndex, outSrc)` — разрешает значение параметра по приоритету Live > Bulk8101 > Bulk0040; `buildLiveParameterSysexFrame` собирает 9-байтный кадр `43 nn 34 b3 b4 b5 b6 00 xx`.
- `Sy99LibrarySyncEngine` (`private juce::Thread`) — фоновый пейсинг MIDI-запросов синка библиотеки вне UI-потока; UI обновляется коалесцированно через `Sy99LibrarySyncHost`.

---

## Точки входа

- **Solution**: `Builds/VisualStudio2022/Sysex77.sln` (VS Solution Format 11.00, Visual Studio Version 17), один проект `"Sysex77 - App"` → `Sysex77_App.vcxproj` (GUID `{FAD43778-0367-DB4E-1CF8-054C8E8D22EF}`).
- **vcxproj**: `<TargetName>Sysex77</TargetName>`, `<TargetExt>.exe</TargetExt>`, `<OutDir>$(SolutionDir)$(Platform)\$(Configuration)\App\`. Конфигурации сборки: **только `Debug|x64` и `Release|x64`** (Win32 нет), `PlatformToolset=v143`. Явных `<RootNamespace>` Projucer не генерирует.
- **Projucer-проект**: `Sysex77.jucer` — `name="Sysex77"`, `companyName="NseaProtector"`, `version="0.0.4"`, `id="fH5cMO"`, `projectType="guiapp"`. Модули (13): `juce_audio_basics/devices/formats/processors/processors_headless/utils`, `juce_core`, `juce_data_structures`, `juce_events`, `juce_graphics`, `juce_gui_basics`, `juce_gui_extra`, `juce_osc`. Экспортеры: `VS2026`, `VS2022` (используется).
- **Программная точка входа**: `Source/Main.cpp` — `class Application : public JUCEApplication`, `getApplicationName()` → `"MidiDemo"`, `getApplicationVersion()` → `"1.0.0"`. `initialise()` создаёт лог `Sysex77_OUT.log`, вызывает `Sy99ParamRegistry::initializeMetaRegistryAtStartup()`, `Sy99ControllerTemplates::initializeAtStartup()`, `Sy99HardwareMappings::initializeAtStartup()`, `Sy99HardwareMappingRuntime::initializeAtStartup()`, `getSy99ParamApiServer().start()` (порт 8765), затем создаёт `MainWindow(new MidiDemo())`. `START_JUCE_APPLICATION(Application)`.
- **Артефакты сборки**: `Builds/VisualStudio2022/x64/Release/App/Sysex77.exe` — папки `x64/Debug/` в репозитории нет (собиралась только Release).
- **Побочный REST-сервер**: `Sy99ParamApiServer` слушает `127.0.0.1:8765` (raw `StreamingSocket`, не JUCE WebBrowserComponent), обслуживает статические HTML-инструменты (`sy99_test_console.html`, `sy99_dump_inspector.html`) и потенциальный React SPA.

---

## Конвенции

- **Header-only**: подавляющее большинство логики и UI живёт в `.h`-файлах (классы с inline-реализацией); отдельных `.cpp` немного (`Main.cpp` и парные `.cpp` к `Sy99ControllerTemplateStore`, `Sy99HardwareMappingRuntime`, `Sy99HardwareMappingStore`, `Sy99LibraryApi`, `Sy99LibraryReviewApi`, `Sy99MasterCatalog`, `Sy99ParamApiServer`, `Sy99ParamRegistry`, `Sy99VoiceCaptureIndexCache`).
- Часть файлов — не самостоятельные единицы компиляции, а **текстовые фрагменты**, вставляемые директивой `#include` внутрь тела другого класса/метода: `MidiSysex.h` (в `MidiDemo.h:682`), `ValueTrees.h` (в `Voice.h:210`, внутри `VoicePage`). `Constructeur.h`/`Redraw.h` написаны в том же стиле фрагментов (обращаются к чужим полям без деклараций), но фактически **нигде не подключены** — не участвуют в сборке.
- **Именование per-element привязки не унифицировано**: один и тот же паттерн "привязать компонент к элементу 1..4" называется по-разному в разных классах — `Element::setOpNumber`, `Pitch::setOperator`, `Pan/Operator/Oscillator/Filter1/Filter2/CommonFilter/AWMVue::setElementNumber`.
- **Адресация по элементам**: почти везде offset считается как `elementIndex * 0x20` (0x00/0x20/0x40/0x60 для элементов 1–4), захардкожен как отдельные `if(element==1..4)` ветки, не циклом.
- **Палитра**: новые компоненты должны красить только через `Source/Theme.h` (`namespace Theme`, константы `Theme::*`); старая система — статические `SYCol*` в `Source/LookAndFeel.h`, изменяемая пользователем через `Config.h`/`ConfigPage` и сохраняемая в `SYSEX77.xml`. Обе системы сосуществуют в текущем коде.
- **Калибровка EG**: числа зашиты в `ADSR.h` (`rateValueToAttackMs`, формулы дБ/PARS) как дословная копия измерений из `sy99_rate_calibration.md`; в коде явные комментарии-ссылки на этот файл как источник.
- **Адреса SysEx**: собраны построчно в `sy99_param_map.csv` (транскрипция официального Yamaha SY99 MIDI Data Format) с полем `confidence` (`hw`/`pdf`/`verify`); дополнительный сырой журнал наблюдений — `Source/MIDI_MAP_OBSERVATIONS.md` (с маркерами достоверности CONFIRMED/PROBABLE/❓).
- **Локализация UI**: строки собраны в `Sy99Ui.h` (`Sy99Ui::tr`), пока только русская локаль через UTF-8 литералы.
- **Персистентность настроек**: `ApplicationProperties`/`PropertiesFile` в `%AppData%/SYSEX77/*.settings` (XML) — MIDI-устройства, опции монитора, выбор в библиотеке; отдельный XML `SYSEX77.xml` в `~/Documents/Sysex77/` — legacy цветовая тема + модель устройства (`ConfigPage::getState/setState`).
- **Внутренняя шина параметр→SysEx**: UI-виджеты (`MidiSlider` и др.) не вызывают отправку MIDI напрямую — они шлют локальное OSC-сообщение `/SYSEX` на `127.0.0.1:9001`, которое принимает `MidiDemo::oscMessageReceived` (метод из `MidiSysex.h`) и передаёт в `sendToOutputs`/`sendSysexHardware`.

---

## Зоны риска (только факты)

1. **Per-element привязка к ValueTree.** `Element.h::setOpNumber`, `Pitch.h::setOperator`, `Pan.h/Operator.h/Oscillator.h/Filter1.h/Filter2.h/CommonFilter.h/AWMVue.h::setElementNumber` — каждый слайдер/EG жёстко привязывается к номеру элемента (1..4) и sysex-адресу в момент вызова этого метода; явного парного метода "отвязать" (`release`) нет ни в одном из файлов. `Pan.h` при этом использует **строковые** ключи ValueTree (`"EGPAN_L0_E" + String(element)`) вместо централизованных `IDs::*`, в отличие от остальных файлов.

2. **Глобальный `valueSysexIn`.** Объявлен как `static Value valueSysexIn;` в `Source/MidiDemo.h:129`. Все экземпляры `MidiSlider`/`MidiButton`/`MidiCombo` (в `Source/MidiObjects.h`) подписываются на него через `valueSysexIn.addListener(this)` в конструкторе и сверяют входящее значение по байтам адреса `[3..6]` в `valueChanged()`. Если одновременно существуют контролы разных элементов с совпадающими адресами (кроме offset), возможны конфликты совпадения при широковещательной рассылке через один `Value`.

3. **TX-echo guard — расслоён на четыре независимых механизма** (в разных файлах, с разными окнами):
   - `bool boolStopReceive` (`MidiDemo.h`) — глобальный флаг "не обрабатывать входящий MIDI, пока сами шлём" (шунт при `sendToOutputs`/`sendMidiMessagesToOutputsShunted`).
   - `isRecentEcho(incoming[4])` (метод из `MidiSysex.h`, физически в `MidiDemo`) — сверка только по адресу, окно **50 мс**, кольцевой буфер `echoGuard[]`.
   - `recordIncomingParamFrame(d)` / `isEchoOfIncoming(d)` (`MidiDemo.h:1516/1529`) — сверка по адресу **и значению**, окно **500 мс**, используется в `sendSysexHardware()` перед отправкой 9-байтных параметрических кадров (`d[0]==0x43 && d[2]==0x34`).
   - `struct LibraryVoiceProgramChangeEchoGuard` (`VoicesTableModel.h:459`) — отдельный guard для эха Program Change при recall голоса из библиотеки, окно **300 мс**.
   Все явно упомянуты в `AGENTS.md`/`CLAUDE.md` как то, что нельзя ломать при рефакторинге.

4. **EG-движок и калибровка (`ADSR.h`, `EgPlayhead.h`) — логику не трогать.** Формулы в `ADSR.h::paint()`/`rateValueToAttackMs` — прямая копия чисел из `sy99_rate_calibration.md` (константы `kRsRefNote=36`, множитель `0.46`, `mult=3.0` для decay/release, `dbFloor=-94.5f`, `5.7f` мс/ед. для Hold Time) с явными пометками в коде "приближённая модель"/"измерено на железе". `EgPlayhead.h` — потокобезопасное состояние (только атомарные поля), пишет MIDI-поток, читает GUI VBlank-тик; в шапке файла явное предупреждение о недопустимости неатомарных полей.

5. **Раскладка Voice-страницы жёстко рассчитана на вертикальный стек элементов.** `VoicePage::resized()` (`Voice.h:1617`) кладёт `element1..4` один под другим через `setBounds`, высота строки `hGrid = (getHeight()-58)/nombreElements`; количество видимых элементов регулируется отдельно (`setNombreElements`, дефолт `nombreElements=1`, обновляется `syncVoiceModeElementLayoutFromRaw` по ELMODE), но топология "столбик, макс. 4" в самой функции `resized()` не параметризована (расчёт `wGrid=(getWidth()-20)*0.7` фиксирован).

6. **Мёртвый/осиротевший код в дереве `Source/`.** Файлы, которые нигде не `#include`-тся ни одним другим файлом в `Source/` (проверено `grep` по всем `*.h`): `Constructeur.h`, `Redraw.h`, `Declarations.h`, `ToggleBar.h`, `labo.h`, `FilterVue copie.h`. Отдельно: `Volume.h` подключён из `Voice.h`, но класс `Volume` нигде не инстанцируется; `VoiceMode.h` подключён из `Voice.h`, но `VoiceModeUtils`/`enum class VoiceMode` нигде не вызываются (при этом внутри `VoicePage` есть свой несовместимый `enum voiceMode` с другой нумерацией).

7. **Незавершённая реверс-инженерия части SysEx-адресов.** Многие оффсеты в `YamahaLmVoiceDump.h` помечены в коде как "typical"/"needs HW verify"; вариант A dump-request хвоста в `Sy99DumpRequest.h` помечен как "SY77 extrapolation, needs hardware verify". Доверие к полям EFSDLV/EFLN/OUTSEL в bulk-парсинге явно ограничено проверкой `elmodeRaw` (например, `efsendBulk8101TrustedForElmodeRaw` истинно только при `elmode==4`).

8. **Слоёная защита библиотечного recall от блокировки MIDI.** Комбинация: флаг `requestSysex`, `sy99AnyLibrarySyncActive()`, `sy99BankClick0040CaptureActive()`, счётчик поколений `sy99BankClick0040FetchGeneration()` (инкремент в `sy99OnInboundSynthNavigation`, устаревшие ответы отбрасываются), echo-guard 300 мс (см. п.3), очередь отложенных запросов (defer, максимум 1 слот), debounce 600 мс и таймер 400 мс после Program Change. В коде — явные комментарии "do not regress" и "Sprint 5.1 regression fix", указывающие на историю багов в этом месте.

9. **Расхождение констант количества голосов.** `DeviceModel::getVoiceCount()` возвращает `128` для SY99 (иначе `64`), тогда как `Sy99DumpRequest.h::kSy99InternalVoiceCount` и `VoicesTableModel.h::kSy99LibraryVoiceSlotCount` равны `64` (банк A–D × 16). Дефолтное устройство в `DeviceModel` — `SY77`, а не `SY99` (требуется явный `setDevice(YamahaDevice::SY99)`).

---

## Единые источники правды

| Факт | Авторитетный файл |
|---|---|
| Цветовая палитра (новая, централизованная) | `Source/Theme.h` |
| Калибровка EG (мс/дБ, Rate→время, PARS) | `sy99_rate_calibration.md` |
| Адреса SysEx-параметров (транскрипция официального MIDI Data Format) | `sy99_param_map.csv` |
| Сырой журнал наблюдений адресов (с маркерами достоверности) | `Source/MIDI_MAP_OBSERVATIONS.md` |
| Справочник параметров + JSON-биндинги (машиночитаемый каталог) | `Source/Sy99MasterCatalog.h`/`.cpp` (данные — `sy99_master_catalog.json`, `sy99_param_bindings.json`) |
| Центральный реестр параметров Common/Mixer в рантайме (адреса, диапазоны, приоритет источника) | `Source/Sy99ParamRegistry.h`/`.cpp` |
| Дорожная карта редизайна UI (этапы, риски, указатели файл:строка) | `PLAN_redesign_migration.md` |
| Бриф агентного конвейера / жёсткие ограничения проекта | `AGENTS.md`, `CLAUDE.md` |
| Чек-лист ручной проверки адресов на железе | `hw_verify_checklist.md` |
| История изменений по версиям (что уже сделано/не собрано) | `CHANGELOG.md` |
