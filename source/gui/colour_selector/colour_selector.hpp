// Copyright (C) 2026 - zsliu98
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_gui_extra/juce_gui_extra.h>
#include "../interface_definitions.hpp"
#include "../calloutbox/call_out_box_laf.hpp"

namespace zlgui::colour_selector {
    class ColourSelector final : public juce::Component,
                                 private juce::ChangeListener {
    public:
        explicit ColourSelector(zlgui::UIBase& base, juce::Component& parent,
                                float width_s = 12.f, float height_s = 10.f);

        ~ColourSelector() override;

        void paint(juce::Graphics& g) override;

        void mouseDown(const juce::MouseEvent& event) override;

        void setColour(const juce::Colour c) {
            colour_ = c;
            repaint();
        }

        void setOpacity(const float x) {
            colour_ = colour_.withAlpha(x);
            repaint();
        }

        [[nodiscard]] juce::Colour getColour() const {
            return colour_;
        }

    private:
        zlgui::UIBase& base_;
        zlgui::CallOutBoxLAF laf_;
        juce::Component& parent_ref_;
        float selector_width_s_, selector_height_s_;
        juce::Component::SafePointer<juce::ColourSelector> active_selector_;
        juce::Component::SafePointer<juce::CallOutBox> callout_box_;

        void closePopup();
        void changeListenerCallback(juce::ChangeBroadcaster* source) override;

        juce::Colour colour_ = juce::Colours::red;
    };
} // zlgui
