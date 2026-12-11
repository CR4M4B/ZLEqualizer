// Copyright (C) 2026 - zsliu98
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "../interface_definitions.hpp"
#include "../combobox/compact_combobox/compact_combobox.hpp"

namespace zlgui::colour_selector {
    class ColourMapSelector final : public juce::Component,
                                    private juce::ComboBox::Listener {
    public:
        explicit ColourMapSelector(zlgui::UIBase& base, float box_width = .5f);

        void paint(juce::Graphics& g) override;

        void resized() override;

        juce::ComboBox& getBox() { return map_box_.getBox(); }

    private:
        UIBase& base_;
        combobox::CompactCombobox map_box_;
        float map_box_width_p_{.5f};

        void comboBoxChanged(juce::ComboBox* combo_box_that_has_changed) override;
    };
} // zlgui
