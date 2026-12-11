// Copyright (C) 2026 - zsliu98
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include "colour_selector.hpp"
#include "../slider/compact_linear_slider/compact_linear_slider.hpp"

namespace zlgui::colour_selector {
    class ColourOpacitySelector final : public juce::Component,
                                        private juce::Slider::Listener {
    public:
        explicit ColourOpacitySelector(zlgui::UIBase& base, juce::Component& parent,
                                       bool use_opacity = true,
                                       float width_s = 12.f, float height_s = 10.f,
                                       float w1 = 0.3f, float w2 = 0.3f);

        ~ColourOpacitySelector() override;

        void resized() override;

        juce::Colour getColour() const {
            return selector_.getColour();
        }

        void setColour(const juce::Colour c) {
            selector_.setColour(c);
            slider_.getSlider().setValue(static_cast<double>(c.getFloatAlpha()));
        }

    private:
        zlgui::UIBase& base_;
        ColourSelector selector_;
        zlgui::slider::CompactLinearSlider<> slider_;
        bool opacity_on_;
        std::array<float, 2> weights_{};

        void sliderValueChanged(juce::Slider* s) override;
    };
} // zlgui
