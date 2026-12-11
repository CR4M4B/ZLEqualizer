// Copyright (C) 2026 - zsliu98
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include "../interface_definitions.hpp"

namespace zlgui {
    class CallOutBoxLAF final : public juce::LookAndFeel_V4 {
    public:
        explicit CallOutBoxLAF(UIBase& base) : base_(base) {
        }

        void drawCallOutBoxBackground(juce::CallOutBox& box, juce::Graphics& g,
                                      const juce::Path&,
                                      juce::Image&) override {
            g.setColour(base_.getBackgroundColour());
            g.fillRoundedRectangle(box.getLocalBounds().toFloat(), base_.getFontSize() * .5f);
        }

        int getCallOutBoxBorderSize(const juce::CallOutBox&) override {
            return 0;
        }

        float getCallOutBoxCornerSize(const juce::CallOutBox&) override {
            return 0.f;
        }

    private:
        UIBase& base_;
    };
}
