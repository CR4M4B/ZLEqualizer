// Copyright (C) 2026 - zsliu98
// This file is part of ZLEqualizer
//
// ZLEqualizer is free software: you can redistribute it and/or modify it under the terms of the GNU Affero General Public License Version 3 as published by the Free Software Foundation.
//
// ZLEqualizer is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU Affero General Public License for more details.
//
// You should have received a copy of the GNU Affero General Public License along with ZLEqualizer. If not, see <https://www.gnu.org/licenses/>.

#include "background_panel.hpp"

namespace zlpanel {
    BackgroundPanel::BackgroundPanel(PluginProcessor& p,
                                     zlgui::UIState& base,
                                     const multilingual::TooltipHelper& tooltip_helper) :
        base_(base) {
        juce::ignoreUnused(p, tooltip_helper);
        setInterceptsMouseClicks(false, false);
        lookAndFeelChanged();
    }

    void BackgroundPanel::paint(juce::Graphics& g) {
        g.fillAll(base_.gui.getBackgroundColour());
        drawDisplayGlow(g);
        if (freq_max_ <= 10.0) {
            return;
        }
        drawFreqs(g);
        drawDBs(g);
    }

    void BackgroundPanel::updateSampleRate(const double sample_rate) {
        freq_max_ = freq_helper::getFFTMax(sample_rate);
        repaint();
    }

    void BackgroundPanel::setFrequencyLabelsVisible(const bool visible) {
        if (frequency_labels_visible_ != visible) {
            frequency_labels_visible_ = visible;
            repaint();
        }
    }

    void BackgroundPanel::drawFreqs(juce::Graphics& g) const {
        auto bound = getLocalBounds().toFloat();
        const auto full_width = bound.getWidth();
        bound.setWidth(bound.getWidth() * kFFTSizeOverWidth);
        // draw freq grid: faint minor lines + hairline major lines
        const auto thickness = base_.gui.getFontSize() * 0.08f;
        const auto minor_thickness = base_.gui.getFontSize() * 0.06f;
        juce::RectangleList<float> minor_rect_list;
        for (const auto& freq : kMinorFreqValues) {
            const auto p = std::log(static_cast<double>(freq) * .1) / std::log(freq_max_ * .1);
            const auto rect = juce::Rectangle(static_cast<float>(p) * bound.getWidth() - minor_thickness * .5f,
                                              0.f, minor_thickness, bound.getHeight());
            if (rect.getRight() > full_width) {
                break;
            }
            minor_rect_list.add(rect);
        }
        g.setColour(minor_grid_colour_);
        g.fillRectList(minor_rect_list);
        juce::RectangleList<float> rect_list;
        for (const auto& freq : kFreqValues) {
            const auto p = std::log(static_cast<double>(freq) * .1) / std::log(freq_max_ * .1);
            const auto rect = juce::Rectangle(static_cast<float>(p) * bound.getWidth() - thickness * .5f, 0.f,
                                              thickness, bound.getHeight());
            if (rect.getRight() > full_width) {
                break;
            }
            rect_list.add(rect);
        }
        g.setColour(grid_colour_);
        g.fillRectList(rect_list);
        // The header supplies the top fade; keep the footer fade here.
        juce::ColourGradient gradient;
        gradient.point1 = juce::Point<float>(bound.getX(), bound.getY());
        gradient.point2 = juce::Point<float>(bound.getX(), bound.getBottom());
        gradient.isRadial = false;
        gradient.clearColours();
        gradient.addColour(0.0, base_.gui.getBackgroundColour().withAlpha(0.f));
        gradient.addColour(1.f - 2.f * base_.gui.getFontSize() / bound.getHeight(),
                           base_.gui.getBackgroundColour().withAlpha(0.f));
        gradient.addColour(1.f - base_.gui.getFontSize() / bound.getHeight(),
                           base_.gui.getBackgroundColour().withAlpha(1.f));
        gradient.addColour(1.0, base_.gui.getBackgroundColour().withAlpha(1.f));
        g.setGradientFill(gradient);
        g.fillRect(getLocalBounds());
        if (!frequency_labels_visible_) {
            return;
        }
        // draw freq labels
        g.setColour(base_.gui.getTextColour().withAlpha(.45f));
        g.setFont(base_.gui.getFontSize() * 1.15f);
        const auto label_y0 = bound.getBottom() - base_.gui.getFontSize() * 1.15f;
        const auto label_height = base_.gui.getFontSize() * 1.1f;
        for (const auto& freq : kFreqValues) {
            const auto label = freq < 1000.f ? juce::String(freq) : juce::String(std::round(freq * 0.001f)) + "K";
            const auto label_width = freq < 20000.f
                ? base_.gui.getFontSize() * 3.f
                : juce::GlyphArrangement::getStringWidth(g.getCurrentFont(), label) * 1.1f;
            const auto p = std::log(static_cast<double>(freq) * .1) / std::log(freq_max_ * .1);
            const auto rect = juce::Rectangle(static_cast<float>(p) * bound.getWidth() - label_width * .5f, label_y0,
                                              label_width, label_height);
            if (rect.getRight() > full_width) {
                break;
            }
            g.drawText(freq < 1000.f ? juce::String(freq) : juce::String(std::round(freq * 0.001f)) + "K",
                       rect, juce::Justification::centredBottom, false);
        }
    }

