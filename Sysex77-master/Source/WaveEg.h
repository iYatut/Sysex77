/*
  ==============================================================================

    WaveEg.h
    Created: 10 Feb 2019 11:27:36am
    Author:  Sébastien Portrait

  ==============================================================================
*/

#pragma once
#include "ADSR.h"

class WaveEg    : public ElementComponent, public TextButton::Listener, Slider::Listener, public ChangeListener, public Value::Listener
{
public:
    WaveEg()
    {
        addAndMakeVisible(labelSlope);
        labelSlope.setJustificationType(Justification::centred);
        labelSlope.attachToComponent(&sliderSlope, false);

        sliderSlope.setRangeAndRound(-7, 7, 0);
        sliderSlope.setPopupDisplayEnabled(true, true, this);
        addAndMakeVisible(sliderSlope);
        sliderSlope.addListener(this);

        // Кнопка Hold: переключает первый сегмент AWM Amp EG R1 ↔ HT (PAEGMD, b6=0x4F).
        addAndMakeVisible(holdButton);
        holdButton.setClickingTogglesState(true);
        holdButton.addListener(this);
        if (! oscSender.connect("127.0.0.1", 9001))
            Logger::writeToLog("WaveEg: OSC connect 9001 failed");

        addAndMakeVisible(sliderL0);
        addAndMakeVisible(sliderL1);
        addAndMakeVisible(sliderL2);
        addAndMakeVisible(sliderL3);
        addAndMakeVisible(sliderL4);
        addAndMakeVisible(sliderRL1);
        addAndMakeVisible(sliderRL2);
        addAndMakeVisible(sliderR1);
        addAndMakeVisible(sliderR2);
        addAndMakeVisible(sliderR3);
        addAndMakeVisible(sliderR4);
        addAndMakeVisible(sliderRR1);
        addAndMakeVisible(sliderRR2);

        addAndMakeVisible(labelL0);
        addAndMakeVisible(labelL1);
        addAndMakeVisible(labelL2);
        addAndMakeVisible(labelL3);
        addAndMakeVisible(labelL4);
        addAndMakeVisible(labelRL1);
        addAndMakeVisible(labelRL2);
        addAndMakeVisible(labelR1);
        addAndMakeVisible(labelR2);
        addAndMakeVisible(labelR3);
        addAndMakeVisible(labelR4);
        addAndMakeVisible(labelRR1);
        addAndMakeVisible(labelRR2);
        labelL0.attachToComponent (&sliderL0,  false);
        labelL1.attachToComponent (&sliderL1,  false);
        labelL2.attachToComponent (&sliderL2,  false);
        labelL3.attachToComponent (&sliderL3,  false);
        labelL4.attachToComponent (&sliderL4,  false);
        labelRL1.attachToComponent(&sliderRL1, false);
        labelRL2.attachToComponent(&sliderRL2, false);
        labelR1.attachToComponent (&sliderR1,  false);
        labelR2.attachToComponent (&sliderR2,  false);
        labelR3.attachToComponent (&sliderR3,  false);
        labelR4.attachToComponent (&sliderR4,  false);
        labelRR1.attachToComponent(&sliderRR1, false);
        labelRR2.attachToComponent(&sliderRR2, false);

        // У AWM Amplitude EG (SY99) НЕТ параметров L0/L1/L4/RL1/RL2/RR2 —
        // эти слайдеры слали кадры в несуществующие адреса (b3=0x00). Скрываем.
        // ВНИМАНИЕ (бэклог §9.4): им НЕ вызывается setMidiSysex() — если вернуть
        // setVisible(true) без инициализации адреса, первый поворот отправит
        // мусорный кадр (нулевой sysexData). Перед разблокировкой задать адрес.
        sliderL0.setVisible(false);   labelL0.setVisible(false);
        sliderL1.setVisible(false);   labelL1.setVisible(false);
        sliderL4.setVisible(false);   labelL4.setVisible(false);
        sliderRL1.setVisible(false);  labelRL1.setVisible(false);
        sliderRL2.setVisible(false);  labelRL2.setVisible(false);
        sliderRR2.setVisible(false);  labelRR2.setVisible(false);

        addAndMakeVisible(egWave);
        egWave.addChangeListener(this);
        egWave.setModeHold(false);
        egWave.setRampMode(true);     // правильная семантика: 0 → R1 → max → R2 → L2 → R3 → L3 → R4 → 0; RR1 = релиз
        egWave.setKeyOffSegment(4);
        egWave.setName("EG AWM Vol");

        // AWM EG R2 E1/E3 — addresses differ between elements so can't use standard
        // element-offset formula; two separate sliders with hardcoded per-element addresses.
        addAndMakeVisible(sliderAwmR2E1);
        labelAwmR2E1.attachToComponent(&sliderAwmR2E1, false);
        sliderAwmR2E1.setRangeAndRound(0, 62, 0);   // E1: display = raw-1 so max raw = 63 → display 62
        sliderAwmR2E1.setPopupDisplayEnabled(true, true, this);

        addAndMakeVisible(sliderAwmR2E3);
        labelAwmR2E3.attachToComponent(&sliderAwmR2E3, false);
        sliderAwmR2E3.setRangeAndRound(0, 63, 0);   // E3: direct encoding
        sliderAwmR2E3.setPopupDisplayEnabled(true, true, this);

        // AwmR2 E1/E3 — служебные дубли адреса R2 для элементов E1/E3 (адрес на железе
        // не выводится из формулы смещения). Путали в UI как «осиротевшие» крутилки —
        // скрываем. Логика/адреса сохранены, можно вернуть setVisible(true) при отладке.
        sliderAwmR2E1.setVisible(false);  labelAwmR2E1.setVisible(false);
        sliderAwmR2E3.setVisible(false);  labelAwmR2E3.setVisible(false);

        // Видимые параметры EG — единый стиль «крутилка» с подписью значения под ней.
        for (MidiSlider* s : { &sliderR1, &sliderR2, &sliderR3, &sliderR4, &sliderRR1,
                               &sliderL2, &sliderL3, &sliderSlope })
        {
            s->setSliderStyle(Slider::SliderStyle::RotaryHorizontalVerticalDrag);
            s->setTextBoxStyle(Slider::TextBoxBelow, false, 48, 16);
            s->setColour(Slider::textBoxOutlineColourId, Colours::transparentBlack);
            s->setColour(Slider::rotarySliderFillColourId, Colours::darkorange);
        }
    }

