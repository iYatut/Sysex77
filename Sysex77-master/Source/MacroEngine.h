/*
  ==============================================================================

    MacroEngine.h
    Фаза 6 — Макросы·8 (редизайн UI SY99).

    Движок «1 макрос → N целевых слайдеров» (editor-hub идиома плана §2.F):
    макрос НЕ шлёт SysEx сам — он двигает целевые MidiSlider'ы
    (setValue + sendNotificationSync), а те штатно шлют свои кадры и обновляют
    UI. Так исключено дублирование кодировок (signed/ladder/…) — вся отправка
    остаётся в одном месте (MidiObjects.h).

    Цели держатся как Component::SafePointer — умершая цель просто выпадает
    из списка при следующем apply() (без висячих указателей).

    Привод макроса:
      - экранная крутилка (Voice.h, macroKnobs) — основной;
      - опционально входящий MIDI CC (MidiDemo.h → handleIncomingCc):
        Learn-режим — следующий пришедший CC привязывается к макросу.

    Назначение целей: drag-to-assign — чип «M1..M8» (Voice.h, MacroChip)
    перетаскивается на любой MidiSlider (MidiObjects.h — DragAndDropTarget,
    описание "macro:N"). Повторный дроп той же пары снимает цель (toggle).

    Состояние — на время сессии (in-memory). Персистентность (стабильные
    param-id вместо живых указателей) — бэклог Ф7.

  ==============================================================================
*/

#pragma once
#include "../JuceLibraryCode/JuceHeader.h"


class MacroEngine
{
public:
    static constexpr int kNumMacros = 8;

    static MacroEngine& get()
    {
        static MacroEngine instance;
        return instance;
    }

    //── Цели ──────────────────────────────────────────────────────────────────

    /** Дроп чипа макроса на слайдер. Повторный дроп той же пары — снять (toggle).
        Возвращает true, если цель теперь назначена. */
    bool toggleAssign (int macroIdx, juce::Slider* target)
    {
        if (! isValidIndex (macroIdx) || target == nullptr)
            return false;

        auto& list = targets[(size_t) macroIdx];
        for (int i = (int) list.size(); --i >= 0;)
        {
            if (list[(size_t) i].getComponent() == target)
            {
                list.erase (list.begin() + i);
                notifyStateChanged();
                return false;
            }
        }
        list.emplace_back (target);
        notifyStateChanged();
        return true;
    }

    /** Живых целей у макроса (мимоходом чистит умершие SafePointer'ы). */
    int targetCount (int macroIdx)
    {
        if (! isValidIndex (macroIdx))
            return 0;
        pruneDead (macroIdx);
        return (int) targets[(size_t) macroIdx].size();
    }

    void clearTargets (int macroIdx)
    {
        if (! isValidIndex (macroIdx))
            return;
        targets[(size_t) macroIdx].clear();
        notifyStateChanged();
    }

    /** Привод: значение макроса 0..1 → каждая цель в свой полный диапазон.
        sendNotificationSync — целевой MidiSlider сам шлёт SysEx и двигает UI. */
    void apply (int macroIdx, double norm01)
    {
        if (! isValidIndex (macroIdx))
            return;

        norm01 = juce::jlimit (0.0, 1.0, norm01);
        auto& list = targets[(size_t) macroIdx];

        for (int i = (int) list.size(); --i >= 0;)
        {
            auto* s = list[(size_t) i].getComponent();
            if (s == nullptr)
            {
                list.erase (list.begin() + i);   // цель разрушена — подчистить
                continue;
            }
            const double v = juce::jmap (norm01, s->getMinimum(), s->getMaximum());
            s->setValue (v, juce::sendNotificationSync);
        }
    }

    //── MIDI CC (опциональный привод) ─────────────────────────────────────────

    struct CcBinding { int channel = 0; int cc = -1; };   // cc < 0 → не привязан

    /** Вооружить Learn: следующий входящий CC привяжется к макросу. −1 = отбой. */
    void armLearn (int macroIdx)
    {
        learnArmedIdx = isValidIndex (macroIdx) ? macroIdx : -1;
        notifyStateChanged();
    }

    bool isLearnArmed (int macroIdx) const  { return learnArmedIdx == macroIdx; }

    CcBinding getCcBinding (int macroIdx) const
    {
        return isValidIndex (macroIdx) ? bindings[(size_t) macroIdx] : CcBinding{};
    }

    void unbindCc (int macroIdx)
    {
        if (! isValidIndex (macroIdx))
            return;
        bindings[(size_t) macroIdx] = {};
        notifyStateChanged();
    }

    /** Вызывать на message-thread (MidiDemo.h уже маршрутизирует CC через callAsync).
        Learn-режим: привязать и погасить. Иначе — раздать всем привязанным макросам. */
    void handleIncomingCc (int channel, int cc, int value)
    {
        if (learnArmedIdx >= 0)
        {
            bindings[(size_t) learnArmedIdx] = { channel, cc };
            learnArmedIdx = -1;
            notifyStateChanged();
            return;                                   // learn-жест сам по себе, значение не применяем
        }

        for (int i = 0; i < kNumMacros; ++i)
        {
            const auto& b = bindings[(size_t) i];
            if (b.cc == cc && b.channel == channel)
                if (onMacroValueFromCc != nullptr)
                    onMacroValueFromCc (i, juce::jlimit (0, 127, value));
        }
    }

    //── Колбэки UI (ставит и снимает Voice.h) ─────────────────────────────────

    /** CC пришёл на привязанный макрос → Voice двигает крутилку (та вызывает apply). */
    std::function<void (int macroIdx, int value0to127)> onMacroValueFromCc;

    /** Любая смена состояния (цели/привязки/learn) → Voice обновляет чипы. */
    std::function<void()> onStateChanged;

private:
    MacroEngine() = default;

    static bool isValidIndex (int i)  { return i >= 0 && i < kNumMacros; }

    void pruneDead (int macroIdx)
    {
        auto& list = targets[(size_t) macroIdx];
        for (int i = (int) list.size(); --i >= 0;)
            if (list[(size_t) i].getComponent() == nullptr)
                list.erase (list.begin() + i);
    }

    void notifyStateChanged()
    {
        if (onStateChanged != nullptr)
            onStateChanged();
    }

    std::array<std::vector<juce::Component::SafePointer<juce::Slider>>, kNumMacros> targets;
    std::array<CcBinding, kNumMacros> bindings;
    int learnArmedIdx = -1;

    JUCE_DECLARE_NON_COPYABLE (MacroEngine)
};
