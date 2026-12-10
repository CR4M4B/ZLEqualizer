// Copyright (C) 2026 - zsliu98
// SPDX-License-Identifier: Apache-2.0

#include "colour_map_selector.hpp"

namespace zlgui::colour_selector {
    ColourMapSelector::ColourMapSelector(zlgui::UIBase& base, const float box_width)
        : base_(base),
          map_box_(base_.getColourMapNames(), base_),
          map_box_width_p_(box_width) {
        addAndMakeVisible(map_box_);
        map_box_.getBox().addListener(this);
    }

    void ColourMapSelector::paint(juce::Graphics& g) {
        const auto selected_idx = map_box_.getBox().getSelectedItemIndex();
        if (selected_idx < 0) {
            return;
        }
        auto bound = getLocalBounds().toFloat();

        bound.removeFromLeft(bound.getWidth() * map_box_width_p_ + base_.getFontSize());
        g.setColour(base_.getTextColour().withAlpha(.875f));
        g.fillRect(bound);
        bound = bound.withSizeKeepingCentre(bound.getWidth() - base_.getFontSize() * .375f,
                                            bound.getHeight() - base_.getFontSize() * .375f);
        const auto& current_colour_map = base_.getColourMap(static_cast<size_t>(selected_idx));
        const auto single_colour_map_width = bound.getWidth() / static_cast<float>(current_colour_map.size());
        for (const auto& colour : current_colour_map) {
            g.setColour(colour);
            g.fillRect(bound.removeFromLeft(single_colour_map_width));
        }
    }

    void ColourMapSelector::resized() {
        auto bound = getLocalBounds().toFloat();
        const auto box_bound = bound.removeFromLeft(bound.getWidth() * map_box_width_p_);
        map_box_.setBounds(box_bound.toNearestInt());
    }

    void ColourMapSelector::comboBoxChanged(juce::ComboBox*) {
        repaint();
    }
} // zlgui