    ~WaveEg()
    {
        sliderSlope.removeListener(this);
        sliderL0.getValueObject().removeListener(this);
        sliderL1.getValueObject().removeListener(this);
        sliderL2.getValueObject().removeListener(this);
        sliderL3.getValueObject().removeListener(this);
        sliderL4.getValueObject().removeListener(this);
        sliderRL1.getValueObject().removeListener(this);
        sliderRL2.getValueObject().removeListener(this);
        sliderR1.getValueObject().removeListener(this);
        sliderR2.getValueObject().removeListener(this);
        sliderR3.getValueObject().removeListener(this);
        sliderR4.getValueObject().removeListener(this);
        sliderRR1.getValueObject().removeListener(this);
        sliderRR2.getValueObject().removeListener(this);
    }

    void changeListenerCallback(ChangeBroadcaster* source) override
    {
        // Ramp-режим: хуки на графике скрыты, редактирование только слайдерами,
        // поэтому обратная синхронизация график→слайдеры не нужна.
        ignoreUnused(source);
    }

    void sliderValueChanged(Slider* slider) override
    {
        if (isUpdating) return;

        if (slider == &sliderSlope)
            resized();

        if (egWave.getSegmentCount() >= 5)
        {
            isUpdating = true;
            syncRampSegments();
            egWave.repaint();
            isUpdating = false;
        }
    }

