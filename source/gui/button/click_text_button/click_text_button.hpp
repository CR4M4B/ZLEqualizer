// Copyright (C) 2026 - zsliu98
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <utility>

#include "click_text_button_laf.hpp"

namespace zlgui::button {
    class ClickTextButton final : public juce::Component {
    public:
        explicit ClickTextButton(UIBase& base,
                                 const juce::String& text = "",
                                 const juce::String& tooltip_text = "") :
            look_and_feel_(base) {
            button_.setButtonText(text);
            button_.setLookAndFeel(&look_and_feel_);

            addAndMakeVisible(button_);

            if (tooltip_text.length() > 0) {
                button_.setTooltip(tooltip_text);
            }

            setInterceptsMouseClicks(false, true);
        }

        ~ClickTextButton() override = default;

        void resized() override {
            button_.setBounds(getLocalBounds());
        }

        juce::TextButton& getButton() { return button_; }

        ClickTextButtonLookAndFeel& getLAF() { return look_and_feel_; }

        void setBackgroundPainter(ClickTextButtonLookAndFeel::BackgroundPainter painter) {
            look_and_feel_.setBackgroundPainter(std::move(painter));
            button_.repaint();
        }

    private:
        ClickTextButtonLookAndFeel look_and_feel_;
        juce::TextButton button_;
    };
}
