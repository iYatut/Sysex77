/*
  ==============================================================================

    CommonFilter.h
    Created: 10 Feb 2019 2:54:18pm
    Author:  Sébastien Portrait

  ==============================================================================
*/

#pragma once
#include "FilterControls.h"
#include "Theme.h"

class CommonFilter    : public ElementComponent, public TextButton::Listener, public Slider::Listener
{
public:
    CommonFilter()
    {
        addAndMakeVisible(labelFilter1);
        addAndMakeVisible(labelFilter2);
        addAndMakeVisible(groupSens);
        
        // SwitchFilter — 3-state LP/BP/HP selector (addRadio calls are kept
        // for source-compatibility but are no-ops on SwitchFilter)
        radioFilter1Mode.addRadio("Thru", 112);
        radioFilter1Mode.addRadio("LPF",  112);
        radioFilter1Mode.addRadio("HPF",  112);
        addAndMakeVisible(radioFilter1Mode);
        
        radioControlFiltre1.addRadio("EG", 113);
        radioControlFiltre1.addRadio("LFO", 113);
        radioControlFiltre1.addRadio("EG-VA", 113);
        addAndMakeVisible(radioControlFiltre1);
        
        radioControlFiltre2.addRadio("EG", 114);
        radioControlFiltre2.addRadio("LFO", 114);
        radioControlFiltre2.addRadio("EG-VA", 114);
        addAndMakeVisible(radioControlFiltre2);
        
        btFilter2.setTextOnOff("Filter2 LPF", "Filter2 TRUE");
        btFilter2.setLookAndFeel(&buttonFilterLF);
        addAndMakeVisible(btFilter2);
        
        sliderFq1.setRangeAndRound(0, 127, 0);
        sliderFq1.setSliderStyle(Slider::SliderStyle::Rotary);
        sliderFq1.setPopupDisplayEnabled(true, true, nullptr);
        sliderFq1.setTooltip("Adjust frequency of the first filter");
        sliderFq1.setLookAndFeel(&filtreControlLF);
        addAndMakeVisible(sliderFq1);
        
        sliderFq2.setRangeAndRound(0, 127, 0);
        sliderFq2.setSliderStyle(Slider::SliderStyle::Rotary);
        sliderFq2.setPopupDisplayEnabled(true, true, this);
        sliderFq2.setTooltip("Adjust frequency of the second filter");
        sliderFq2.setLookAndFeel(&filtreControlLF);
        addAndMakeVisible(sliderFq2);
        
        sliderLfoSens.setRangeAndRound(-7, 7, 0);
        sliderLfoSens.setPopupDisplayEnabled(true, true, this);
        sliderLfoSens.setTooltip("Adjust Lfo depth filters");
        sliderLfoSens.setLookAndFeel(&filtreControlLF);
        addAndMakeVisible(sliderLfoSens);
        
        sliderVelocity.setRangeAndRound(-7, 7, 0);
        sliderVelocity.setPopupDisplayEnabled(true, true, this);
        sliderVelocity.setTooltip("Adjust velocity sens filters");
        sliderVelocity.setLookAndFeel(&filtreControlLF);
        addAndMakeVisible(sliderVelocity);
        
        sliderResonnance.setRangeAndRound(0, 127, 0);
        sliderResonnance.setSliderStyle(Slider::SliderStyle::Rotary);
        sliderResonnance.setPopupDisplayEnabled(true, true, this);
        sliderResonnance.setTooltip("Adjust Resonnance of filters");
        sliderResonnance.setLookAndFeel(&filtreControlLF);
        addAndMakeVisible(sliderResonnance);
        
        
        addAndMakeVisible(labelLfoSens);
        labelLfoSens.setJustificationType(Justification::centred);
        labelLfoSens.attachToComponent(&sliderLfoSens, false);
        
        addAndMakeVisible(labelVelocity);
        labelVelocity.setJustificationType(Justification::centred);
        labelVelocity.attachToComponent(&sliderVelocity, false);
        
        addAndMakeVisible(labelResonnance);
        labelResonnance.setJustificationType(Justification::centred);
        labelResonnance.attachToComponent(&sliderResonnance, false);
        
        addAndMakeVisible(labelFq1);
        labelFq1.setJustificationType(Justification::centred);
        labelFq1.attachToComponent(&sliderFq1, false);
  
        addAndMakeVisible(labelFq2);
        labelFq2.setJustificationType(Justification::centred);
        labelFq2.attachToComponent(&sliderFq2, false);

        // Observe LFO Sensitivity — it is the real modulation-depth source for
        // the cutoff mod-rings drawn on sliderFq1 / sliderFq2 (Phase 4).
        sliderLfoSens.addListener(this);
        updateFilterModRings();   // paint the initial ring at startup
    }