    // Реальная огибающая AWM Amplitude EG:
    //   точка старта 0 (якорь) → R1 → max → R2 → L2 → R3 → L3 → R4 → 0 | keyoff | RR1 → 0
    void syncRampSegments()
    {
        auto toPctL = [](double v) { return (int)(v * 100.0 / 63.0); };
        // SY99 rate: БОЛЬШЕ значение = БЫСТРЕЕ (рампа короче). ratePct = скорость 0..100 (прямое отображение).
        auto rateSpeed = [](double v) { return (int)(v * 100.0 / 63.0); };
        // Старт огибающей ≈ -55 дБ (измерено на железе: при R1=0 уровень стоит на -55,
        // т.е. атака начинается с -55, а не с тишины -94). pct=42 → -94.5*(1-0.42) ≈ -54.8 дБ.
        // Гипотеза по одному замеру (R1=0); если тест докажет «потолок», вернуть 0.
        egWave.setStartLevelPct(42);
        egWave.setRateScaling((int) sliderSlope.getValue());   // PARS → скорость шарика по ноте
        egWave.setSegmentRate (0, rateSpeed(sliderR1.getValue()));  egWave.setSegmentLevel(0, 100);                              // атака до максимума
        egWave.setSegmentRate (1, rateSpeed(sliderR2.getValue()));  egWave.setSegmentLevel(1, toPctL(sliderL2.getValue()));      // спад до L2
        egWave.setSegmentRate (2, rateSpeed(sliderR3.getValue()));  egWave.setSegmentLevel(2, toPctL(sliderL3.getValue()));      // до L3
        const bool sustainAtL3 = (sliderR4.getValue() < 0.5);      // R4=0: затухания нет, сустейн на L3
        egWave.setSegmentRate (3, rateSpeed(sliderR4.getValue()));
        egWave.setSegmentLevel(3, sustainAtL3 ? toPctL(sliderL3.getValue()) : 0);                                               // затухание (key on)
        egWave.setSegmentRate (4, rateSpeed(sliderRR1.getValue())); egWave.setSegmentLevel(4, 0);                                // релиз после key off
    }

    void syncSegmentsFromSliders()
    {
        if (egWave.getSegmentCount() < 5) return;
        isUpdating = true;
        syncRampSegments();
        isUpdating = false;
    }

    void visibilityChanged() override
    {
        if (!isVisible()) return;
        juce::MessageManager::callAsync([this]()
        {
            if (!isVisible()) return;
            syncSegmentsFromSliders();
            egWave.setBounds(0, 0,
                (int)(getWidth()  * 0.65f),
                (int)(getHeight() * 0.80f));
            egWave.resized();
            egWave.repaint();
        });
    }

    void valueChanged(Value& /*v*/) override
    {
        if (isUpdating) return;
        syncSegmentsFromSliders();
        egWave.repaint();
    }