    void BackgroundPanel::drawDBs(juce::Graphics& g) const {
        const auto bound = getLocalBounds().withTrimmedTop(getTopPanelHeight(base_.gui.getFontSize())).toFloat();
        const auto thickness = base_.gui.getFontSize() * 0.08f;
        auto y0 = bound.getY() + base_.gui.getFontSize() * kDraggerScale - thickness * .5f;
        const auto unit_height = (bound.getHeight() - 2.f * base_.gui.getFontSize() * kDraggerScale
            - static_cast<float>(getBottomAreaHeight(base_.gui.getFontSize()))) / 6.f;

        juce::RectangleList<float> rect_list;
        juce::Rectangle<float> zero_db_rect;
        int line_idx = 0;
        while (y0 + thickness < bound.getBottom() - base_.gui.getFontSize() * 3.f) {
            if (line_idx == 3) {
                // the middle line is 0 dB, give it a bit more presence
                zero_db_rect = {0.f, y0, bound.getWidth(), thickness};
            } else {
                rect_list.add(0.f, y0, bound.getWidth(), thickness);
            }
            y0 += unit_height;
            ++line_idx;
        }
        g.setColour(grid_colour_);
        g.fillRectList(rect_list);
        if (!zero_db_rect.isEmpty()) {
            g.setColour(zero_db_colour_);
            g.fillRect(zero_db_rect);
        }
    }

    void BackgroundPanel::drawDisplayGlow(juce::Graphics& g) const {
        // soft light pool in the middle of the display; fades to the plain background at the edges,
        // so the panels that blend into the background colour do not show seams
        const auto bound = getLocalBounds().toFloat();
        if (bound.isEmpty()) {
            return;
        }
        const auto background = base_.gui.getBackgroundColour();
        const auto centre = juce::Point<float>(bound.getCentreX(), bound.getY() + bound.getHeight() * .3f);
        const auto radius = std::max(bound.getWidth(), bound.getHeight()) * .62f;
        juce::ColourGradient glow(background.interpolatedWith(base_.gui.getTextColour(), .045f), centre,
                                  background.withAlpha(0.f), centre.translated(radius, 0.f), true);
        glow.addColour(.55, background.interpolatedWith(base_.gui.getTextColour(), .025f));
        g.setGradientFill(glow);
        g.fillRect(bound);
    }

    void BackgroundPanel::lookAndFeelChanged() {
        const auto grid_colour = base_.getColourByIdx(zlgui::ColourIdx::kGridColour);
        const auto background_colour = base_.gui.getBackgroundColour();
        const auto blend = [&](const float alpha) {
            const auto a = std::clamp(alpha, 0.f, 1.f);
            return juce::Colour::fromFloatRGBA(
                grid_colour.getFloatRed() * a + background_colour.getFloatRed() * (1.f - a),
                grid_colour.getFloatGreen() * a + background_colour.getFloatGreen() * (1.f - a),
                grid_colour.getFloatBlue() * a + background_colour.getFloatBlue() * (1.f - a),
                1.f);
        };
        const auto alpha = grid_colour.getFloatAlpha();
        grid_colour_ = blend(alpha);
        minor_grid_colour_ = blend(alpha * .45f);
        zero_db_colour_ = blend(alpha * 1.9f);
    }
}