    ~CommonFilter()
    {
        sliderLfoSens.removeListener(this);

        // Clear externally-set LookAndFeels before members are destroyed
        btFilter2.setLookAndFeel(nullptr);
        sliderFq1.setLookAndFeel(nullptr);
        sliderFq2.setLookAndFeel(nullptr);
        sliderLfoSens.setLookAndFeel(nullptr);
        sliderVelocity.setLookAndFeel(nullptr);
        sliderResonnance.setLookAndFeel(nullptr);
    }
    void setElementNumber ( int element, UndoManager& um) override
    {
        Logger::writeToLog("Common Filter set element number");
        int sysexdata2[9] = { 0x43, 0X10, 0x34, 0x09, 0x03, 0x00, 0x09, 0x00, 0x00 };
        int sysexdata[9] = { 0x43, 0X10, 0x34, 0x09, 0x03, 0x00, 0x00, 0x00, 0x00 };
        
        if(element==1)
        {
        Logger::writeToLog("Common Filter set element 1");
        btFilter2.getToggleStateValue().referTo(valueTreeVoice.getPropertyAsValue(IDs::ELEMENT1MODEFILTRE2, &um));
            
        radioFilter1Mode.getValueObject().referTo(valueTreeVoice.getPropertyAsValue(IDs::ELEMENT1MODEFILTRE1, &um));
        radioControlFiltre1.getValueObject().referTo(valueTreeVoice.getPropertyAsValue(IDs::ELEMENT1CONTROLEURFILTRE1, &um));
        radioControlFiltre2.getValueObject().referTo(valueTreeVoice.getPropertyAsValue(IDs::ELEMENT1CONTROLEURFILTRE2, &um));
        sliderFq1.getValueObject().referTo(valueTreeVoice.getPropertyAsValue(IDs::ELEMENT1FQ1, &um));
        sliderFq2.getValueObject().referTo(valueTreeVoice.getPropertyAsValue(IDs::ELEMENT1FQ2, &um));
        sliderVelocity.getValueObject().referTo(valueTreeVoice.getPropertyAsValue(IDs::ELEMENT1VELOCITYFILTRE, &um));
        sliderLfoSens.getValueObject().referTo(valueTreeVoice.getPropertyAsValue(IDs::ELEMENT1LFOFILTRE, &um));
        sliderResonnance.getValueObject().referTo(valueTreeVoice.getPropertyAsValue(IDs::ELEMENT1RESONNANCEFILTRE, &um));
   
        }
        else if(element==2)
        {
            sysexdata[4] = 0x20;
            sysexdata2[4] = 0x20;
            btFilter2.getToggleStateValue().referTo(valueTreeVoice.getPropertyAsValue(IDs::ELEMENT2MODEFILTRE2, &um));
            radioFilter1Mode.getValueObject().referTo(valueTreeVoice.getPropertyAsValue(IDs::ELEMENT2MODEFILTRE1, &um));
            radioControlFiltre1.getValueObject().referTo(valueTreeVoice.getPropertyAsValue(IDs::ELEMENT2CONTROLEURFILTRE1, &um));
            radioControlFiltre2.getValueObject().referTo(valueTreeVoice.getPropertyAsValue(IDs::ELEMENT2CONTROLEURFILTRE2, &um));
            sliderFq1.getValueObject().referTo(valueTreeVoice.getPropertyAsValue(IDs::ELEMENT2FQ1, &um));
            sliderFq2.getValueObject().referTo(valueTreeVoice.getPropertyAsValue(IDs::ELEMENT2FQ2, &um));
            sliderVelocity.getValueObject().referTo(valueTreeVoice.getPropertyAsValue(IDs::ELEMENT2VELOCITYFILTRE, &um));
            sliderLfoSens.getValueObject().referTo(valueTreeVoice.getPropertyAsValue(IDs::ELEMENT2LFOFILTRE, &um));
            sliderResonnance.getValueObject().referTo(valueTreeVoice.getPropertyAsValue(IDs::ELEMENT2RESONNANCEFILTRE, &um));
        }
        else if(element==3)
        {
            sysexdata[4] = 0x40;
            sysexdata2[4] = 0x40;
            
            btFilter2.getToggleStateValue().referTo(valueTreeVoice.getPropertyAsValue(IDs::ELEMENT3MODEFILTRE2, &um));
            radioFilter1Mode.getValueObject().referTo(valueTreeVoice.getPropertyAsValue(IDs::ELEMENT3MODEFILTRE1, &um));
            radioControlFiltre1.getValueObject().referTo(valueTreeVoice.getPropertyAsValue(IDs::ELEMENT3CONTROLEURFILTRE1, &um));
            radioControlFiltre2.getValueObject().referTo(valueTreeVoice.getPropertyAsValue(IDs::ELEMENT3CONTROLEURFILTRE2, &um));
            sliderFq1.getValueObject().referTo(valueTreeVoice.getPropertyAsValue(IDs::ELEMENT3FQ1, &um));
            sliderFq2.getValueObject().referTo(valueTreeVoice.getPropertyAsValue(IDs::ELEMENT3FQ2, &um));
            sliderVelocity.getValueObject().referTo(valueTreeVoice.getPropertyAsValue(IDs::ELEMENT3VELOCITYFILTRE, &um));
            sliderLfoSens.getValueObject().referTo(valueTreeVoice.getPropertyAsValue(IDs::ELEMENT3LFOFILTRE, &um));
            sliderResonnance.getValueObject().referTo(valueTreeVoice.getPropertyAsValue(IDs::ELEMENT3RESONNANCEFILTRE, &um));
        }
        else if(element==4)
        {
            sysexdata[4] = 0x60;
            sysexdata2[4] = 0x60;
            
            btFilter2.getToggleStateValue().referTo(valueTreeVoice.getPropertyAsValue(IDs::ELEMENT4MODEFILTRE2, &um));
            radioFilter1Mode.getValueObject().referTo(valueTreeVoice.getPropertyAsValue(IDs::ELEMENT4MODEFILTRE1, &um));
            radioControlFiltre1.getValueObject().referTo(valueTreeVoice.getPropertyAsValue(IDs::ELEMENT4CONTROLEURFILTRE1, &um));
            radioControlFiltre2.getValueObject().referTo(valueTreeVoice.getPropertyAsValue(IDs::ELEMENT4CONTROLEURFILTRE2, &um));
            sliderFq1.getValueObject().referTo(valueTreeVoice.getPropertyAsValue(IDs::ELEMENT4FQ1, &um));
            sliderFq2.getValueObject().referTo(valueTreeVoice.getPropertyAsValue(IDs::ELEMENT4FQ2, &um));
            sliderVelocity.getValueObject().referTo(valueTreeVoice.getPropertyAsValue(IDs::ELEMENT4VELOCITYFILTRE, &um));
            sliderLfoSens.getValueObject().referTo(valueTreeVoice.getPropertyAsValue(IDs::ELEMENT4LFOFILTRE, &um));
            sliderResonnance.getValueObject().referTo(valueTreeVoice.getPropertyAsValue(IDs::ELEMENT4RESONNANCEFILTRE, &um));
        }

        // filtre1
        sysexdata[6] = 0x01;
        sliderFq1.setMidiSysex(sysexdata);
        
        sysexdata[4] = 0x04;  // filtre2
        
        sysexdata[6] = 0x00;
        btFilter2.setMidiSysex(sysexdata);
        
        sysexdata[6] = 0x01;
        sliderFq2.setMidiSysex(sysexdata);
        
        sysexdata[4] = 0x05;  // common
        sysexdata[6] = 0x32;
        sliderResonnance.setMidiSysex(sysexdata);
        sysexdata[6] = 0x33;
        sliderVelocity.setMidiSysex(sysexdata);
        sysexdata[6] = 0x34;
        sliderLfoSens.setMidiSysex(sysexdata);

        updateFilterModRings();   // reflect the bound LFO depth on the cutoff rings
    }