    void setElementNumber(int element, UndoManager& um) override
    {
        Logger::writeToLog("WaveEg setElement");
        egWave.clearSegments();

        // Legacy template (b3=0x00) preserved only for slope/levels that have no
        // confirmed manual address. Rate sliders below are remapped to the AWM
        // Amp EG block (b3=0x07, NN=0x50..0x54 per sy99_sysex_complete.md / Group 0x07).
        int sysexdata[9]  = { 0x43, 0x10, 0x34, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };
        int sysexdata2[9] = { 0x43, 0x10, 0x34, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00 };

        int elemOffset = 0;
        if      (element == 2) elemOffset = 0x20;
        else if (element == 3) elemOffset = 0x40;
        else if (element == 4) elemOffset = 0x60;
        sysexdata[4]  = elemOffset;
        sysexdata2[4] = elemOffset;
        currentElemOffset = elemOffset;   // для кнопки Hold (PAEGMD)

        String e = String(element);
        sliderSlope.getValueObject().referTo(valueTreeVoice.getPropertyAsValue("EGAWMVOL_SLOPE_E" + e, &um));
        sliderL0.getValueObject().referTo  (valueTreeVoice.getPropertyAsValue("EGAWMVOL_L0_E"   + e, &um));
        sliderL1.getValueObject().referTo  (valueTreeVoice.getPropertyAsValue("EGAWMVOL_L1_E"   + e, &um));
        sliderL2.getValueObject().referTo  (valueTreeVoice.getPropertyAsValue("EGAWMVOL_L2_E"   + e, &um));
        sliderL3.getValueObject().referTo  (valueTreeVoice.getPropertyAsValue("EGAWMVOL_L3_E"   + e, &um));
        sliderL4.getValueObject().referTo  (valueTreeVoice.getPropertyAsValue("EGAWMVOL_L4_E"   + e, &um));
        sliderRL1.getValueObject().referTo (valueTreeVoice.getPropertyAsValue("EGAWMVOL_RL1_E"  + e, &um));
        sliderRL2.getValueObject().referTo (valueTreeVoice.getPropertyAsValue("EGAWMVOL_RL2_E"  + e, &um));
        sliderR1.getValueObject().referTo  (valueTreeVoice.getPropertyAsValue("EGAWMVOL_R1_E"   + e, &um));
        sliderR2.getValueObject().referTo  (valueTreeVoice.getPropertyAsValue("EGAWMVOL_R2_E"   + e, &um));
        sliderR3.getValueObject().referTo  (valueTreeVoice.getPropertyAsValue("EGAWMVOL_R3_E"   + e, &um));
        sliderR4.getValueObject().referTo  (valueTreeVoice.getPropertyAsValue("EGAWMVOL_R4_E"   + e, &um));
        sliderRR1.getValueObject().referTo (valueTreeVoice.getPropertyAsValue("EGAWMVOL_RR1_E"  + e, &um));
        sliderRR2.getValueObject().referTo (valueTreeVoice.getPropertyAsValue("EGAWMVOL_RR2_E"  + e, &um));

        // sliderSlope → PARS / Amp EG Rate Scaling (0x07, NN=0x57). UI range -7..+7
        // (set in constructor). Byte encoding for PARS likely two's-complement; pending HW check.
        int sysexSlope[9] = { 0x43, 0x10, 0x34, 0x07, elemOffset, 0x00, 0x57, 0x00, 0 };
        sliderSlope.setMidiSysex(sysexSlope);

        auto toPctL = [](double val) { return (int)(val * 100.0 / 63.0); };
        // rate как скорость: больше значение = быстрее (рампа короче) — прямое отображение
        auto toPctR = [](double val) { return (int)(val * 100.0 / 63.0); };
        ignoreUnused(sysexdata, sysexdata2);

        // RAMP-сегменты (реальные параметры AWM Amp EG, b3=0x07):
        // старт 0 → R1(0x50) → max → R2(0x51) → L2(0x55) → R3(0x52) → L3(0x56) → R4(0x53) → 0 | RR1(0x54) релиз.
        // Хуки скрыты, dummy-адрес уровней никогда не отправляется.
        int sysexDummy[9] = { 0x43, 0x10, 0x34, 0x7F, 0x00, 0x00, 0x7F, 0x00, 0 };

        int sysexR1[9] = { 0x43, 0x10, 0x34, 0x07, elemOffset, 0x00, 0x50, 0x00, 0 };
        sliderR1.setMidiSysex(sysexR1);
        // PAR1 (0x50) = 0..63 для всех элементов (карта параметров, confidence=hw).
        // Прежний костыль (element==1 ? 62) — ошибочно скопирован от R2 E1 (там display=raw-1),
        // к R1 не относится. Проверить на железе, что R1=63 на E1 шлётся корректно.
        sliderR1.setRangeAndRound(0, 63, 0);
        egWave.addSegment(100, toPctR(sliderR1.getValue()), String (CharPointer_UTF8 ("R1\xe2\x86\x92max")), 63, sysexR1, 63, sysexDummy);

        int sysexR2[9] = { 0x43, 0x10, 0x34, 0x07, elemOffset, 0x00, 0x51, 0x00, 0 };
        sliderR2.setMidiSysex(sysexR2);    sliderR2.setRangeAndRound(0, 63, 0);
        int sysexL2[9] = { 0x43, 0x10, 0x34, 0x07, elemOffset, 0x00, 0x55, 0x00, 0 };
        sliderL2.setMidiSysex(sysexL2);    sliderL2.setRangeAndRound(0, 63, 0);
        egWave.addSegment(toPctL(sliderL2.getValue()), toPctR(sliderR2.getValue()), String (CharPointer_UTF8 ("R2\xe2\x86\x92L2")), 63, sysexR2, 63, sysexL2);

        int sysexR3[9] = { 0x43, 0x10, 0x34, 0x07, elemOffset, 0x00, 0x52, 0x00, 0 };
        sliderR3.setMidiSysex(sysexR3);    sliderR3.setRangeAndRound(0, 63, 0);
        int sysexL3[9] = { 0x43, 0x10, 0x34, 0x07, elemOffset, 0x00, 0x56, 0x00, 0 };
        sliderL3.setMidiSysex(sysexL3);    sliderL3.setRangeAndRound(0, 63, 0);
        egWave.addSegment(toPctL(sliderL3.getValue()), toPctR(sliderR3.getValue()), String (CharPointer_UTF8 ("R3\xe2\x86\x92L3")), 63, sysexR3, 63, sysexL3);

        int sysexR4[9] = { 0x43, 0x10, 0x34, 0x07, elemOffset, 0x00, 0x53, 0x00, 0 };
        sliderR4.setMidiSysex(sysexR4);    sliderR4.setRangeAndRound(0, 63, 0);
        egWave.addSegment(0, toPctR(sliderR4.getValue()), String (CharPointer_UTF8 ("R4\xe2\x86\x92""0")), 63, sysexR4, 63, sysexDummy);

        int sysexRR1[9] = { 0x43, 0x10, 0x34, 0x07, elemOffset, 0x00, 0x54, 0x00, 0 };
        sliderRR1.setMidiSysex(sysexRR1);  sliderRR1.setRangeAndRound(0, 63, 0);
        egWave.addSegment(0, toPctR(sliderRR1.getValue()), "RR1 release", 63, sysexRR1, 63, sysexDummy);

        egWave.setRampMode(true);   // повторно: addSegment должен скрыть новые хуки
        egWave.repaint();

        // AWM EG R2 E1 — confirmed: b3=0x07, b4=0x00, b6=0x50; range 0..62 (display=raw-1)
        // AWM EG R2 E3 — confirmed: b3=0x07, b4=0x40, b6=0x51; range 0..63 direct
        // Addresses are not derivable from the standard element-offset formula, hence hardcoded.
        int sysexAwmR2E1[9] = { 0x43, 0x10, 0x34, 0x07, 0x00, 0x00, 0x50, 0x00, 0 };
        sliderAwmR2E1.setMidiSysex(sysexAwmR2E1);
        sliderAwmR2E1.setRangeAndRound(0, 62, 0);

        int sysexAwmR2E3[9] = { 0x43, 0x10, 0x34, 0x07, 0x40, 0x00, 0x51, 0x00, 0 };
        sliderAwmR2E3.setMidiSysex(sysexAwmR2E3);
        sliderAwmR2E3.setRangeAndRound(0, 63, 0);

        // Register Value listeners AFTER referTo()
        sliderL0.getValueObject().addListener(this);
        sliderL1.getValueObject().addListener(this);
        sliderL2.getValueObject().addListener(this);
        sliderL3.getValueObject().addListener(this);
        sliderL4.getValueObject().addListener(this);
        sliderRL1.getValueObject().addListener(this);
        sliderRL2.getValueObject().addListener(this);
        sliderR1.getValueObject().addListener(this);
        sliderR2.getValueObject().addListener(this);
        sliderR3.getValueObject().addListener(this);
        sliderR4.getValueObject().addListener(this);
        sliderRR1.getValueObject().addListener(this);
        sliderRR2.getValueObject().addListener(this);
    }

