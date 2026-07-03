/*
  ==============================================================================

    ModMatrixPanel.h
    Фаза 5 — Drag-to-modulate (редизайн UI SY99).

    Оверлей Voice-Common мод-матрицы: полоса чипов-источников (MIDI-контроллеры)
    сверху + 7 целевых крутилок снизу. Перетаскивание чипа на крутилку пишет
    соответствующий assign-параметр SY99 (PMASN/COASN/…) и показывает мод-кольцо
    цветом источника; вращение крутилки правит range (PMRNG/CORNG/…) — глубину.

    Самодостаточен: не reparent'ит хрупкие commonPanel-контролы (§7.3 плана),
    а держит СВОИ MidiSlider/MidiCombo, настроенные на те же Voice-Common адреса.
    Приём входящего SysEx работает штатно (MidiSlider/MidiCombo слушают
    valueSysexIn), исходящий — на жест пользователя (drag крутилки / drop чипа).

    Дизайн-эталон: mockup_common_editor.html. Палитра: Source/Theme.h.
    Адреса Voice-Common: Sy99ParamRegistry.cpp (02 00 00 NN), формат пакета —
    { 0x43, engine, 0x34, 0x02, 0x00, 0x00, NN, 0x00, value } (см. Voice.h).

  ==============================================================================
*/

#pragma once
#include "../JuceLibraryCode/JuceHeader.h"
#include "Theme.h"
#include "MidiObjects.h"
#include "FilterControls.h"


//==============================================================================
// Источник модуляции SY99 = «device assign» = номер MIDI-контроллера (0..121).
//
// §1.2 CLAUDE.md — числа не выдумывать: подтверждён дампом только AfterTouch=121
// (sy99_param_map.csv: «Pitch Mod device assign (121=AT)»). Остальные — стандартные
// номера MIDI-контроллеров (правдоподобны, но помечены verified=false); выверить
// захватом с железа перед тестом (см. hw_verify_checklist): выставить источник в
// Voice Common на SY99, прочитать байт по адресу 02 00 00 2A.
//==============================================================================
struct ModSource
{
    const char*  name;
    int          asn;      // значение assign-параметра (номер контроллера)
    juce::uint32 colour;   // цвет чипа/кольца (Theme::*)
    bool         verified; // число ASN подтверждено дампом с железа
};