    /** Maps the real LFO Sensitivity value to a 0..1 mod-depth and pushes it
        onto the cutoff knobs as a purely visual property (no MIDI side-effects). */
    void updateFilterModRings()
    {
        // LfoSens знаковый (-7..7): глубина = |value| / maxAbs, чтобы при 0 (нет
        // модуляции) кольца не было (§1 — не рисуем «в никуда»). Знак = фаза LFO.
        const double maxAbs = jmax (std::abs (sliderLfoSens.getMinimum()),
                                    std::abs (sliderLfoSens.getMaximum()));
        const double depth  = (maxAbs > 0.0)
                              ? jlimit (0.0, 1.0, std::abs (sliderLfoSens.getValue()) / maxAbs)
                              : 0.0;
        for (auto* k : { &sliderFq1, &sliderFq2 })
        {
            k->getProperties().set ("modDepth", depth);
            k->getProperties().set ("modColour", (int) Theme::cyan.getARGB());
            k->repaint();
        }
    }

    void sliderValueChanged (Slider* slider) override
    {
        if (slider == &sliderLfoSens)
            updateFilterModRings();
    }
    void paint (Graphics& g) override
    {
        g.fillAll(getLookAndFeel().findColour(ResizableWindow::backgroundColourId));

        // Reserved area for future filter frequency response curve (top 74%)
        // Ф7: палитра Theme вместо литералов (bg/line/accent).
        auto curveArea = getLocalBounds().removeFromTop((int)(getHeight() * 0.74f));
        g.setColour(Theme::bg);
        g.fillRect(curveArea);
        g.setColour(Theme::line.withAlpha(0.5f));
        g.drawRect(curveArea, 1);

        // Draw a simple mid-line as placeholder for the frequency response
        g.setColour(Theme::accent.withAlpha(0.25f));
        float midY = curveArea.getY() + curveArea.getHeight() * 0.5f;
        g.drawLine(curveArea.getX() + 4.0f, midY,
                   curveArea.getRight() - 4.0f, midY, 1.5f);
    }
    void buttonClicked (Button* button) override
    {
        setVisible(false);
    }
    