    void paint(Graphics& g) override
    {
        g.fillAll(getLookAndFeel().findColour(ResizableWindow::backgroundColourId));
        DBG("WaveEg bounds: " + String(getWidth()) + "x" + String(getHeight())
            + "  egWave: " + egWave.getBounds().toString());
    }

    void buttonClicked(Button* button) override
    {
        if (button == &holdButton)
        {
            holdActive = holdButton.getToggleState();
            sendPaegmd(holdActive);             // PAEGMD 0/1 на железо (b6=0x4F)
            egWave.setRampHold(holdActive);     // график: первый сегмент = полка HT
            updateHoldLabels();
            egWave.repaint();
            return;
        }
        setVisible(false);
    }

    // PAEGMD (Amp EG mode normal/hold) — b3=0x07, b4=elemOffset, b6=0x4F, val 0/1.
    // Отправка тем же OSC→MIDI мостом, что и слайдеры ("/SYSEX" + 9 байт).
    void sendPaegmd(bool holdOn)
    {
        const uint8 f[9] = { 0x43, 0x10, 0x34, 0x07, (uint8) currentElemOffset,
                             0x00, 0x4F, 0x00, (uint8)(holdOn ? 1 : 0) };
        oscSender.send("/SYSEX", (uint8) f[0], f[1], f[2], f[3], f[4], f[5], f[6], f[7], f[8]);
    }

