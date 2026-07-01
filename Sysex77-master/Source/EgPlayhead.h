/*
  ==============================================================================
    EgPlayhead.h
    Общее потокобезопасное состояние ноты для анимации «шарика» на графике EG.
    Пишет: MidiDemo (MIDI-поток — входящие ноты; message-поток — клики по экранной
    клавиатуре). Читает: SADSR в VBlank-тике (GUI-поток). Только атомарные поля.
  ==============================================================================
*/
#pragma once
#include <atomic>
#include "../JuceLibraryCode/JuceHeader.h"

namespace egph
{
    // Текущая нота (последняя; полифонию v1 не ведём — один шарик по последней ноте).
    inline std::atomic<int>    gNoteNumber   { -1 };
    inline std::atomic<int>    gVelocity     { 0 };
    inline std::atomic<bool>   gNoteOn       { false };
    inline std::atomic<double> gNoteOnTimeMs { 0.0 };   // Time::getMillisecondCounterHiRes()
    inline std::atomic<double> gNoteOffTimeMs{ 0.0 };

    // Засечь note-on: метку времени берём в момент прихода (точность старта шарика).
    inline void noteOn (int note, int velocity, double nowMs) noexcept
    {
        gNoteNumber.store (note,      std::memory_order_relaxed);
        gVelocity  .store (velocity,  std::memory_order_relaxed);
        gNoteOnTimeMs.store (nowMs,   std::memory_order_relaxed);
        gNoteOn.store (true,          std::memory_order_release);
    }

    inline void noteOff (double nowMs) noexcept
    {
        gNoteOffTimeMs.store (nowMs,  std::memory_order_relaxed);
        gNoteOn.store (false,         std::memory_order_release);
    }
}
