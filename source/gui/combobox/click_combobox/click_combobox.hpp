// Copyright (C) 2026 - zsliu98
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include "../../interface_definitions.hpp"
#include "../../drawable/tinted_drawable.hpp"

namespace zlgui::combobox {
    class ClickCombobox final : public juce::Component,
                                public juce::SettableTooltipClient,
                                private juce::ComboBox::Listener {
    public:
        ClickCombobox(UIBase& base, const std::vector<std::string>& choices, const juce::String& tooltip_text = "",
                      const std::vector<juce::String>& item_labels = {});

        ClickCombobox(UIBase& base, std::vector<std::unique_ptr<juce::Drawable>> choices,
                      const juce::String& tooltip_text = "",
                      const std::vector<juce::String>& item_labels = {});

        ~ClickCombobox() override;

        void paint(juce::Graphics& g) override;

        juce::ComboBox& getBox() { return combo_box_; }

        void setSizeScale(float width_scale, float height_scale);

    private:
        UIBase& base_;
        juce::ComboBox combo_box_;
        std::vector<juce::String> item_labels_;

        std::vector<juce::String> choice_text_;
        std::vector<TintedDrawable> choice_icons_;

        float width_scale_{1.f}, height_scale_{1.f};

        void mouseDown(const juce::MouseEvent& event) override;

        void comboBoxChanged(juce::ComboBox*) override;
    };
} // zlgui
