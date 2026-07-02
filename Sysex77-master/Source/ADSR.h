/*******************************************************************************
 The block below describes the properties of this PIP. A PIP is a short snippet
 of code that can be read by the Projucer and used to generate a JUCE project.

 BEGIN_JUCE_PIP_METADATA

  name:             ADSR

  dependencies:     juce_core, juce_data_structures, juce_events, juce_graphics, juce_gui_basics
  exporters:        xcode_mac

  moduleFlags:      JUCE_STRICT_REFCOUNTEDPOINTER=1

  type:             Component
  mainClass:        MainComponent

 END_JUCE_PIP_METADATA

*******************************************************************************/

#pragma once
#include "Hook.h"
#include "EgPlayhead.h"
#include "Theme.h"
#include <cmath>

//==============================================================================
class SADSR   : public Component, public ChangeListener, public ChangeBroadcaster
{
public:
    //==============================================================================
    SADSR()
    {
      //  setSize (600, 400);
    /*
        addSegment(0,10,"R1"); // add a segment of envelope
        addSegment(80,50, "R2");
        addSegment(20,30, "R3");
        addSegment(20,30, "R4");
        setModeHold(true);
        setRelease(50);
        resized();
        repaint();
*/
        // VBlank-тик (JUCE 8): синхронно с разверткой экрана перерисовываем график,
        // пока звучит нота — для плавного «шарика». Timer не используем (дрожит).
        vblank = std::make_unique<VBlankAttachment>(this, [this] { onVBlankTick(); });
    }

    void onVBlankTick()
    {
        const bool active = egph::gNoteOn.load(std::memory_order_acquire);
        if (active || wasNoteActive)   // ещё кадр после отпускания — стереть шарик
            repaint();
        wasNoteActive = active;
    }

    ~SADSR()
    {
        for (int i = 0; i < arraySegment.size();i++)
        {
            arraySegment[i]->removeChangeListener(this);
        }
    }

    // Калибровка SY99 EG Rate -> время атаки в мс (измерено на железе, см.
    // sy99_rate_calibration.md). Индекс = значение Rate 0..63.
    // R1=0: атаки нет (плоско). R>=48 упирается в предел измерения (~4 мс) = мгновенно.
    static float rateValueToAttackMs (int rate) noexcept
    {
        static const float kMs[64] = {
            20000.f, // 0 — формально «нет атаки»; для геометрии берём очень долго
            14192.f,11830.f,10136.f, 8865.f, 7097.f, 5916.f, 5071.f, 4435.f, 3552.f, 2961.f, // 1-10
             2554.f, 2218.f, 1776.f, 1478.f, 1268.f, 1111.f,  888.f,  742.f,  637.f,  555.f, // 11-20
              446.f,  373.f,  320.f,  279.f,  225.f,  188.f,  161.f,  143.f,  115.f,   96.f, // 21-30
               75.f, 65.7f, 51.5f, 42.3f, 36.6f, 31.1f, 23.6f, 19.7f, 17.8f, 14.5f,         // 31-40
              11.1f,  9.3f,  9.5f,  7.7f,  7.6f,  6.4f,  5.2f,  3.8f,  3.7f,  3.6f,          // 41-50
               3.6f,  3.7f,  3.7f,  3.7f,  3.7f,  3.7f,  3.7f,  3.7f,  3.7f,  3.7f,          // 51-60
               3.7f,  3.7f,  3.7f                                                            // 61-63
        };
        return kMs[jlimit(0, 63, rate)];
    }