//==============================================================================
// ModMatrixPanel
//==============================================================================
class ModMatrixPanel : public juce::Component,
                       public juce::DragAndDropContainer
{
public:
    //── Таблица источников (MIDI-контроллеры) ─────────────────────────────────
    // Non-assign (0) и AfterTouch (121) — надёжны; Mod Wheel/Breath/Foot — стандартные
    // MIDI CC, сверить с железа. Порядок = порядок чипов слева направо.
    static constexpr int kNumSources = 5;
    const ModSource sources[kNumSources] =
    {
        { "Non-assign",  0, Theme::dim.getARGB(),    true  },
        { "Mod Wheel",   1, Theme::purple.getARGB(), false },
        { "Breath",      2, Theme::green.getARGB(),  false },
        { "Foot",        4, Theme::cyan.getARGB(),   false },
        { "AfterTouch", 121, Theme::pink.getARGB(),  true  },
    };

    //── Определение цели (Voice-Common пара assign/range) ─────────────────────
    struct TargetDef { const char* name; juce::uint8 asnNN; juce::uint8 rngNN; };
    static constexpr int kNumTargets = 7;
    const TargetDef targetDefs[kNumTargets] =
    {
        { "Pitch",      0x2A, 0x2B },
        { "Amplitude",  0x2C, 0x2D },
        { "Filter",     0x2E, 0x2F },
        { "Pan Level",  0x30, 0x31 }, // только Multi — параметр реален, эффект в Multi-режиме
        { "Cutoff",     0x32, 0x33 },
        { "Pan Bias",   0x34, 0x35 }, // только Multi (см. выше)
        { "EG Bias",    0x36, 0x37 },
    };

    // Range по умолчанию при дропе: заметная, но не крайняя глубина (0..127).
    static constexpr int kDefaultRange = 64;

    std::function<void()> onClose;  // вызывается по кнопке ✕

    //==========================================================================
    ModMatrixPanel()
    {
        titleLabel.setText ("MODULATION MATRIX", juce::dontSendNotification);
        titleLabel.setJustificationType (juce::Justification::centredLeft);
        titleLabel.setColour (juce::Label::textColourId, Theme::text);
        titleLabel.setFont (juce::Font (15.0f, juce::Font::bold));
        addAndMakeVisible (titleLabel);

        hintLabel.setText (juce::String (juce::CharPointer_UTF8 (
                               "Drag a source onto a knob to assign  \xc2\xb7  turn the knob to set range")),
                           juce::dontSendNotification);
        hintLabel.setJustificationType (juce::Justification::centredLeft);
        hintLabel.setColour (juce::Label::textColourId, Theme::dim);
        hintLabel.setFont (juce::Font (11.0f));
        addAndMakeVisible (hintLabel);

        closeButton.setLookAndFeel (&buttonLaf);
        closeButton.setButtonText (juce::String (juce::CharPointer_UTF8 ("\xe2\x9c\x95")));
        closeButton.onClick = [this] { if (onClose) onClose(); };
        addAndMakeVisible (closeButton);

        for (int i = 0; i < kNumSources; ++i)
        {
            auto* chip = chips.add (new SourceChip (i, sources[i]));
            addAndMakeVisible (chip);
        }
    }

    ~ModMatrixPanel() override
    {
        closeButton.setLookAndFeel (nullptr);
    }

    //── Однократная привязка к SysEx-адресам (engine из Voice) ────────────────
    void configure (juce::uint8 engine)
    {
        for (int i = 0; i < kNumTargets; ++i)
        {
            auto* t = targets.add (new ModTarget (*this, targetDefs[i], engine));
            addAndMakeVisible (t);
        }
        resized();
    }

    //── Сопоставить входящее состояние (после дампа/показа оверлея) ────────────
    void refreshFromState()
    {
        for (auto* t : targets)
            t->refreshRing (*this);
    }

    //── Найти источник по значению ASN (для окраски кольца из входящего SysEx) ─
    const ModSource* findSourceByAsn (int asn) const
    {
        for (int i = 0; i < kNumSources; ++i)
            if (sources[i].asn == asn)
                return &sources[i];
        return nullptr;
    }

    //==========================================================================
    void paint (juce::Graphics& g) override
    {
        g.fillAll (Theme::bg.withAlpha (0.97f));      // затемняющий оверлей-фон
        auto b = getLocalBounds().toFloat().reduced (1.0f);
        g.setColour (Theme::panel);
        g.fillRoundedRectangle (b, 8.0f);
        g.setColour (Theme::line);
        g.drawRoundedRectangle (b, 8.0f, 1.0f);

        // Разделитель под полосой источников.
        g.setColour (Theme::line);
        g.drawLine ((float) pad, (float) sourcesBottomY,
                    (float) (getWidth() - pad), (float) sourcesBottomY, 1.0f);
    }

    void resized() override
    {
        auto area = getLocalBounds().reduced (pad);

        auto header = area.removeFromTop (26);
        closeButton.setBounds (header.removeFromRight (26));
        titleLabel.setBounds (header.removeFromLeft (220));
        hintLabel.setBounds (header);

        area.removeFromTop (8);

        // Полоса чипов-источников.
        auto chipRow = area.removeFromTop (30);
        int cx = chipRow.getX();
        for (auto* chip : chips)
        {
            const int w = chip->preferredWidth();
            chip->setBounds (cx, chipRow.getY(), w, chipRow.getHeight());
            cx += w + 8;
        }
        sourcesBottomY = chipRow.getBottom() + 8;

        area.removeFromTop (16);

        // Сетка целей: 4 колонки.
        if (! targets.isEmpty())
        {
            const int cols = 4;
            const int gap  = 10;
            const int cellW = (area.getWidth() - gap * (cols - 1)) / cols;
            const int cellH = 104;
            for (int i = 0; i < targets.size(); ++i)
            {
                const int r = i / cols, c = i % cols;
                targets[i]->setBounds (area.getX() + c * (cellW + gap),
                                       area.getY() + r * (cellH + gap),
                                       cellW, cellH);
            }
        }
    }

private:
    //==========================================================================
    // Чип-источник — перетаскиваемый ярлык MIDI-контроллера.
    //==========================================================================
    class SourceChip : public juce::Component
    {
    public:
        SourceChip (int idx, const ModSource& src) : index (idx), source (src)
        {
            setMouseCursor (juce::MouseCursor::DraggingHandCursor);
        }

        int preferredWidth() const
        {
            return juce::jmax (72, juce::Font (12.0f, juce::Font::bold)
                                       .getStringWidth (source.name) + 26);
        }

        void paint (juce::Graphics& g) override
        {
            auto b = getLocalBounds().toFloat().reduced (1.0f);
            const juce::Colour col (source.colour);
            const bool nonAssign = (source.asn == 0);

            g.setColour (nonAssign ? Theme::raised : col.withAlpha (0.22f));
            g.fillRoundedRectangle (b, 6.0f);
            g.setColour (nonAssign ? Theme::line : col.withAlpha (0.9f));
            g.drawRoundedRectangle (b, 6.0f, 1.2f);

            if (! nonAssign)
            {
                g.setColour (col);
                g.fillEllipse (b.getX() + 7.0f, b.getCentreY() - 3.0f, 6.0f, 6.0f);
            }

            g.setColour (nonAssign ? Theme::dim : Theme::text);
            g.setFont (juce::Font (12.0f, juce::Font::bold));
            g.drawText (source.name, getLocalBounds().withTrimmedLeft (nonAssign ? 8 : 18),
                        juce::Justification::centredLeft, true);
        }

        void mouseDrag (const juce::MouseEvent&) override
        {
            if (auto* c = juce::DragAndDropContainer::findParentDragContainerFor (this))
                if (! c->isDragAndDropActive())
                    c->startDragging (index, this);
        }

        const int index;

    private:
        const ModSource source;
        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SourceChip)
    };

    //==========================================================================
    // ModTarget — целевая крутилка (range) + скрытый assign-combo, drop-зона.
    //==========================================================================
    class ModTarget : public juce::Component,
                      public juce::DragAndDropTarget,
                      private juce::Slider::Listener
    {
    public:
        ModTarget (ModMatrixPanel& ownerPanel, const TargetDef& def, juce::uint8 engine)
            : owner (ownerPanel), targetName (def.name)
        {
            // Range-крутилка (0..127) — своя, без reparent commonPanel (§7.3).
            int rngSysex[9] = { 0x43, engine, 0x34, 0x02, 0x00, 0x00, def.rngNN, 0x00, 0 };
            rngKnob.setMidiSysex (rngSysex);
            rngKnob.setSliderStyle (juce::Slider::RotaryVerticalDrag);
            rngKnob.setRangeAndRound (0, 127, 0);
            rngKnob.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
            rngKnob.setLookAndFeel (&knobLaf);
            rngKnob.setPopupDisplayEnabled (true, true, &ownerPanel);
            rngKnob.addListener (this);           // доп. слушатель: обновляем кольцо
            addAndMakeVisible (rngKnob);

            // Assign-combo (0..121) — скрытый носитель значения ASN (шлёт/принимает).
            int asnSysex[9] = { 0x43, engine, 0x34, 0x02, 0x00, 0x00, def.asnNN, 0x00, 0 };
            asnCombo.setMidiSysex (asnSysex);
            for (int v = 0; v <= 121; ++v)
                asnCombo.addItem (juce::String (v), v + 1); // ID = value+1 (0 запрещён)
            addChildComponent (asnCombo);          // не виден, но живёт в иерархии

            nameLabel.setText (targetName, juce::dontSendNotification);
            nameLabel.setJustificationType (juce::Justification::centred);
            nameLabel.setColour (juce::Label::textColourId, Theme::text);
            nameLabel.setFont (juce::Font (12.0f, juce::Font::bold));
            addAndMakeVisible (nameLabel);

            asnLabel.setJustificationType (juce::Justification::centred);
            asnLabel.setColour (juce::Label::textColourId, Theme::dim);
            asnLabel.setFont (juce::Font (11.0f));
            addAndMakeVisible (asnLabel);
        }

        ~ModTarget() override
        {
            rngKnob.removeListener (this);
            rngKnob.setLookAndFeel (nullptr);
        }

        //── Назначить источник (drop) ─────────────────────────────────────────
        void assignSource (const ModSource& src)
        {
            // Шлём ASN (setSelectedId с нотификацией → MidiCombo отправит SysEx).
            asnCombo.setSelectedId (src.asn + 1, juce::sendNotification);

            if (src.asn == 0)
            {
                // Non-assign: снять модуляцию — обнулить range и кольцо.
                rngKnob.setValue (0, juce::sendNotification);
                clearRing();
            }
            else
            {
                ringColour = juce::Colour (src.colour);
                rngKnob.setValue (ModMatrixPanel::kDefaultRange, juce::sendNotification);
                updateRing(); // на случай, если значение не изменилось (уже было 64)
            }
            updateAsnLabel (src.name);
        }

        //── Пересобрать кольцо из текущего состояния combo/knob (показ оверлея) ─
        void refreshRing (const ModMatrixPanel& panel)
        {
            const int asn = asnCombo.getSelectedId() - 1;
            if (asn <= 0)
            {
                clearRing();
                updateAsnLabel (juce::String (juce::CharPointer_UTF8 ("\xe2\x80\x94")));
                return;
            }
            if (const auto* s = panel.findSourceByAsn (asn))
            {
                ringColour = juce::Colour (s->colour);
                updateAsnLabel (s->name);
            }
            else
            {
                ringColour = Theme::purple;             // источник вне таблицы чипов
                updateAsnLabel ("CC " + juce::String (asn));
            }
            updateRing();
        }

        //── DragAndDropTarget ─────────────────────────────────────────────────
        bool isInterestedInDragSource (const SourceDetails& d) override
        {
            return d.description.isInt();
        }

        void itemDragEnter (const SourceDetails&) override { hover = true;  repaint(); }
        void itemDragExit  (const SourceDetails&) override { hover = false; repaint(); }

        void itemDropped (const SourceDetails& d) override
        {
            hover = false;
            const int srcIdx = (int) d.description;
            if (srcIdx >= 0 && srcIdx < ModMatrixPanel::kNumSources)
                assignSource (owner.sources[srcIdx]);
            repaint();
        }

        //── Component ─────────────────────────────────────────────────────────
        void paint (juce::Graphics& g) override
        {
            auto b = getLocalBounds().toFloat().reduced (1.0f);
            g.setColour (hover ? Theme::raised.brighter (0.15f) : Theme::raised);
            g.fillRoundedRectangle (b, 6.0f);
            g.setColour (hover ? Theme::accent : Theme::line);
            g.drawRoundedRectangle (b, 6.0f, hover ? 1.6f : 1.0f);
        }

        void resized() override
        {
            auto a = getLocalBounds().reduced (4);
            nameLabel.setBounds (a.removeFromTop (16));
            asnLabel .setBounds (a.removeFromBottom (14));
            rngKnob  .setBounds (a.withSizeKeepingCentre (juce::jmin (a.getWidth(), a.getHeight()),
                                                          juce::jmin (a.getWidth(), a.getHeight())));
        }

    private:
        void sliderValueChanged (juce::Slider* s) override
        {
            if (s == &rngKnob)
                updateRing();  // глубина кольца = range/127 (правка вращением)
        }

        void updateRing()
        {
            const int asn = asnCombo.getSelectedId() - 1;
            if (asn <= 0) { clearRing(); return; }
            const double depth = juce::jlimit (0.0, 1.0, rngKnob.getValue() / 127.0);
            rngKnob.getProperties().set ("modDepth",  depth);
            rngKnob.getProperties().set ("modColour", (int) ringColour.getARGB());
            rngKnob.repaint();
        }

        void clearRing()
        {
            rngKnob.getProperties().set ("modDepth", 0.0);
            rngKnob.repaint();
        }

        void updateAsnLabel (const juce::String& srcName)
        {
            asnLabel.setText (srcName, juce::dontSendNotification);
        }

        ModMatrixPanel& owner;
        const juce::String targetName;

        MidiSlider   rngKnob;
        MidiCombo    asnCombo;
        juce::Label  nameLabel, asnLabel;
        juce::Colour ringColour { Theme::purple };
        bool         hover = false;

        FiltreControlLookAndFeel knobLaf;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ModTarget)
    };

    //==========================================================================
    int pad = 14;
    int sourcesBottomY = 0;

    juce::Label  titleLabel, hintLabel;
    juce::TextButton closeButton;
    ButtonFilterLookAndFeel buttonLaf;

    juce::OwnedArray<SourceChip> chips;
    juce::OwnedArray<ModTarget>  targets;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ModMatrixPanel)
};
