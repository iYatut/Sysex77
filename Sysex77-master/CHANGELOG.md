# Sysex77 — Development Journal
Target: Yamaha SY99 (SY77/TG77 planned)
Stack: JUCE 8.0.12 | VS2022 toolset v143 | Windows x64
Original author: nseaSeb (github.com/nseaSeb/Sysex77)

---

## ✅ СОБРАНО (Release/x64, 0 ошибок, запуск ок 2026-07-01) — ⚠️ ожидает проверки на железе SY99

### v0.3.3(wip) — шарик учитывает PARS (Slope) + откат интерполяции v0.3.2 (13.06.2026)
Причина рассинхрона при Slope≠0: PARS реально меняет скорость огибающей по высоте ноты,
а шарик бежал по референсным временам → при Slope=-7 звук медленнее, шарик обгонял.
- `ADSR.h`: параллельно референсному времени (рисунок кривой) считается МАСШТАБИРОВАННОЕ
  время для шарика: `эфф_рейт = base + RS*0.46*октав_выше_опорной` (модель калибровки).
  Кривая рисуется для опорной ноты, шарик бежит с учётом PARS и сыгранной ноты.
- `ADSR.h`: ОТКАТ v0.3.2 — позиция шарика снова по доле времени сегмента (lerp узлов),
  а не `xForTimeMs`. На лог-оси xForTimeMs гнал шарик к пику слишком рано (высота ≠ громкость).
  Теперь высота шарика = реальная громкость (Y линейна по уровню).
- `WaveEg.h`: `egWave.setRateScaling(slope)` в syncRampSegments.
- ⚠️ Опорная нота (kRsRefNote=36) и коэффициент 0.46 — ПРИБЛИЖЁННЫЕ. Если на железе шарик
  пере/недокомпенсирует или тянет не в ту сторону — подстроить эти два числа по замеру.

### v0.3.2(wip) — фикс рассинхрона шарика по времени (13.06.2026)
Баг: позиция X шарика считалась ЛИНЕЙНОЙ интерполяцией между узлами по доле времени,
а ось времени логарифмическая → внутри сегмента шарик не совпадал с реальным временем
(особенно на медленной атаке — сегмент широкий). По узлам приходил вовремя, по пути врал.
- `ADSR.h`: X шарика = `xForTimeMs(elapsed)` (как гридлайны); Y = точка на отрезке кривой
  при этом X. Теперь шарик и по времени точен, и сидит на кривой.
- Релиз после key-off и след пока не добавлены (следующий подшаг).

### v0.3.1(wip) — редактор следует за элементом синтезатора (13.06.2026)
Было: 4 фиксированных вида Volume EG (editWave1..4); редактор не переключался на элемент,
который правят на синте. Значения всех элементов и так синхронизировались (слайдеры слушают
valueSysexIn), не хватало только переключения видимого вида.
- `EditorPatchDirtyGate.h`: новый колбэк `editorFollowElementVolumeEgCallback(int)`.
- `Voice.h`: `followSynthElementVolumeEg(int)` — прячет все виды элементов, показывает Volume EG нужного.
- `MidiDemo.h`: при входящем кадре AWM Amp EG (block 0x07, NN 0x4F..0x57) элемент берётся из b4
  (00/20/40/60 → E1..E4); при смене элемента дёргается колбэк (на message-потоке, UI безопасно).
- ⚠️ Чистое переключение страницы на синте MIDI НЕ шлёт — редактор следует по ПЕРВОЙ правке
  параметра нового элемента (ровно сценарий «правлю E2 → редактор прыгает на E2»).
- Проверить: на синте перейти на E2, шевельнуть любой рейт/уровень EG → редактор показывает E2.

### v0.3.0(wip) — этап 4+6: VBlank-тик + «шарик»-плейхед (13.06.2026)
- `EgPlayhead.h` (новый): потокобезопасное состояние ноты (atomic note/vel/on/timeMs).
- `MidiDemo.h`: засекаем note-on/off — входящие в `handleIncomingMidiMessage` (MIDI-поток,
  точная метка времени), клики мышью в `handleNoteOn/Off` (без дубля, эхо-guard).
- `ADSR.h`: `VBlankAttachment` (JUCE 8) перерисовывает график по кадрам, пока звучит нота
  (Timer не используем — дрожит). «Шарик» бежит по огибающей; позиция от АБСОЛЮТНОГО времени
  (now − noteOnTime), не накапливается по кадрам. Узлы кривой кэшируются в paint для попадания
  точно на линию. Пока клавиша держится — шарик не уходит за key-off (стоит на сустейне/полке).