    void changeListenerCallback (ChangeBroadcaster* source) override
    {
        Logger::writeToLog("change message"); //Notify a change from a hook
        repaint();
        sendChangeMessage(); // notify Filter1/Filter2 only when a segment was actually dragged
    }
    //==============================================================================
    void paint (Graphics& g) override
    {
        g.fillAll(Theme::panel);

        if (arraySegment.size() == 0)
        {
            g.setColour(Theme::dim.withAlpha(0.25f));
            g.drawText(strName, getLocalBounds(), Justification::centred, true);
            return;
        }

        g.setColour(Theme::line.withAlpha(0.06f));
        for (int i = 0; i < 17; i++)
        {
            auto a = getHeight()/16;
            auto b = getWidth()/16;
            g.drawLine(0, a*i, getWidth(), a*i);
            g.drawLine(b*i, 0, b*i, getHeight());
        }

        // Dotted center line: SY99 level=0 is at 50% height (Y axis center)
        // (не рисуем в ramp-режиме — там уровни беззнаковые 0..63)
        if (! boolRampMode)
        {
            g.setColour(Theme::accent.withAlpha(0.44f));
            float cy = getHeight() * 0.5f;
            float dashLen = 6.0f, gapLen = 4.0f;
            for (float x = 0; x < getWidth(); x += dashLen + gapLen)
                g.drawLine(x, cy, jmin(x + dashLen, (float)getWidth()), cy, 1.5f);
            g.setColour(Theme::accent.withAlpha(0.56f));
            g.drawFittedText("L=0", 2, (int)cy - 10, 28, 10, Justification::centredLeft, 1);
        }

        // HT (Key-On Delay) region — flat hold at L0 before EG starts moving.
        // Only shown when boolModeHold is active and HT > 0.
        if (boolModeHold && intHoldTime > 0)
        {
            const int segCount    = arraySegment.size();
            const int segWidthFull = getWidth() / (segCount + 1);
            const int htX = (intHoldTime * segWidthFull) / 63;
            if (htX > 1)
            {
                // Shaded background strip
                g.setColour(Theme::amber.withAlpha(0.125f));
                g.fillRect(0, 0, htX, getHeight());
                // Right border of HT zone
                g.setColour(Theme::amber.withAlpha(0.44f));
                g.drawLine((float)htX, 0.0f, (float)htX, (float)getHeight(), 1.5f);
                // "HT" label just above the L0 line
                float L0_Y = arraySegment[0]->getPositionY() + 8.0f + arraySegment[0]->getY();
                g.setColour(Theme::amber.withAlpha(0.75f));
                g.drawFittedText("HT", 2, jmax(2, (int)L0_Y - 20),
                                 jmax(6, htX - 4), 14,
                                 Justification::centred, 1);
            }
        }

        // RAMP MODE: правильная семантика Yamaha EG.
        // Точка старта прибита к левому краю на уровне intStartLevelPct.
        // Сегмент i = (rate_i, level_i): рампа к level_i, длительность от rate_i
        // (быстрый rate = короткая рампа). Хуки скрыты, редактирование слайдерами.
        if (boolRampMode)
        {
            const int   n  = arraySegment.size();
            const float h  = (float) getHeight();
            const float x0 = 8.0f;
            const float xRight = (float) getWidth() - x0;

            // Ось УРОВНЯ по дБ (калибровка SY99, sy99_rate_calibration.md):
            //   дБ = -1.5*(63-level), level = pct*63/100  =>  дБ(pct) = -94.5 * (1 - pct/100).
            // Низ оси — честный минимум SY99 (-94.5 дБ): L=0 это НЕ тишина.
            const float dbFloor = -94.5f;
            auto pctToDb = [](int pct) { return -94.5f * (1.0f - jlimit(0, 100, pct) / 100.0f); };
            auto yFor = [=](int lvlPct)
            {
                const float db = pctToDb(lvlPct);
                return h * jlimit(0.0f, 1.0f, (-db) / (-dbFloor));   // 0 дБ → верх, -94.5 дБ → низ
            };

            // Логарифмическая ось ВРЕМЕНИ по калибровке с железа (sy99_rate_calibration.md).
            // ratePct(0..100) -> значение Rate(0..63) -> мс -> X по log-шкале.
            // Полная ширина = самое долгое время (R1=1 ≈ 14200 мс); короткие атаки — у левого края.
            const float tFull = 14200.0f, tau = 3.0f;
            const float denom = std::log(1.0f + tFull / tau);
            auto xForTimeMs = [=](float ms)
            {
                float frac = std::log(1.0f + jmax(0.0f, ms) / tau) / denom;
                return x0 + (xRight - x0) * jlimit(0.0f, 1.0f, frac);
            };

            // Сетка уровней (дБ) и времени (мс/с) — поверх фона, под кривой.
            {
                g.setFont(10.0f);
                const int dbMarks[] = { 0, -12, -24, -48, -94 };
                for (int db : dbMarks)
                {
                    const float y = h * jlimit(0.0f, 1.0f, (float)(-db) / (float)(-dbFloor));
                    g.setColour(Theme::text.withAlpha(0.09f));
                    g.drawHorizontalLine((int) y, x0, xRight);
                    g.setColour(Theme::accent.withAlpha(0.38f));
                    g.drawText(String(db) + " dB", 2, (int) y - 11, 44, 11,
                               Justification::topLeft, false);
                }
                const float tMarks[]  = { 10.0f, 100.0f, 1000.0f, 10000.0f };
                const char* tLabels[] = { "10ms", "100ms", "1s", "10s" };
                for (int k = 0; k < 4; ++k)
                {
                    const float xg = xForTimeMs(tMarks[k]);
                    g.setColour(Theme::text.withAlpha(0.08f));
                    g.drawVerticalLine((int) xg, 0.0f, h);
                    g.setColour(Theme::accent.withAlpha(0.31f));
                    g.drawText(tLabels[k], (int) xg - 18, (int) h - 12, 36, 11,
                               Justification::centredBottom, false);
                }
            }

            // Узлы кривой для «шарика»: время-РЕФЕРЕНС (рисунок X по лог-оси),
            // время-МАСШТАБ (бег шарика с учётом PARS) и экранные X,Y на каждом изломе.
            float nodeMs[16], nodeMsScaled[16], nodeX[16], nodeY[16];
            int   nodeCount = 0;
            auto  pushNode  = [&](float msRef, float msScaled, float xx, float yy)
            {
                if (nodeCount < 16) { nodeMs[nodeCount] = msRef; nodeMsScaled[nodeCount] = msScaled;
                                      nodeX[nodeCount] = xx; nodeY[nodeCount] = yy; ++nodeCount; }
            };

            // PARS / rate scaling (Slope): эфф_рейт = base + RS*0.46*октав_выше_опорной
            // (модель калибровки, приближённая). RS>0 — выше нота быстрее, RS<0 — медленнее.
            // Рисунок кривой — всегда по base-рейту (опорная нота); ШАРИК бежит по эфф-рейту.
            const int   playedNote = egph::gNoteNumber.load(std::memory_order_relaxed);
            const int   kRsRefNote = 36;   // опорная нота (приближённо; тюнится по железу)
            const float octaves    = (playedNote >= 0) ? (playedNote - kRsRefNote) / 12.0f : 0.0f;
            auto effRate = [&](int baseRate) -> int
            {
                if (intRateScaling == 0 || playedNote < 0) return baseRate;
                return jlimit(0, 63, (int) std::lround(baseRate + intRateScaling * 0.46f * octaves));
            };

            Path rampPath;
            rampPath.startNewSubPath(x0, h + 4.0f);
            const float yStart = yFor(intStartLevelPct);
            rampPath.lineTo(x0, yStart);   // якорь: t=0, стартовый уровень
            pushNode(0.0f, 0.0f, x0, yStart);

            float cumMs = 0.0f, cumScaled = 0.0f, keyOffX = -1.0f;
            for (int i = 0; i < n; ++i)
            {
                const int ratePct = jlimit(0, 100, arraySegment[i]->getRate()); // 100 = быстро
                const int rateVal = (int) std::round(ratePct * 63.0 / 100.0);   // обратно в 0..63

                if (i == 0 && rateVal == 0 && ! boolRampHold)
                {
                    // R1=0: атаки нет — уровень стоит на стартовом (~-55 дБ, измерено),
                    // огибающая не двигается, пока держится клавиша. Плоская полка.
                    // Бэклог §9.3: msScaled узла = 0 → шарик-плейхед стоит на старте полки
                    // (EG не движется — шарик не должен ползти по X вдоль неё).
                    rampPath.lineTo(xRight, yStart);
                    pushNode(tFull, 0.0f, xRight, yStart);
                    keyOffX  = -1.0f;
                    cumMs    = tFull;       // правый край оси
                    break;
                }

                if (i == 0 && boolRampHold)
                {
                    // Hold: мгновенный подъём на пик при t=0 + линейная полка HT (5.7 мс/ед).
                    // RS на HT не применяем (HT линейный, не рейт).
                    const float yPk = yFor(arraySegment[0]->getLevel());
                    rampPath.lineTo(x0, yPk);              // вертикальный скачок на пик
                    pushNode(cumMs, cumScaled, x0, yPk);
                    const float ht = 5.7f * rateVal;
                    cumMs += ht; cumScaled += ht;
                    const float xh = xForTimeMs(cumMs);
                    rampPath.lineTo(xh, yPk);              // ровная полка на пике
                    pushNode(cumMs, cumScaled, xh, yPk);
                    // Бэклог §9.2: при i==0 условие истинно только для keyOffSegmentIdx==1;
                    // все текущие вызыватели ramp-hold ставят 4 (WaveEg) — ветка не срабатывает.
                    // Оставлена корректной на случай idx=1 (не мёртвый код, а запас).
                    if (i == keyOffSegmentIdx - 1)
                        keyOffX = xh;
                    continue;
                }

                // Атака (i==0, R1) = ×1; спады/релиз (R2/R3/R4/RR1) = ×3 (измерено на железе).
                const float mult = (i == 0) ? 1.0f : 3.0f;
                cumMs     += rateValueToAttackMs(rateVal)          * mult;   // рисунок (опорная нота)
                cumScaled += rateValueToAttackMs(effRate(rateVal)) * mult;   // шарик (с учётом PARS)
                const float x  = xForTimeMs(cumMs);
                const float yy = yFor(arraySegment[i]->getLevel());
                rampPath.lineTo(x, yy);
                pushNode(cumMs, cumScaled, x, yy);
                if (i == keyOffSegmentIdx - 1)
                    keyOffX = x;
            }
            const float x = xForTimeMs(cumMs);
            rampPath.lineTo(x, h + 4.0f);
            rampPath.closeSubPath();

            ColourGradient rampGrad { Theme::accent.withAlpha(0.75f), (float)(getWidth() / 2), 0,
                                      Theme::accent.darker(0.8f).withAlpha(0.125f), (float)(getWidth() / 2), h, false };
            g.setGradientFill(rampGrad);
            g.fillPath(rampPath);
            g.setColour(Theme::accent.withAlpha(0.88f));
            g.strokePath(rampPath, PathStrokeType(2.5f));

            if (keyOffX > 0)
            {
                g.setColour(Theme::amber.withAlpha(0.56f));
                for (float ky = 0; ky < h; ky += 9.0f)
                    g.drawLine(keyOffX, ky, keyOffX, jmin(ky + 5.0f, h), 1.5f);
                g.setColour(Theme::amber.withAlpha(0.69f));
                g.drawFittedText("KeyOff", (int)keyOffX - 24, 16, 48, 11, Justification::centred, 1);
            }

            // «Шарик»-плейхед: позиция от АБСОЛЮТНОГО времени (now - noteOnTime),
            // не накапливаем по кадрам (защита от дрейфа при просадке FPS).
            if (egph::gNoteOn.load(std::memory_order_acquire) && nodeCount >= 2)
            {
                const double elapsed = Time::getMillisecondCounterHiRes()
                                       - egph::gNoteOnTimeMs.load(std::memory_order_relaxed);

                // Сегмент ищем по МАСШТАБИРОВАННОМУ времени (учёт PARS).
                // Пока клавиша держится — не уходим за key-off (сустейн/полка).
                const int   lastIdx   = jmin(nodeCount - 1, jmax(1, keyOffSegmentIdx));
                const float keyOnEnd  = nodeMsScaled[lastIdx];
                const float t         = jlimit(0.0f, keyOnEnd, (float) elapsed);

                int k = 1;
                while (k < lastIdx && nodeMsScaled[k] < t) ++k;

                // Позиция = доля времени сегмента вдоль отрезка кривой.
                // Так высота шарика = реальная громкость в этот момент (Y линейна по уровню).
                const float segDur = nodeMsScaled[k] - nodeMsScaled[k - 1];
                const float f = (segDur > 0.001f)
                                    ? jlimit(0.0f, 1.0f, (t - nodeMsScaled[k - 1]) / segDur)
                                    : 0.0f;
                const float bx = nodeX[k - 1] + (nodeX[k] - nodeX[k - 1]) * f;
                const float by = nodeY[k - 1] + (nodeY[k] - nodeY[k - 1]) * f;

                g.setColour(Theme::text.withAlpha(0.38f));
                g.fillEllipse(bx - 8.0f, by - 8.0f, 16.0f, 16.0f);   // ореол
                g.setColour(Theme::text);
                g.fillEllipse(bx - 5.0f, by - 5.0f, 10.0f, 10.0f);
                g.setColour(Theme::bg);
                g.drawEllipse(bx - 5.0f, by - 5.0f, 10.0f, 10.0f, 1.5f);
            }

            g.setColour(Theme::text);
            g.drawText(strName, getLocalBounds(), Justification::topRight, true);
            return;
        }

        // Envelope path — Y increases downward (screen coords)
        // intLevel 50% = SY99 level 0 (center line), 0% = bottom, 100% = top
        g.setColour(Theme::accent);
        Path myPath;
        if (boolModeHold)
        {
            myPath.startNewSubPath(-8, getHeight() + 8);
            myPath.lineTo(0, arraySegment[0]->getPositionY() + 8 + arraySegment[0]->getY());
        }
        else
        {
            myPath.startNewSubPath(-4, getHeight() + 4);
            myPath.lineTo(0, getHeight() - 8);
        }

        for (int i = 0; i < arraySegment.size(); i++)
        {
            int w = arraySegment[i]->getPositionX() + 8 + arraySegment[i]->getX();
            int y = arraySegment[i]->getPositionY() + 8 + arraySegment[i]->getY();
            myPath.lineTo(w, y);
        }

        int wgrid = (arraySegment[arraySegment.size()-1]->getPositionX()
                     + arraySegment[arraySegment.size()-1]->getX()) + 8;
        int releaseEndX = wgrid + ((getWidth() / (arraySegment.size() + 1) * intRelease) / 100);
        float releaseEndY = (float)(getHeight() * (100 - intReleaseLevel) / 100);
        myPath.lineTo(releaseEndX, releaseEndY);
        myPath.lineTo(releaseEndX, (float)(getHeight() + 4));
        myPath.closeSubPath();

        // Fill area under the curve — gradient bright orange at top, fade down
        ColourGradient fillGrad { Theme::accent.withAlpha(0.75f), static_cast<float>(getWidth() / 2), 0,
                                  Theme::accent.darker(0.8f).withAlpha(0.125f), static_cast<float>(getWidth() / 2),
                                  static_cast<float>(getHeight()), false };
        g.setGradientFill(fillGrad);
        g.fillPath(myPath);

        // Stroke on top
        g.setColour(Theme::accent.withAlpha(0.88f));
        g.strokePath(myPath, PathStrokeType(2.5f));

        // Vertical dashed line at key-off boundary
        if (keyOffSegmentIdx >= 0 && keyOffSegmentIdx < arraySegment.size())
        {
            int koffX = arraySegment[keyOffSegmentIdx]->getPositionX() + 8 + arraySegment[keyOffSegmentIdx]->getX();
            g.setColour(Theme::amber.withAlpha(0.56f));
            float dashH = 5.0f, gapH = 4.0f;
            for (float ky = 0; ky < getHeight(); ky += dashH + gapH)
                g.drawLine((float)koffX, ky, (float)koffX, jmin(ky + dashH, (float)getHeight()), 1.5f);
            g.setColour(Theme::amber.withAlpha(0.69f));
            g.drawFittedText("KeyOff", koffX - 24, 16, 48, 11, Justification::centred, 1);
        }

        // SLP sustain loop bracket: spans from seg[intLoopPoint] → seg[keyOffSegmentIdx] (L4)
        // Drawn as a coloured bar at the top of the widget with a return arrow.
        if (intLoopPoint >= 1
            && keyOffSegmentIdx > intLoopPoint
            && intLoopPoint < (int)arraySegment.size()
            && keyOffSegmentIdx < (int)arraySegment.size())
        {
            int slpX  = arraySegment[intLoopPoint]->getPositionX()
                        + 8 + arraySegment[intLoopPoint]->getX();
            int koffX = arraySegment[keyOffSegmentIdx]->getPositionX()
                        + 8 + arraySegment[keyOffSegmentIdx]->getX();

            if (slpX < koffX)
            {
                const int barY = 30, barH = 9;

                // Fill
                g.setColour(Theme::cyan.withAlpha(0.21f));
                g.fillRect(slpX, barY, koffX - slpX, barH);
                // Border
                g.setColour(Theme::cyan.withAlpha(0.63f));
                g.drawRect((float)slpX, (float)barY,
                           (float)(koffX - slpX), (float)barH, 1.5f);
                // Vertical ticks at loop boundary
                g.drawLine((float)slpX,  (float)barY, (float)slpX,  (float)(barY + barH + 5), 1.5f);
                g.drawLine((float)koffX, (float)barY, (float)koffX, (float)(barY + barH + 5), 1.5f);
                // Return arrow pointing from L4 back to SLP
                const float midY = barY + barH * 0.5f;
                g.drawArrow({ (float)koffX, midY, (float)slpX, midY }, 1.0f, 5.0f, 5.0f);
                // Label
                if (koffX - slpX > 22)
                    g.drawFittedText(CharPointer_UTF8("\xe2\x86\xba"),
                                     slpX + 2, barY, koffX - slpX - 4, barH,
                                     Justification::centred, 1);
            }
        }

        g.setColour(Theme::text);
        g.drawText(strName, getLocalBounds(), Justification::topRight, true);

        g.setColour(Theme::text.withAlpha(0.5f));
        g.drawFittedText("Rel: " + String(intRelease),
                         getWidth() - 60, 4, 56, 14, Justification::right, 1);
    }
    void setR4 (bool enable, int rate)
    {
        
    }
    void setL1 (int level)
    {
        arraySegment[0]->setLevel(level);
    }
    int getL1 ()
    {
        return arraySegment[0]->getLevel();
    }
    void setRelease(int release)
    {
    //    Logger::writeToLog("setRelease " + String(release));
        intRelease = release;
        repaint();
    }
    int getRelease ()
    {
        return intRelease;
    }
    void setReleaseLevel(int level)
    {
        intReleaseLevel = level;
        repaint();
    }
    int getReleaseLevel()
    {
        return intReleaseLevel;
    }
    void setName(String name)
    {
        strName = name;
    }
    String getName()
    {
        return strName;
    }
    void setEasyDraw (bool easyDraw)
    {
        boolEasyDraw = easyDraw;
        resized();
    }
    /** RAMP-режим: кривая строится кумулятивно из (rate, level) сегментов,
        стартовая точка зафиксирована на левом краю. Хуки скрываются. */
    void setRampMode(bool on)
    {
        boolRampMode = on;
        for (auto* s : arraySegment)
            s->setVisible(! on);
        repaint();
    }
    /** Стартовый уровень кривой в ramp-режиме (проценты 0-100). */
    void setStartLevelPct(int pct)
    {
        intStartLevelPct = jlimit(0, 100, pct);
        repaint();
    }
    /** Hold-режим для ramp-графика: первый сегмент = мгновенный подъём на пик +
        линейная полка HT (5.7 мс/ед от значения R1), затем спады. */
    void setRampHold(bool on)
    {
        boolRampHold = on;
        repaint();
    }
    /** PARS / rate scaling (Slope, -7..+7). Влияет ТОЛЬКО на скорость бега «шарика»
        по высоте сыгранной ноты (форма кривой рисуется для опорной ноты). */
    void setRateScaling(int rs)
    {
        intRateScaling = jlimit(-7, 7, rs);
    }
    void setModeHold(bool trueOrFalse)
    {
        boolModeHold = trueOrFalse;
        repaint();
    }
    void setKeyOffSegment(int idx)
    {
        keyOffSegmentIdx = idx;
        repaint();
    }

