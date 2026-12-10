// Copyright (C) 2026 - zsliu98
// This file is part of ZLSpectrumEqualizer
//
// ZLSpectrumEqualizer is free software: you can redistribute it and/or modify it under the terms of the GNU Affero General Public License Version 3 as published by the Free Software Foundation.
//
// ZLSpectrumEqualizer is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU Affero General Public License for more details.
//
// You should have received a copy of the GNU Affero General Public License along with ZLSpectrumEqualizer. If not, see <https://www.gnu.org/licenses/>.

#include "panel_background.hpp"

#include <utility>

#include "../helper/panel_constants.hpp"

namespace zlpanel {
    namespace {
        constexpr auto kSurfaceTint = .05f;
    }

    PanelBackground::PanelBackground(zlgui::UIState& base, const float shadow_alpha) :
        base_(base), shadow_alpha_(shadow_alpha) {
        setInterceptsMouseClicks(false, false);
        setAlpha(.93f);
    }

    void PanelBackground::paint(juce::Graphics& g) {
        const auto padding = getPaddingSize(base_.gui.getFontSize());
        const auto bound = getLocalBounds().reduced(padding).toFloat();
        const auto corner = static_cast<float>(padding) * 1.15f;
        const auto hairline = std::max(1.f, std::round(base_.gui.getFontSize() * .055f));
        juce::Path path;
        path.addRoundedRectangle(bound, corner);

        // floating glass card: deep soft shadow, satin fill lit from above, hairline frame
        const juce::DropShadow shadow{juce::Colours::black.withAlpha(std::min(1.f, shadow_alpha_ * 1.3f)),
                                      juce::roundToInt(static_cast<float>(padding) * 1.8f),
                                      {0, juce::roundToInt(static_cast<float>(padding) * .45f)}};
        shadow.drawForPath(g, path);

        const auto background = base_.gui.getBackgroundColour();
        const auto text = base_.gui.getTextColour();
        const auto tint = paints_surfaces_ ? kSurfaceTint * 1.6f : kSurfaceTint;
        juce::ColourGradient fill(background.interpolatedWith(text, tint * 2.1f), bound.getX(), bound.getY(),
                                  background.interpolatedWith(text, tint * .9f), bound.getX(), bound.getBottom(),
                                  false);
        g.setGradientFill(fill);
        g.fillPath(path);

        juce::Path frame;
        frame.addRoundedRectangle(bound.reduced(hairline * .5f), corner - hairline * .5f);
        juce::ColourGradient frame_fill(text.withAlpha(.16f), bound.getX(), bound.getY(),
                                        text.withAlpha(.06f), bound.getX(), bound.getBottom(), false);
        g.setGradientFill(frame_fill);
        g.strokePath(frame, juce::PathStrokeType(hairline));

        if (paints_surfaces_) {
            g.setColour(background.withAlpha(.85f));
            for (const auto& surface_bound : surface_bounds_) {
                g.fillRoundedRectangle(surface_bound.toFloat(), corner * .6f);
            }
        }
        for (const auto& field : field_bounds_) {
            drawField(g, field.toFloat(), hairline);
        }
    }

    void PanelBackground::drawField(juce::Graphics& g, const juce::Rectangle<float> field, const float hairline) const {
        // raised control field (selectors, small buttons): a slightly lighter satin plate with a lit top edge
        if (field.isEmpty()) {
            return;
        }
        const auto background = base_.gui.getBackgroundColour();
        const auto text = base_.gui.getTextColour();
        const auto corner = std::min(field.getHeight() * .3f, base_.gui.getFontSize() * .45f);
        g.setColour(juce::Colours::black.withAlpha(.35f));
        g.fillRoundedRectangle(field.translated(0.f, hairline), corner);
        juce::ColourGradient fill(background.interpolatedWith(text, .115f), 0.f, field.getY(),
                                  background.interpolatedWith(text, .075f), 0.f, field.getBottom(), false);
        g.setGradientFill(fill);
        g.fillRoundedRectangle(field, corner);
        juce::ColourGradient edge(text.withAlpha(.13f), 0.f, field.getY(),
                                  text.withAlpha(.03f), 0.f, field.getBottom(), false);
        g.setGradientFill(edge);
        g.drawRoundedRectangle(field.reduced(hairline * .5f), corner, hairline);
    }

    void PanelBackground::setFieldBounds(std::vector<juce::Rectangle<int>> bounds) {
        field_bounds_ = std::move(bounds);
        repaint();
    }

    void PanelBackground::setSurfaceBounds(std::vector<juce::Rectangle<int>> bounds) {
        surface_bounds_ = std::move(bounds);
        paints_surfaces_ = true;
        repaint();
    }
}
