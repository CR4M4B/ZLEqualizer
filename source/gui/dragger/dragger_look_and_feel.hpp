// Copyright (C) 2026 - zsliu98
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include "../interface_definitions.hpp"

namespace zlgui::dragger {
    class DraggerLookAndFeel final : public juce::LookAndFeel_V4 {
    public:
        enum DraggerShape {
            kRound,
            kRectangle,
            kUpDownArrow,
            kRightArrow,
            kLeftArrow
        };

        explicit DraggerLookAndFeel(UIBase& base) : base_(base) {
        }

        void drawToggleButton(juce::Graphics& g, juce::ToggleButton& button,
                              bool should_draw_button_as_highlighted,
                              bool should_draw_button_as_down) override {
            const auto active = should_draw_button_as_down || button.getToggleState();
            const auto hovered = should_draw_button_as_highlighted || is_selected_;
            if (dragger_shape_ == kRound) {
                drawRoundNode(g, active, hovered);
            } else {
                drawShapeNode(g, active, hovered);
            }

            if (label_.length() > 0) {
                g.setColour(juce::Colours::black.withAlpha(.8f * alpha_));
                g.setFont(base_.getFontSize() * label_scale_ * kStudioTextScale);
                auto bound = button.getLocalBounds().toFloat();
                const auto radius = std::min(bound.getHeight(), bound.getWidth());
                bound = bound.withSizeKeepingCentre(radius, radius);
                g.drawText(label_, bound, juce::Justification::centred);
            }
        }

        /** Round EQ node.
         *  idle: a small saturated dot with a soft halo of its own colour;
         *  hovered / active: a larger lens - dark keyline, fine white ring, pale tinted glass and a saturated core. */
        void drawRoundNode(juce::Graphics& g, const bool active, const bool hovered) const {
            const auto bound = outline_path_.getBounds();
            if (bound.isEmpty()) {
                return;
            }
            const auto centre = bound.getCentre();
            const auto d = std::min(bound.getWidth(), bound.getHeight());
            const auto circle = [&](const float diameter) {
                return juce::Rectangle<float>(diameter, diameter).withCentre(centre);
            };
            const auto hairline = std::max(1.f, d * .06f);
            if (!active && !hovered) {
                const auto dot = circle(d * .52f);
                g.setColour(colour_.withAlpha(.22f * alpha_));
                g.fillEllipse(circle(d * .86f));
                g.setColour(colour_.brighter(.5f).withAlpha(.55f * alpha_));
                g.drawEllipse(circle(d * .7f), hairline);
                g.setColour(juce::Colours::black.withAlpha(.55f * alpha_));
                g.drawEllipse(dot.expanded(hairline * .5f), hairline);
                juce::ColourGradient fill(filling_colour_.brighter(.35f), centre.x, dot.getY(),
                                          filling_colour_.darker(.1f), centre.x, dot.getBottom(), false);
                g.setGradientFill(fill);
                g.fillEllipse(dot);
                return;
            }
            const auto lens = circle(d * (active ? .92f : .84f));
            const auto ring_width = std::max(1.25f, d * (active ? .1f : .085f));
            if (active) {
                // soft glow in the band colour
                juce::ColourGradient glow(colour_.withAlpha(.38f * alpha_), centre.x, centre.y,
                                          colour_.withAlpha(0.f), centre.x + d * .62f, centre.y, true);
                g.setGradientFill(glow);
                g.fillEllipse(circle(d * 1.24f));
            }
            g.setColour(juce::Colours::black.withAlpha(.6f * alpha_));
            g.drawEllipse(lens.expanded(ring_width * .5f + hairline * .5f), hairline);
            const auto glass = filling_colour_.interpolatedWith(juce::Colours::white, .55f);
            juce::ColourGradient glass_fill(glass.brighter(.1f), centre.x, lens.getY(),
                                            glass.darker(.08f), centre.x, lens.getBottom(), false);
            g.setGradientFill(glass_fill);
            g.fillEllipse(lens);
            g.setColour(juce::Colours::white.withAlpha((active ? .96f : .82f) * alpha_));
            g.drawEllipse(lens, ring_width);
            const auto core = circle(d * .36f);
            juce::ColourGradient core_fill(filling_colour_.brighter(.25f), centre.x, core.getY(),
                                           filling_colour_.darker(.15f), centre.x, core.getBottom(), false);
            g.setGradientFill(core_fill);
            g.fillEllipse(core);
        }

        void drawShapeNode(juce::Graphics& g, const bool active, const bool hovered) const {
            const auto inner_bound = inner_path_.getBounds();
            const auto ring_width = std::max(1.f, base_.getFontSize() * (active ? .1f : .07f));
            if (active) {
                g.setColour(colour_.withAlpha(.34f * alpha_));
                g.fillPath(outline_path_);
            } else if (hovered) {
                g.setColour(colour_.withAlpha(.18f * alpha_));
                g.fillPath(outline_path_);
            }
            juce::ColourGradient fill(filling_colour_.brighter(.4f),
                                      inner_bound.getCentreX(), inner_bound.getY(),
                                      filling_colour_.darker(.12f),
                                      inner_bound.getCentreX(), inner_bound.getBottom(), false);
            g.setGradientFill(fill);
            g.fillPath(inner_path_);
            g.setColour(juce::Colours::white.withAlpha((active ? .95f : hovered ? .75f : .45f) * alpha_));
            g.strokePath(inner_path_, juce::PathStrokeType(ring_width));
        }