    void updateHoldLabels()
    {
        labelR1.setText(holdActive ? "HT" : "R1", dontSendNotification);
        holdButton.setButtonText(holdActive ? "Hold ON" : "Hold");
    }

    void resized() override
    {
        const int w = getWidth();
        const int h = getHeight();

        // График — на всю ширину сверху, занимает бОльшую часть высоты.
        const int graphH = (int)(h * 0.82f);
        egWave.setBounds(0, 0, w, graphH);
        egWave.resized();
        egWave.repaint();

        // Компактный ряд крутилок внизу: 8 параметров + кнопка Hold = 9 ячеек.
        // Крутилки заметно меньше ячейки и отцентрованы — график визуально доминирует.
        const int rowY   = graphH + 12;             // место сверху под подписи
        const int cells  = 9;
        const int gap    = 6;
        const int cellW  = (w - gap * (cells + 1)) / cells;
        const int knobD  = jlimit(40, 64, cellW);   // диаметр крутилки (меньше ячейки)
        const int knobH  = knobD + 16;              // + textbox со значением снизу

        int x = gap;
        auto place = [&](Component& c)
        {
            c.setBounds(x + (cellW - knobD) / 2, rowY, knobD, knobH);
            x += cellW + gap;
        };
        // Порядок по ходу огибающей: рейт рядом с уровнем, к которому он ведёт.
        // R1(атака→макс) | R2→L2 | R3→L3 | R4(→0) | RR1(релиз) | PARS(Slope)
        place(sliderR1);
        place(sliderR2); place(sliderL2);
        place(sliderR3); place(sliderL3);
        place(sliderR4);
        place(sliderRR1);
        place(sliderSlope);

        // Кнопка Hold — последняя ячейка, по центру по высоте крутилки.
        holdButton.setBounds(x, rowY + (knobD - 26) / 2, cellW, 26);
    }

private:
    bool isUpdating = false;
    SADSR egWave;

    // Hold (PAEGMD): переключает первый сегмент R1 ↔ HT.
    TextButton holdButton { "Hold" };
    OSCSender  oscSender;
    int  currentElemOffset = 0;
    bool holdActive = false;

    Label      labelSlope {"test", "Slope"};
    MidiSlider  sliderSlope;

    Label labelL0  {"", "L0"};
    Label labelL1  {"", "L1"};
    Label labelL2  {"", "L2"};
    Label labelL3  {"", "L3"};
    Label labelL4  {"", "L4"};
    Label labelRL1 {"", "RL1"};
    Label labelRL2 {"", "RL2"};

    Label labelR1  {"", "R1"};
    Label labelR2  {"", "R2"};
    Label labelR3  {"", "R3"};
    Label labelR4  {"", "R4"};
    Label labelRR1 {"", "RR1"};
    Label labelRR2 {"", "RR2"};

    MidiSlider sliderL0;
    MidiSlider sliderL1;
    MidiSlider sliderL2;
    MidiSlider sliderL3;
    MidiSlider sliderL4;
    MidiSlider sliderRL1;
    MidiSlider sliderRL2;

    MidiSlider sliderR1;
    MidiSlider sliderR2;
    MidiSlider sliderR3;
    MidiSlider sliderR4;
    MidiSlider sliderRR1;
    MidiSlider sliderRR2;

    // AWM EG R2 E1/E3 — confirmed addresses differ per element (not formula-derivable)
    MidiSlider sliderAwmR2E1;
    MidiSlider sliderAwmR2E3;
    Label      labelAwmR2E1 {"", "AwmR2 E1"};
    Label      labelAwmR2E3 {"", "AwmR2 E3"};

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (WaveEg)
};