- v1 ограничения: один шарик по последней ноте; релиз после key-off и «след» пока не рисуем
  (следующий подшаг). Кэш Path не делаем — кривая из ~6 точек, перерисовка дешёвая.
- Проверить на железе: сыграть ноту → шарик стартует слева и бежит по кривой; отпустить → исчезает.

### v0.2.2(wip) — стартовый уровень огибающей -55 дБ + R1=0 плоская полка (13.06.2026)
По замеру на железе: при R1=0 уровень держится на ~-55 дБ (не -94). Значит атака
начинается с -55 (стартовый уровень EG), а -94 — это цель спада при L2=0.
- `WaveEg.h`: `setStartLevelPct(0)` → `setStartLevelPct(42)` (≈ -55 дБ).
- `ADSR.h`: R1=0 (rateVal==0) рисуется горизонтальной полкой на стартовом уровне,
  а не длинным подъёмом (атаки нет — огибающая стоит на месте до key-off).
- ⚠️ ГИПОТЕЗА по одному замеру (R1=0). Тест «старт -55 vs потолок -55» провести не удалось
  (при R1=50 старт на слух не уловить). Если докажется «потолок» — вернуть start pct=0.

### v0.2.1(wip) — R1 диапазон 0..63 + компактные крутилки (13.06.2026)
- `WaveEg.h`: R1 на элементе 1 больше не обрезан до 62 — теперь 0..63 как у остальных рейтов
  (PAR1 0x50 = 0..63, confidence=hw; прежний `element==1?62` ошибочно скопирован от R2 E1).
  Проверить на железе, что R1=63 на E1 шлётся корректно.
- `WaveEg.h`: крутилки уменьшены (диаметр ≤64 px, отцентрованы в ячейках), график = 82% высоты.
- ПОЯСНЕНИЕ (не баг): почти вертикальная атака при большом R1 — это ВЕРНО. R1=62..63 ≈ 3.7 мс
  (измерено на железе) = почти мгновенно; на лог-оси времени до ~14с такая атака и выглядит вертикальной.
  Видимая наклонная атака появляется при R1≈10..35 (96 мс..14 с).

### v0.2.0(wip) — редизайн Volume EG: full-width график + крутилки + Hold (13.06.2026)
ПЕРВЫЙ ПРОХОД макета — пропорции тюнить по скриншоту после сборки.
- `WaveEg.h`: удалена декоративная клавиатура `keyDraw` и sample-пути `samplePathLeft/Right`.
- График `egWave` растянут на всю ширину сверху (~72% высоты).
- Видимые параметры (R1 R2 R3 R4 RR1 L2 L3 PARS) переведены в крутилки
  (`RotaryHorizontalVerticalDrag` + textbox снизу), выстроены в ряд внизу на месте клавиатуры.
- Кнопка `Hold`: шлёт PAEGMD (b3=0x07,b4=elem,b6=0x4F, val 0/1) через OSC→MIDI мост;
  переключает график первого сегмента R1 ↔ HT и переименовывает подпись R1→HT.
- `ADSR.h`: hold в ramp-графике — мгновенный подъём на пик + линейная полка HT (5.7 мс/ед), затем спады.
- ⚠️ PAEGMD подтверждён лишь на уровне «pdf» (не hw) — проверить байт 0/1 на железе.
- ⚠️ HT использует значение слайдера R1 (адрес 0x50 = «Rate 1 attack/hold») — отдельного адреса HT у AWM нет.
- НЕ собрано. Перед коммитом: закрыть exe → MSBuild Release/x64 → скриншот для подгонки макета.

### v0.1.9(wip) — экранная клавиатура подсвечивается от входящих нот + чистка UI (13.06.2026)
Подтверждено на железе: SY99 шлёт note-on/off, редактор их принимает (этап 0 пройден → этап 6 разблокирован).
- `MidiDemo.h`: в `handleAsyncUpdate` входящие note-on/off заводятся в `keyboardState` →
  нижняя клавиатура (`midiKeyboard`) подсвечивается при игре на синте.
- Эхо-guard `suppressKeyboardEcho`: на время forwarding слушатели `handleNoteOn/Off` не шлют
  ноту обратно в синт (нет петли). Состояние нот в `keyboardState` — фундамент для «шарика».
