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
        setAlpha(.94f);
    }

    void PanelBackground::paint(juce::Graphics& g) {
        const auto padding = getPaddingSize(base_.gui.getFontSize());
        const auto bound = getLocalBounds().reduced(padding).toFloat();
        const auto corner = static_cast<float>(padding) * .8f;
        juce::Path path;
        path.addRoundedRectangle(bound, corner);

        // floating dark card: soft black drop shadow instead of a glow
        const juce::DropShadow shadow{juce::Colours::black.withAlpha(std::min(1.f, shadow_alpha_ * 1.4f)),
                                      padding, {0, padding / 3}};
        shadow.drawForPath(g, path);

        const auto background = base_.gui.getBackgroundColour();
        const auto text = base_.gui.getTextColour();
        const auto card = paints_surfaces_
                              ? background.interpolatedWith(text, kSurfaceTint)
                              : background.interpolatedWith(text, kSurfaceTint * .5f);
        juce::ColourGradient fill(card.interpolatedWith(text, .035f), bound.getX(), bound.getY(),
                                  card.interpolatedWith(juce::Colours::black, .12f), bound.getX(), bound.getBottom(),
                                  false);
        g.setGradientFill(fill);
        g.fillPath(path);

        // hairline border with a slightly brighter top edge
        const auto border_thickness = std::max(1.f, base_.gui.getFontSize() * .06f);
        g.setColour(text.withAlpha(.09f));
        g.strokePath(path, juce::PathStrokeType(border_thickness));
        juce::Path top_edge;
        top_edge.startNewSubPath(bound.getX() + corner, bound.getY() + border_thickness * .5f);
        top_edge.lineTo(bound.getRight() - corner, bound.getY() + border_thickness * .5f);
        g.setColour(text.withAlpha(.07f));
        g.strokePath(top_edge, juce::PathStrokeType(border_thickness));

        if (paints_surfaces_) {
            g.setColour(background.withAlpha(.85f));
            for (const auto& surface_bound : surface_bounds_) {
                g.fillRoundedRectangle(surface_bound.toFloat(), corner * .75f);
            }
        }
    }

    void PanelBackground::setSurfaceBounds(std::vector<juce::Rectangle<int>> bounds) {
        surface_bounds_ = std::move(bounds);
        paints_surfaces_ = true;
        repaint();
    }
}