        inline void setColour(const juce::Colour c) {
            colour_ = c;
            filling_colour_ = base_.getColourBlendedWithBackground(c, alpha_);
        }

        void setIsSelected(const bool f) { is_selected_ = f; }

        [[nodiscard]] bool getIsSelected() const { return is_selected_; }

        void setDraggerShape(const DraggerShape s) { dragger_shape_ = s; }

        void updatePaths(const juce::Rectangle<float>& bound) {
            outline_path_.clear();
            inner_path_.clear();
            const auto padding = padding_scale_ * base_.getFontSize();
            auto reduced_bound = bound.reduced(padding * .5f);
            switch (dragger_shape_) {
            case kRound: {
                updateRoundPaths(reduced_bound);
                break;
            }
            case kRectangle: {
                updateRectanglePaths(reduced_bound);
                break;
            }
            case kUpDownArrow: {
                updateUpDownArrowPaths(reduced_bound);
                break;
            }
            case kRightArrow: {
                updateRightArrowPaths(reduced_bound);
                break;
            }
            case kLeftArrow: {
                updateLeftArrowPaths(reduced_bound);
                break;
            }
            }
        }

        void updateRoundPaths(juce::Rectangle<float>& bound) {
            const auto radius = bound.getWidth();
            outline_path_.addEllipse(bound);
            bound = bound.withSizeKeepingCentre(radius * .75f, radius * .75f);
            inner_path_.addEllipse(bound);
        }

        void updateRectanglePaths(juce::Rectangle<float>& bound) {
            const auto radius = bound.getWidth() * 0.75f;
            bound = bound.withSizeKeepingCentre(radius, radius);
            outline_path_.addRectangle(bound);
            bound = bound.withSizeKeepingCentre(radius * .7f, radius * .7f);
            inner_path_.addRectangle(bound);
        }

        void updateUpDownArrowPaths(juce::Rectangle<float>& bound) {
            auto updateOnePath = [](juce::Path& path, const juce::Rectangle<float>& temp) {
                path.startNewSubPath(temp.getCentreX(), temp.getY());
                path.lineTo(temp.getCentreX() + temp.getWidth() * .33f, temp.getCentreY());
                path.lineTo(temp.getCentreX(), temp.getBottom());
                path.lineTo(temp.getCentreX() - temp.getWidth() * .33f, temp.getCentreY());
                path.closeSubPath();
            };
            updateOnePath(outline_path_, bound);
            bound = bound.withSizeKeepingCentre(bound.getWidth() * .625f, bound.getHeight() * .625f);
            updateOnePath(inner_path_, bound);
        }

        void updateRightArrowPaths(juce::Rectangle<float>& bound) {
            auto updateOnePath = [](juce::Path& path, const juce::Rectangle<float>& temp) {
                const auto center = temp.getCentre();
                path.startNewSubPath(center.getX() + temp.getWidth() * .5f, center.getY());
                path.lineTo(center.getX(), center.getY() + temp.getHeight() * std::sqrt(3.f) * .25f);
                path.lineTo(center.getX(), center.getY() - temp.getHeight() * std::sqrt(3.f) * .25f);
                path.closeSubPath();
            };
            updateOnePath(outline_path_, bound);
            bound = bound.withSizeKeepingCentre(bound.getWidth() * .75f, bound.getHeight() * .75f);
            updateOnePath(inner_path_, bound);
        }

        void updateLeftArrowPaths(juce::Rectangle<float>& bound) {
            auto updateOnePath = [](juce::Path& path, const juce::Rectangle<float>& temp) {
                const auto center = temp.getCentre();
                path.startNewSubPath(center.getX() - temp.getWidth() * .5f, center.getY());
                path.lineTo(center.getX(), center.getY() + temp.getHeight() * std::sqrt(3.f) * .25f);
                path.lineTo(center.getX(), center.getY() - temp.getHeight() * std::sqrt(3.f) * .25f);
                path.closeSubPath();
            };
            updateOnePath(outline_path_, bound);
            bound = bound.withSizeKeepingCentre(bound.getWidth() * .75f, bound.getHeight() * .75f);
            updateOnePath(inner_path_, bound);
        }

        void setLabel(const juce::String& l) { label_ = l; }

        void setLabelScale(const float x) { label_scale_ = x; }

        void setPaddingScale(const float x) { padding_scale_ = x; }

        void setAlpha(const float a) {
            alpha_ = a;
            filling_colour_ = base_.getColourBlendedWithBackground(colour_, alpha_);
        }

    private:
        juce::Colour colour_, filling_colour_;
        juce::Path outline_path_, inner_path_;
        bool is_selected_{false};
        DraggerShape dragger_shape_{DraggerShape::kRound};
        juce::String label_;
        float label_scale_ = 1.f;
        float padding_scale_ = 0.1f;
        float alpha_ = 1.f;
        UIBase& base_;
    };
}
