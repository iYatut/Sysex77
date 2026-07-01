/*
  ==============================================================================

    Theme.h
    Централизованная палитра редактора Sysex77 (эталон mockup_vision_wide.html).
    Единое место для цветов вместо разбросанных литералов. Использовать
    Theme::bg / Theme::accent / ... в компонентах и LookAndFeel.

  ==============================================================================
*/

#pragma once
#include "../JuceLibraryCode/JuceHeader.h"

namespace Theme
{
    // База / поверхности
    const juce::Colour bg      { 0xff14161b }; // фон окна
    const juce::Colour panel   { 0xff1b1e25 }; // панель
    const juce::Colour raised  { 0xff232833 }; // приподнятый элемент (кнопка, ячейка)
    const juce::Colour line    { 0xff2c313c }; // границы / разделители
    const juce::Colour track   { 0xff333a47 }; // «выключенная» дорожка крутилки/слайдера
    const juce::Colour shadow  { 0xff000000 }; // тень (drop shadow крутилки и т.п.)

    // Текст
    const juce::Colour text    { 0xffe8e6e1 }; // основной текст
    const juce::Colour dim     { 0xff7e8694 }; // приглушённый текст / тело крутилки

    // Акценты
    const juce::Colour accent  { 0xffff8c00 }; // основной (оранжевый) — Volume, значения
    const juce::Colour cyan    { 0xff35c5d6 }; // графики фильтра / playhead
    const juce::Colour blue    { 0xff3b82f6 }; // LFO 2 / El2
    const juce::Colour purple  { 0xff9b7be8 }; // модуляция (Mod Wheel)
    const juce::Colour pink    { 0xffec6f9b }; // AfterTouch
    const juce::Colour green   { 0xff34d399 }; // Pan / Breath
    const juce::Colour amber   { 0xffffb454 }; // макросы
    const juce::Colour on      { 0xff0f6e56 }; // вкл/активно (Output и т.п.)
}