- `WaveEg.h`: скрыты служебные дубли-слайдеры `AwmR2 E1/E3` (путали в UI; адреса/логика сохранены).
- Примечание: входящие ноты на канале 14; `MidiKeyboardComponent` по умолчанию показывает все каналы.
  Если не подсветится — проверить `setMidiChannelsToDisplay`. `MidiKeyDraw` (полоска под огибающей) —
  декоративная, ноты не отражает by design.
- НЕ собрано в этой среде. Перед коммитом: закрыть exe → MSBuild Release/x64 → сыграть на синте.

### v0.1.8(wip) — график AWM EG: ось дБ + спады ×3 + сетка (13.06.2026)
Файл: `Source/ADSR.h`, ramp-ветка `paint()` (только график `WaveEg`, т.к. `setRampMode(true)` ставит только он).
- Ось УРОВНЯ переведена с линейной на дБ-шкалу: `дБ = -1.5*(63-level)`; низ оси -94.5 дБ (честный минимум SY99).
- Спадовые сегменты R2/R3/R4/RR1 теперь ×3 от `rateValueToAttackMs` (атака R1 ×1) — измерено на железе.
- Добавлена сетка: горизонтали 0/-12/-24/-48/-94 дБ + вертикали 10мс/100мс/1с/10с с подписями.
- HT (hold-режим) в ramp НЕ добавлен намеренно: `WaveEg` ставит `setModeHold(false)` и слайдера HT/PAEGMD не имеет — был бы мёртвый код. HT — для Pan EG / когда выведем переключатель hold.
- Кэш Path (этап 2) отложен до этапа 4 (VBlank): без VBlank выигрыша нет, а инвалидация добавляет риск.
- НЕ собрано в этой среде (нет VS2022/JUCE). Перед коммитом: закрыть Sysex77.exe → MSBuild Release/x64 → проверить график визуально.

## DONE ✅

### v0.1.0 — Windows port + JUCE 8 compatibility (15.05.2026)
- Fixed Mac absolute paths in Sysex77.jucer
  (/Applications/JKnobMan133-mac/ → Ressources/)
- Removed Base64-encoded Mac path from defines attribute
- Created PNG stubs (placeholders):
  Ressources/SwitchFilter.png
  Ressources/FiltreControl.png
  Ressources/ButtonFilter.png
- Added Visual Studio 2022 exporter in Projucer
- Fixed all JUCE 8 API incompatibilities:
  * BinaryData: added OscAfm_png
  * Main.cpp: String(File)→getFullPathName(),
    removed SplashScreen, fixed setIconImage
  * MidiDemo.h: new MIDI device API
    (getAvailableDevices, identifier-based)
  * Controller.h / Config.h / AWMVue.h:
    unique_ptr for XmlDocument::parse
  * BankTableModel / VoicesTableModel:
    make_unique for setHeaderComponent
  * BankTableModel: AlertWindow callback variant
  * Config.h: CallOutBox unique_ptr + move
- First successful build: Sysex77.exe (7.3 MB, Release x64)