    // HT = Key-On Delay Time: flat hold at L0 before the EG starts moving.
    // Visually shifts all segments right by a proportional amount when boolModeHold=true.
    void setHoldTime(int ht)
    {
        intHoldTime = jmax(0, ht);
        resized();
        repaint();
    }
    int getHoldTime() const { return intHoldTime; }

    // SLP = Sustain Loop Point: loop from L4 back to L(slp) while key is held.
    // slp in 1..4 draws a loop bracket; 0 or negative disables the indicator.
    void setLoopPoint(int slp)
    {
        intLoopPoint = (slp >= 1) ? slp : -1;
        repaint();
    }
    int getLoopPoint() const { return intLoopPoint; }

    void clearSegments()
    {
        for (int i = 0; i < arraySegment.size(); i++)
            arraySegment[i]->removeChangeListener(this);
        arraySegment.clear();
        repaint();
    }
    int getSegmentCount() const { return arraySegment.size(); }
    int getSegmentLevel(int idx) const
    {
        if (idx >= 0 && idx < arraySegment.size())
            return arraySegment[idx]->getLevel();
        return 0;
    }
    int getSegmentRate(int idx) const
    {
        if (idx >= 0 && idx < arraySegment.size())
            return arraySegment[idx]->getRate();
        return 0;
    }
    void setSegmentLevel(int idx, int level)
    {
        if (idx >= 0 && idx < arraySegment.size())
            arraySegment[idx]->setLevel(level);
    }
    void setSegmentRate(int idx, int rate)
    {
        if (idx >= 0 && idx < arraySegment.size())
            arraySegment[idx]->setValue(rate, arraySegment[idx]->getLevel());
    }
    void addSegment(int level, int rate, String name,int rateRange, int sysexRate[0],int levelRange, int sysexLevel[0])
    {
        auto* segment = arraySegment.add (new Segment);
        
        addAndMakeVisible(segment);
        segment->addChangeListener(this);
        segment->setMidiSysexRate(sysexRate);
        segment->setMidiSysexLevel(sysexLevel);
        segment->setValue(rate, level);
        segment->setRange (rateRange, levelRange); // 100 % = Range
        segment->setName(name);
        segment->setVisible(! boolRampMode);  // в ramp-режиме хуки скрыты
        
  //      arrayHook[arrayHook.size()]->setTopRightPosition(getWidth(), getHeight());
/*
        int wgrid = getWidth()/arraySegment.size();
        for(int i = 0; i < arraySegment.size();i++)
        {
     
        arraySegment[i]->setBounds(getWidth()-wgrid, 0, wgrid, getHeight());
        }
*/        
    }
    void resized() override
    {
        DBG("SADSR resized: " + getBounds().toString()
            + "  segments=" + String(arraySegment.size()));

        if (arraySegment.isEmpty()) return;

        const int segCount = arraySegment.size();

        // HT pre-delay: reserve a proportional strip on the left.
        // At HT=63 (max) the strip equals one segment-width.
        // Only applied when boolModeHold is active (Pan EG).
        const int segWidthFull = getWidth() / (segCount + 1);
        const int htX = (intHoldTime > 0 && boolModeHold)
                            ? (intHoldTime * segWidthFull) / 63
                            : 0;

        // Reduce per-segment width so total content fits within getWidth()
        const int segWidth = (htX > 0) ? (getWidth() - htX) / (segCount + 1)
                                        : segWidthFull;

        int w = htX;
        for (int i = 0; i < segCount; i++)
        {
            if (i > 0)
                w = w + arraySegment[i - 1]->getPositionX() + 16;
            arraySegment[i]->setBounds(w, 0, segWidth, getHeight());
        }
    }


private:
    //==============================================================================
    // Your private member variables go here...
    String strName {"Name "};
    bool boolModeHold = false;
    bool boolR4Enable = false;
    bool boolEasyDraw = false;
    int intR4Rate;
    int intRelease = 0;
    int intReleaseLevel = 50;
    int keyOffSegmentIdx = 4;
    int intHoldTime  = 0;   // HT: Key-On Delay Time (0..63), shifts segments right when boolModeHold
    int intLoopPoint = -1;  // SLP: sustain loop start segment index (1-4 for L1..L4, -1 = off)
    bool boolRampMode = false;   // правильная Yamaha-семантика: rate = длительность рампы
    bool boolRampHold = false;   // hold-режим: первый сегмент = полка HT вместо атаки R1
    int intStartLevelPct = 0;    // стартовый уровень кривой в ramp-режиме (0-100%)
    int intRateScaling   = 0;    // PARS/Slope (-7..+7) — масштаб скорости шарика по ноте

    std::unique_ptr<VBlankAttachment> vblank;   // перерисовка по кадрам (шарик)
    bool wasNoteActive = false;

    OwnedArray<Segment> arraySegment;

    
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SADSR)
};