    void resized() override
    {
     
        labelFilter1.setBoundsRelative(0.001f, 0.74f, 0.31f, 0.26f);
        radioFilter1Mode.setBoundsRelative(0.01f, 0.84f, 0.2f, 0.06f);
        radioControlFiltre1.setBoundsRelative(0.01f, 0.92f, 0.2f, 0.06f);
        sliderFq1.setBoundsRelative(0.19f,0.84f,0.12f,0.12f);
        
        labelFilter2.setBoundsRelative(0.33f, 0.74f, 0.31f, 0.26f);
        btFilter2.setBoundsRelative(0.34f,0.84f,0.2f,0.06f);
        radioControlFiltre2.setBoundsRelative(0.34f, 0.92f, 0.2f, 0.06f);
        sliderFq2.setBoundsRelative(0.52f,0.84f,0.12f,0.12f);
  
        groupSens.setBoundsRelative(0.66f,0.74f,0.33f,0.26f);
        sliderResonnance.setBoundsRelative(0.67f,0.84f,0.12f,0.12f);
        sliderVelocity.setBoundsRelative(0.77f,0.84f,0.12f,0.12f);
        sliderLfoSens.setBoundsRelative(0.87f,0.84f,0.12f,0.12f);
        
    }
    
private:
    // LookAndFeel objects must be declared BEFORE the components that use them
    // so that they are destroyed AFTER those components (reverse construction order).
    FiltreControlLookAndFeel filtreControlLF;
    ButtonFilterLookAndFeel  buttonFilterLF;

    GroupComponent   labelFilter1 {"test", "Filter1"};
    GroupComponent   labelFilter2 {"test", "Filter2"};
    GroupComponent   groupSens    {"test", "Sensitivity"};
    
    Label   labelVelocity  {"test", "Velocity"};
    Label   labelLfoSens   {"test", "LFO"};
    Label   labelResonnance{"test", "Resonnance"};
    Label   labelFq1       {"test", "FQ Filter1"};
    Label   labelFq2       {"test", "FQ Filter2"};
    
    SwitchFilter radioFilter1Mode;       // replaces MidiRadio — LP/BP/HP toggle
    MidiRadio    radioControlFiltre1;
    MidiRadio    radioControlFiltre2;
    MidiButton   btFilter2;
    
    MidiSlider   sliderFq1;
    MidiSlider   sliderFq2;
    MidiSlider   sliderVelocity;
    MidiSlider   sliderLfoSens;
    MidiSlider   sliderResonnance;
    
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CommonFilter)
};