### v0.1.1 — Programmatic UI controls (15.05.2026)
- Source/FilterControls.h created (no PNG dependency):
  * FiltreControlLookAndFeel:
    rotary knob, dark gradient, orange arc (#FF8C00),
    glow pointer, soft shadow
  * ButtonFilterLookAndFeel:
    toggle button, 3-ring glow when active,
    dark #1a1a1a inactive state
  * SwitchFilter:
    3-state LP/BP/HP component,
    replaces MidiRadio, keeps getValue() interface,
    orange gradient active segment, pill container
- CommonFilter.h updated:
  * MidiRadio → SwitchFilter for radioFilter1Mode
  * FiltreControlLookAndFeel applied to:
    sliderFq1, sliderFq2, sliderResonnance,
    sliderLfoSens, sliderVelocity
  * ButtonFilterLookAndFeel applied to btFilter2
  * LF objects declared before sliders (correct destruction)
  * Destructor explicitly resets LF pointers
- FilterControls.h added to Sysex77.jucer Filter group

### v0.1.2 — ADSR envelope display for filters (15.05.2026)
- ADSR.h: added 6 helper methods to SADSR class:
  * clearSegments() — reset on element change
  * getSegmentCount()
  * getSegmentLevel(idx) / getSegmentRate(idx)
  * setSegmentLevel(idx,v) / setSegmentRate(idx,v)
- Filter1.h + Filter2.h (identical changes):
  * #include "ADSR.h" + ChangeListener inheritance
  * SADSR egFilter as first private member
  * Constructor: addAndMakeVisible + setModeHold(true)
  * changeListenerCallback(): segment dragged →
    updates all MidiSliders (dontSendNotification)
  * sliderValueChanged(): slider changed →
    setSegmentLevel/Rate + egFilter.repaint()
  * setElementNumber(): clearSegments() then
    6 addSegment() pairs:
    L0/R1, L1/R2, L2/R3, L3/R4, L4/RR1, RL1/RL2
    + setRelease() for RR2
  * resized(): egFilter.setBoundsRelative(0,0,0.65f,0.80f)
    sliders remain as right-side secondary input
- Style: orange gradient (#FF8C00), white hook points
- Build: success, exit code 0

### v0.1.4 — DeviceModel Architecture (15.05.2026)
- Source/DeviceModel.h — new singleton:
  * enum class YamahaDevice { SY77 = 1, TG77 = 2, SY99 = 3 }
  * getVoiceCount() — 128 for SY99, 64 for SY77/TG77
  * hasRAM() — true for all models
  * getWavesXML() — SY99Waves.xml or SY77Waves.xml
  * getSysExDeviceID() — delegates to sysexEngine byte
  * Listener interface with deviceChanged() callback
- Config.h — device selector dropdown connected:
  * comboBoxChanged → DeviceModel::getInstance().setDevice()
    mapping comboModel ID (1/2/3) directly to YamahaDevice
  * Constructor syncs comboModel from DeviceModel after loadParams()
    (dontSendNotification, handles first-run / invalid saved value)
- MidiDemo.h — replaced hardcoded 0x10 device-ID byte:
  * btBulk handler: 0x10 → getSysExDeviceID()
  * comboMod handler: 0x10 → getSysExDeviceID()
- DeviceModel.h registered in Sysex77.jucer Source group
- Build: 0 errors, 0 new warnings

### v0.1.5 — TX echo guard + карта параметров (11.06.2026)
- MidiDemo.h: подавление эхо-петли [TX]x2 — кадры, только что
  принятые ОТ синтезатора (крутилка на SY99), больше не
  переотправляются обратно UI-реакциями:
  * recordIncomingParamFrame() — кольцевой буфер rxGuard
    (адрес b3-b6 + значение b8) принятых кадров
  * sendSysexHardware(): идентичный кадр в течение 500 мс
    отбрасывается с логом "[MIDI] TX suppressed — echo"
  * зеркально к существующему RX-guard (isRecentEcho, 50 мс)
- sy99_param_map.csv (292 параметра из SY99E2.PDF) + сверка с железом:
  Pan EG, AWM EG R1/R2, Effect-блок (нумерация через 2, 14-бит PRM),
  волны LCD = raw+1, пан-паттерны P-n = байт-31, формат дампов
  LM 8101VC / LM 0040VC, checksum = сумма с байта 6
- Новые инструменты: sy99_test_console.html, sy99_dump_inspector.html

### v0.1.7 — калибровка времени EG по железу (13.06.2026)
- Записаны и проанализированы 4 аудиофайла (R1=1..63): измерено время
  атаки AWM Amp EG для каждого значения Rate. Зависимость логарифмическая:
  14.2 с (R1=1) -> ~4 мс (R1=63). См. sy99_rate_calibration.md.
- ADSR.h: rateValueToAttackMs() — калибровочная таблица 0..63;
  ось X графика ramp-режима теперь = реальное время (log-шкала),
  позиция точек совпадает со звучанием на SY99.

### v0.1.6 — Volume EG: правильная огибающая AWM (11.06.2026)
- ADSR.h: новый ramp-режим SADSR (setRampMode/setStartLevelPct):
  стартовая точка прибита к левому краю, rate = длительность рампы
  к следующему уровню (кумулятивно), а не длина "полки"
- WaveEg.h: сегменты перестроены под реальные параметры AWM Amp EG:
  0 -> R1(50) -> max -> R2(51) -> L2(55) -> R3(52) -> L3(56) -> R4(53) -> 0,
  релиз RR1(54); R4=0 рисуется как сустейн на L3
- Скрыты фантомные слайдеры L0/L1/L4/RL1/RL2/RR2 (слали кадры
  с несуществующими адресами b3=0x00)
- Чистка C4456/C4458: bankData (MidiSysex), localUndoManager (Filter2),
  дубли mixerInnerH (Voice), phase (Sy99LibrarySyncEngine), nowMs (VoicesTableModel)

---

## PLANNED 📋

### PRIORITY 1 — Architecture (before new features)
- [ ] SY99-only features toggle (DeviceModel model/count/XML done;
      UI and SysEx wiring still needed):
        - RAM waveforms (sample upload)
        - MIDI Data Recorder (MDR)
        - Waveform Card slot
        - Load correct Waves XML on device change
          (getWavesXML() exists; AWMVue not yet wired)

- [ ] Correct SysEx device ID byte per model:
      Done: MidiDemo btBulk + comboMod handlers
      TODO: audit all 0x10 literals in MidiSysex.h

- [ ] Voice Mode selector (modes 1-10):
      Mode 1:  1 AFM Poly
      Mode 2:  2 AFM Poly
      Mode 3:  4 AFM Mono  (extra memory)
      Mode 4:  1 AWM Poly
      Mode 5:  2 AWM Poly
      Mode 6:  1 AFM + 1 AWM
      Mode 7:  2 AFM + 1 AWM
      Mode 8:  4 AWM Poly  (extra memory)
      Mode 9:  1 AFM + 2 AWM
      Mode 10: 2 AFM + 2 AWM (extra memory)
      Extra memory flag for modes 3, 8, 10
      Dynamic UI: show/hide AFM/AWM element tabs
      AWM element: AFM waveform as source option
      SysEx: Voice Common address 01 00 00

### PRIORITY 2 — Core Missing SysEx
- [ ] Dump Request (F0 43 2n 34 ..):
      requestVoiceBankDump()    — all 64 voices
      requestSingleVoiceDump(n) — current voice
      requestMultiDump()
      requestEffectDump()
      requestSystemDump()
      Set up response listener + parse incoming data

- [ ] Effects Editor (SysEx 08..):
      Insertion Effect: type + parameters
      System Effect: Reverb / Chorus
      EQ parameters
      Effect Bulk send/receive (34 0D..)
      Two effect modulators per voice (MIDI CC/AT/vel)

### PRIORITY 3 — Standard MIDI (missing entirely)
- [ ] Program Change (patch switching)
- [ ] Bank Select (CC 0 / CC 32)
- [ ] Pitch Bend
- [ ] Channel Aftertouch
- [ ] CC 7 (Volume), CC 10 (Pan),
      CC 11 (Expression), CC 64 (Sustain)

### PRIORITY 4 — SY99 Exclusive
- [ ] PCM Sample Transfer:
      Waveform upload to RAM (SysEx 34 20-27..)
      Sample mapping (key range, loop type)
      Internal waveform set selection
- [ ] MIDI Data Recorder (MDR) support
- [ ] WaveBlade / Waveform Card integration

### PRIORITY 5 — UI Modernization
- [ ] Custom LookAndFeel for entire app
- [ ] Resizable window
- [ ] Animated envelope curves
- [ ] Dark theme polish (better fonts, spacing)

---

## KNOWN ISSUES 🐛
- PNG stubs in Ressources/ are placeholders
  (real graphics need JKnobMan export or keep programmatic)
- Projucer shows warning on save (non-blocking, safe to ignore)
- btMulti button disabled — Multi mode not implemented
- btSeq button disabled — Sequencer not implemented
- SysEx audit: 4 implemented / 19 partial / 25 missing
  out of 48 total SY99 commands

---

## AUDIT SUMMARY (15.05.2026)
Based on official Yamaha SY99 MIDI Data Format (SY99E2.PDF)
Total SysEx commands: 48
  Implemented:  4
  Partial:     19
  Missing:     25
Critical gaps: Dump Request, Effects, Multi mode,
               Sample Transfer, Program Change

---

## GIT STRATEGY
Branches:
  main     — stable builds only
  dev      — integration
  feature/ — one branch per feature

Tags: v0.1.0-windows, v0.2.0, etc.

## RELEASE HISTORY
  v0.1.4 — 15.05.2026 — DeviceModel singleton + Config wiring
  v0.1.2 — 15.05.2026 — ADSR filter envelopes
  v0.1.1 — 15.05.2026 — programmatic FilterControls
  v0.1.0 — 15.05.2026 — first Windows build (JUCE 8 port)
