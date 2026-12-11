// Copyright (C) 2026 - zsliu98
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "../interface_definitions.hpp"

namespace zlgui::tooltip {
    class TooltipLookAndFeel final : public juce::LookAndFeel_V4 {
    public:
        enum class Style { kPlain, kShadowed };

        explicit TooltipLookAndFeel(UIBase& base, const Style style = Style::kPlain)
            : base_(base), style_(style) {
        }

        juce::Rectangle<int> getTooltipBounds(const juce::String& tip_text,
                                              const juce::Point<int> screen_pos,
                                              const juce::Rectangle<int> parent_area) override {
            const auto tl = getTipTextLayout(tip_text,
                                             static_cast<float>(parent_area.getWidth()) * .4f,
                                             static_cast<float>(parent_area.getHeight()) * .4f);
            const auto w = static_cast<int>(std::ceil(tl.getWidth() + base_.getFontSize() * .25f));
            const auto h = static_cast<int>(std::ceil(tl.getHeight() + base_.getFontSize() * .25f));
            const auto padding = (style_ == Style::kShadowed ? 2 : 1)
                * static_cast<int>(std::round(base_.getFontSize() * kPaddingScale));
            if (screen_pos.x > parent_area.getCentreX()
                && (style_ == Style::kShadowed || screen_pos.y < parent_area.getCentreY())) {
                return {
                    parent_area.getX(),
                    parent_area.getY(),
                    w + 2 * padding, h + 2 * padding
                };
            } else {
                return {
                    parent_area.getRight() - w - 2 * padding,
                    parent_area.getY(),
                    w + 2 * padding, h + 2 * padding
                };
            }
        }

        void drawTooltip(juce::Graphics& g, const juce::String& text, const int width, const int height) override {
            const auto padding = std::round(base_.getFontSize() * kPaddingScale);
            juce::Rectangle<float> bound{static_cast<float>(width), static_cast<float>(height)};
            if (style_ == Style::kShadowed) {
                bound = {padding, 0.f, static_cast<float>(width) - 2.f * padding,
                         static_cast<float>(height) - padding};
                const juce::DropShadow shadow{base_.getBackgroundColour().withAlpha(.9f),
                                              std::max(1, static_cast<int>(std::ceil(padding))),
                                              {0, 0}};
                const auto corner_size = std::max(1.f, padding);
                juce::Path path;
                path.addRoundedRectangle(bound.getX(), bound.getY(), bound.getWidth(), bound.getHeight(),
                                         corner_size, corner_size, false, false, true, true);
                shadow.drawForPath(g, path);
            } else {
                // compact dark card with a hairline frame
                const auto corner = std::max(2.f, padding * .8f);
                const auto hairline = std::max(1.f, std::round(base_.getFontSize() * .055f));
                const auto card = bound.reduced(hairline);
                g.setColour(base_.getBackgroundColour().interpolatedWith(base_.getTextColour(), .06f).withAlpha(.96f));
                g.fillRoundedRectangle(card, corner);
                g.setColour(base_.getTextColour().withAlpha(.14f));
                g.drawRoundedRectangle(card.reduced(hairline * .5f), corner, hairline);
            }
            bound = bound.reduced(padding);
            const auto tl = getTipTextLayout(text, bound.getWidth(), bound.getHeight());
            tl.draw(g, bound);
        }

    private:
        UIBase& base_;
        const Style style_;

        static constexpr float kPaddingScale = .5f;

        [[nodiscard]] juce::TextLayout getTipTextLayout(const juce::String& text,
                                                        const float w, const float h) const {
            juce::AttributedString s;
            s.setJustification(juce::Justification::centredLeft);
            s.append(text, juce::FontOptions(base_.getFontSize() * 1.5f * kStudioTextScale), base_.getTextColour().withAlpha(.9f));
            juce::TextLayout tl;
            tl.createLayout(s, w, h);
            return tl;
        }
    };
}
