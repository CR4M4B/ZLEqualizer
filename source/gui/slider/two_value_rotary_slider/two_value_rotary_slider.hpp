// Copyright (C) 2026 - zsliu98
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include "../../interface_definitions.hpp"
#include "../../label/name_look_and_feel.hpp"
#include "../extra_slider/snapping_slider.hpp"
#include "../value_to_text/value_to_text.hpp"

namespace zlgui::slider {
    template <bool kOpaque = true, bool kUseSecondSlider = true, bool kUseName = true>
    class TwoValueRotarySlider final : public juce::Component,
                                       private juce::Label::Listener,
                                       private juce::Slider::Listener,
                                       public juce::SettableTooltipClient {
    public:
        static constexpr float kStartAngle = 2.0943951023931953f, kEndAngle = 7.3303828583761845f;
        std::string permitted_characters_ = "-0123456789.kK";
        std::function<std::string(double)> value_formatter_;
        ValueToText value_to_text_{};
        std::function<std::optional<double>(const std::string&)> string_formatter_;

    private:
        static constexpr float kFlatTrackAlpha = 0.1f;
        static constexpr float kFlatRingThickness = 0.4f;
        static constexpr float kFlatMarkerExtension = 0.15f;
        static constexpr float kFlatMarkerWidth = 0.30f;

        struct RingBounds {
            juce::Rectangle<float> outer, inner;
        };

        // "Studio" knob geometry, relative to the knob radius
        struct StudioGeometry {
            juce::Point<float> centre;
            float radius{0.f};
            float track_radius{0.f}, track_thickness{0.f};
            float body_radius{0.f};
            float tick_outer{0.f}, tick_inner{0.f}, tick_inner_major{0.f};
            float range_radius{0.f}, range_thickness{0.f};
        };

        static StudioGeometry getStudioGeometry(const juce::Rectangle<float> bounds, const float thick_scale) {
            juce::ignoreUnused(thick_scale);
            StudioGeometry geo;
            const auto diameter = juce::jmin(bounds.getWidth(), bounds.getHeight());
            geo.centre = bounds.getCentre();
            geo.radius = std::max(0.f, diameter * .5f - 1.f);
            const auto r = geo.radius;
            // face (the knob itself) with the value arc running just inside its rim
            geo.body_radius = r * (kUseSecondSlider ? .8f : .88f);
            geo.track_thickness = std::max(1.5f, r * .058f);
            geo.track_radius = geo.body_radius - r * .1f;
            // recessed well around the face carries the range arc and the scale dots
            geo.range_thickness = std::max(1.25f, r * .07f);
            geo.range_radius = (geo.body_radius + r * .97f) * .5f;
            geo.tick_outer = r;
            geo.tick_inner = r * .955f;
            geo.tick_inner_major = r * .955f;
            return geo;
        }

        static juce::Point<float> polar(const juce::Point<float> centre, const float radius, const float clock_angle) {
            return {centre.x + radius * std::sin(clock_angle), centre.y - radius * std::cos(clock_angle)};
        }

        static void addArcStroke(juce::Path& path, const juce::Point<float> centre, const float radius,
                                 const float thickness, const float from_angle, const float to_angle) {
            addAnnulusArc(path, centre, radius + thickness * .5f, radius - thickness * .5f,
                          std::min(from_angle, to_angle), std::max(from_angle, to_angle));
        }

        static RingBounds getRingBounds(const UIBase& base, const juce::Rectangle<float> bounds,
                                        const float thick_scale) {
            const auto diameter = juce::jmin(bounds.getWidth(), bounds.getHeight());
            const auto soft_outer = bounds.withSizeKeepingCentre(diameter, diameter);
            const auto corner_size = base.getFontSize() * 0.5f * thick_scale;
            const auto old_bound = UIBase::getInnerShadowEllipseArea(soft_outer, corner_size, {});
            const auto soft_inner = UIBase::getShadowEllipseArea(old_bound, corner_size, {});
            if (base.getUIStyle() == UIStyle::kFlat) {
                const auto soft_thickness = (diameter - juce::jmax(0.f, soft_inner.getWidth())) * 0.5f;
                const auto flat_thickness = juce::jmin(base.getFontSize() * kFlatRingThickness * thick_scale,
                                                       soft_thickness);
                const auto flat_outer = soft_outer.reduced((soft_thickness - flat_thickness) * 0.5f);
                return {flat_outer, flat_outer.reduced(flat_thickness)};
            }
            return {soft_outer, soft_inner};
        }

        static void addAnnulusArc(juce::Path& path,
                                  const juce::Point<float> centre,
                                  const float outer_radius,
                                  const float inner_radius,
                                  const float from_angle,
                                  const float to_angle) {
            if (outer_radius <= 0.f) {
                return;
            }
            const auto clamped_inner = std::clamp(inner_radius, 0.f, outer_radius);
            if (outer_radius - clamped_inner <= 1e-5f) {
                return;
            }
            const auto sweep = std::clamp(to_angle - from_angle,
                                          -juce::MathConstants<float>::twoPi,
                                          juce::MathConstants<float>::twoPi);
            if (std::abs(sweep) <= 1e-5f) {
                return;
            }

            const auto num_segments = static_cast<size_t>(std::clamp(
                static_cast<int>(std::ceil(std::abs(sweep) / juce::MathConstants<float>::halfPi)), 1, 4));
            const auto step = sweep / static_cast<float>(num_segments);
            const auto k = (4.f / 3.f) * std::tan(step * 0.25f);

            std::array<float, 5> sin_v{};
            std::array<float, 5> cos_v{};
            for (size_t i = 0; i <= num_segments; ++i) {
                const auto angle = (i == num_segments)
                                       ? (from_angle + sweep)
                                       : (from_angle + step * static_cast<float>(i));
                sin_v[i] = std::sin(angle);
                cos_v[i] = std::cos(angle);
            }

            const auto outer_d = outer_radius * k;
            path.startNewSubPath(centre.x + outer_radius * sin_v[0],
                                 centre.y - outer_radius * cos_v[0]);
            for (size_t i = 0; i < num_segments; ++i) {
                const auto p0x = centre.x + outer_radius * sin_v[i];
                const auto p0y = centre.y - outer_radius * cos_v[i];
                const auto p3x = centre.x + outer_radius * sin_v[i + 1];
                const auto p3y = centre.y - outer_radius * cos_v[i + 1];
                path.cubicTo(p0x + outer_d * cos_v[i], p0y + outer_d * sin_v[i],
                             p3x - outer_d * cos_v[i + 1], p3y - outer_d * sin_v[i + 1],
                             p3x, p3y);
            }

            if (clamped_inner > 0.f) {
                const auto inner_d = clamped_inner * k;
                path.lineTo(centre.x + clamped_inner * sin_v[num_segments],
                            centre.y - clamped_inner * cos_v[num_segments]);
                for (size_t i = num_segments; i > 0; --i) {
                    const auto p0x = centre.x + clamped_inner * sin_v[i];
                    const auto p0y = centre.y - clamped_inner * cos_v[i];
                    const auto p3x = centre.x + clamped_inner * sin_v[i - 1];
                    const auto p3y = centre.y - clamped_inner * cos_v[i - 1];
                    path.cubicTo(p0x - inner_d * cos_v[i], p0y - inner_d * sin_v[i],
                                 p3x + inner_d * cos_v[i - 1], p3y + inner_d * sin_v[i - 1],
                                 p3x, p3y);
                }
            } else {
                path.lineTo(centre);
            }
            path.closeSubPath();
        }

        class Background final : public juce::Component {
        public:
            explicit Background(UIBase& base, const float thick_scale) :
                base_(base), thick_scale_(thick_scale) {
                setOpaque(kOpaque);
                setInterceptsMouseClicks(false, false);
                updateBuffering();
            }

            void paint(juce::Graphics& g) override {
                if constexpr (kOpaque) {
                    g.fillAll(base_.getBackgroundColour());
                } else if (base_.getUIStyle() != UIStyle::kFlat) {
                    g.setColour(base_.getBackgroundColour());
                    g.fillEllipse(getLocalBounds().toFloat());
                }
                if (base_.getUIStyle() == UIStyle::kFlat) {
                    paintStudio(g);
                } else {
                    const auto ring = getRingBounds(base_, getLocalBounds().toFloat(), thick_scale_);
                    juce::Path mask;
                    mask.addPieSegment(ring.outer, kStartAngle - juce::MathConstants<float>::pi * 1.5f,
                                       kEndAngle - juce::MathConstants<float>::pi * 1.5f,
                                       0);
                    g.saveState();
                    g.reduceClipRegion(mask);
                    paintSoft(g, ring.outer);
                    g.restoreState();
                }
            }

            void resized() override {
                updateFlatTrack();
            }

            void lookAndFeelChanged() override {
                updateBuffering();
                updateFlatTrack();
            }

        private:
            UIBase& base_;
            float thick_scale_{1.f};
            juce::Path flat_track_;

            void updateBuffering() {
                // the knob body is static, keep it cached for every style
                const auto should_buffer = true;
                if (should_buffer != (getCachedComponentImage() != nullptr)) {
                    setBufferedToImage(should_buffer);
                }
            }

            void updateFlatTrack() {
                flat_track_.clear();
                if (base_.getUIStyle() != UIStyle::kFlat || getLocalBounds().isEmpty()) {
                    return;
                }
                const auto ring = getRingBounds(base_, getLocalBounds().toFloat(), thick_scale_);
                addAnnulusArc(flat_track_, ring.outer.getCentre(),
                              ring.outer.getWidth() * 0.5f, ring.inner.getWidth() * 0.5f,
                              kStartAngle + juce::MathConstants<float>::halfPi,
                              kEndAngle + juce::MathConstants<float>::halfPi);
            }

            void paintStudio(juce::Graphics& g) const {
                const auto geo = getStudioGeometry(getLocalBounds().toFloat(), thick_scale_);
                if (geo.radius <= 2.f) {
                    return;
                }
                const auto background = base_.getBackgroundColour();
                const auto text = base_.getTextColour();
                const auto start = kStartAngle + juce::MathConstants<float>::halfPi;
                const auto end = kEndAngle + juce::MathConstants<float>::halfPi;
                const auto r = geo.radius;
                const auto rf = geo.body_radius;
                const auto hairline = std::max(1.f, r * .028f);
                const auto circle = [&](const float radius) {
                    return juce::Rectangle<float>(radius * 2.f, radius * 2.f).withCentre(geo.centre);
                };

                // recessed well: only the main control sits in a socket; the others just cast a shadow
                if constexpr (kUseSecondSlider) {
                    const auto well = circle(r * .97f);
                    juce::ColourGradient well_fill(background.interpolatedWith(juce::Colours::black, .2f),
                                                   geo.centre.x, well.getY(),
                                                   background.interpolatedWith(text, .02f),
                                                   geo.centre.x, well.getBottom(), false);
                    g.setGradientFill(well_fill);
                    g.fillEllipse(well);
                    juce::ColourGradient lip(juce::Colours::black.withAlpha(.3f), geo.centre.x, well.getY(),
                                             text.withAlpha(.1f), geo.centre.x, well.getBottom(), false);
                    g.setGradientFill(lip);
                    g.drawEllipse(well.reduced(hairline * .5f), hairline);
                }

                // scale: three fine dots (start, centre, end) on the lip of the well
                {
                    const auto dot = std::max(1.2f, r * .045f);
                    for (const auto t : {0.f, .5f, 1.f}) {
                        const auto p = polar(geo.centre, r * .985f - dot * .5f, start + (end - start) * t);
                        g.setColour(text.withAlpha(.34f));
                        g.fillEllipse(juce::Rectangle<float>(dot, dot).withCentre(p));
                    }
                }

                // face: soft contact shadow, satin dark-grey metal, darker at the top like a shallow dish
                const auto face = circle(rf);
                {
                    juce::Path face_path;
                    face_path.addEllipse(face);
                    const juce::DropShadow shadow{juce::Colours::black.withAlpha(.7f),
                                                  juce::roundToInt(std::max(2.f, r * .14f)),
                                                  {0, juce::roundToInt(std::max(1.f, r * .05f))}};
                    shadow.drawForPath(g, face_path);
                }
                {
                    const auto top = background.interpolatedWith(juce::Colour(150, 146, 160), .1f);
                    const auto bottom = background.interpolatedWith(juce::Colour(150, 146, 160), .19f);
                    juce::ColourGradient face_fill(top, geo.centre.x, face.getY(),
                                                   bottom, geo.centre.x, face.getBottom(), false);
                    g.setGradientFill(face_fill);
                    g.fillEllipse(face);
                    // satin sheen: a broad, very faint reflection across the upper half
                    juce::ColourGradient sheen(juce::Colours::white.withAlpha(.045f), geo.centre.x - rf * .3f,
                                               face.getY() + rf * .25f,
                                               juce::Colours::white.withAlpha(0.f), geo.centre.x + rf * .5f,
                                               face.getY() + rf * 1.2f, false);
                    g.setGradientFill(sheen);
                    g.fillEllipse(face.reduced(hairline));
                }
                // rim: a fine light edge along the travel of the control, brightest at the top
                {
                    juce::Path rim;
                    addArcStroke(rim, geo.centre, rf - hairline * .5f, hairline, start, end);
                    juce::ColourGradient rim_fill(text.withAlpha(.42f), geo.centre.x, face.getY(),
                                                  text.withAlpha(.16f), geo.centre.x, face.getBottom(), false);
                    g.setGradientFill(rim_fill);
                    g.fillPath(rim);
                    // the gap at the bottom keeps a dark edge
                    juce::Path gap;
                    addArcStroke(gap, geo.centre, rf - hairline * .5f, hairline, end, start + juce::MathConstants<float>::twoPi);
                    g.setColour(juce::Colours::black.withAlpha(.45f));
                    g.fillPath(gap);
                }
                // value track: a barely visible groove the arc runs in
                {
                    juce::Path track;
                    addArcStroke(track, geo.centre, geo.track_radius, geo.track_thickness, start, end);
                    g.setColour(juce::Colours::black.withAlpha(.22f));
                    g.fillPath(track);
                }
            }

            void paintSoft(juce::Graphics& g, const juce::Rectangle<float> bounds) const {
                // draw knob background
                const auto old_bounds = base_.drawInnerShadowEllipse(
                    g, bounds, base_.getFontSize() * 0.5f * thick_scale_, {});
                const auto new_bounds = base_.drawShadowEllipse(g, old_bounds,
                                                                base_.getFontSize() * 0.5f * thick_scale_, {});
                base_.drawInnerShadowEllipse(g, new_bounds, base_.getFontSize() * 0.15f, {.flip = true});
            }
        };

        class Display final : public juce::Component {
        public:
            explicit Display(UIBase& base, const float thick_scale) :
                base_(base), thick_scale_(thick_scale) {
                setInterceptsMouseClicks(false, false);
            }

            void paint(juce::Graphics& g) override {
                const auto text_colour = base_.getTextColour();
                const auto flat = base_.getUIStyle() == UIStyle::kFlat;
                const auto highlighted = hovered_ && flat;
                if (flat) {
                    paintStudio(g, text_colour, highlighted);
                    return;
                }
                if (!filling1_.isEmpty()) {
                    g.setColour(text_colour.withAlpha(highlighted ? .5f : .25f));
                    g.fillPath(filling1_);
                }
                // fill the ring segment between two values
                if constexpr (kUseSecondSlider) {
                    if (show_slider2_ && !filling2_.isEmpty()) {
                        if (value1_ > value2_) {
                            g.setColour(base_.getColourMap2(0).withAlpha(highlighted ? 1.f : .75f));
                        } else {
                            g.setColour(base_.getColourMap2(2).withAlpha(highlighted ? 1.f : .75f));
                        }
                        g.fillPath(filling2_);
                    }
                }
            }

            void paintStudio(juce::Graphics& g, const juce::Colour text_colour, const bool highlighted) const {
                juce::ignoreUnused(text_colour);
                const auto geo = getStudioGeometry(getLocalBounds().toFloat(), thick_scale_);
                if (geo.radius <= 2.f) {
                    return;
                }
                const auto accent = base_.getColourMap2(0);
                // second value (dynamic range) glows in the well around the face
                if constexpr (kUseSecondSlider) {
                    if (show_slider2_ && !studio_range_.isEmpty()) {
                        const auto range_colour = value1_ > value2_ ? juce::Colour(232, 58, 72) : base_.getColourMap2(1);
                        g.setColour(range_colour.withAlpha(highlighted ? .9f : .72f));
                        g.fillPath(studio_range_);
                    }
                }
                // value arc: a fine luminous stroke with round ends, always showing at least a short dash
                const auto stroke = juce::PathStrokeType(geo.track_thickness, juce::PathStrokeType::curved,
                                                         juce::PathStrokeType::rounded);
                g.setColour(accent.withAlpha(highlighted ? .28f : .14f));
                g.strokePath(studio_arc_, juce::PathStrokeType(geo.track_thickness * 2.4f,
                                                               juce::PathStrokeType::curved,
                                                               juce::PathStrokeType::rounded));
                juce::ColourGradient arc_fill(accent.brighter(highlighted ? .35f : .2f),
                                              geo.centre.x, geo.centre.y - geo.radius,
                                              accent.darker(.1f), geo.centre.x, geo.centre.y + geo.radius, false);
                g.setGradientFill(arc_fill);
                g.strokePath(studio_arc_, stroke);
            }

            void setOrigin(const float x) {
                if (std::abs(origin_ - x) > 1e-6f) {
                    origin_ = x;
                    setSlider1Value(value1_);
                }
            }

            void resized() override {
                const auto ring = getRingBounds(base_, getLocalBounds().toFloat(), thick_scale_);
                centre_ = ring.outer.getCentre();
                outer_radius_ = std::max(0.f, ring.outer.getWidth() * 0.5f);
                inner_radius_ = std::max(0.f, ring.inner.getWidth() * 0.5f);

                const auto font_size = base_.getFontSize();
                const auto width = static_cast<float>(juce::roundToInt(font_size * kFlatMarkerWidth));
                const auto extension = static_cast<float>(juce::roundToInt(font_size * kFlatMarkerExtension));

                marker_bound_ = {centre_.x - width * .5f, ring.outer.getY() - extension,
                                 width, ring.inner.getY() - ring.outer.getY() + 2.f * extension};

                setSlider1Value(value1_);
                if constexpr (kUseSecondSlider) {
                    setSlider2Value(value2_);
                }
            }

            void lookAndFeelChanged() override {
                resized();
            }

            void setHovered(const bool hovered) {
                if (hovered_ == hovered) {
                    return;
                }
                hovered_ = hovered;
                if (base_.getUIStyle() == UIStyle::kFlat) {
                    repaint();
                }
            }

            void setSlider1Value(const float x) {
                value1_ = x;
                const auto rotationAngle = kStartAngle + x * (kEndAngle - kStartAngle);
                angle1_ = rotationAngle;
                {
                    const auto geo = getStudioGeometry(getLocalBounds().toFloat(), thick_scale_);
                    const auto origin_angle = kStartAngle + origin_ * (kEndAngle - kStartAngle);
                    studio_arc_.clear();
                    if (geo.radius > 2.f) {
                        auto a0 = origin_angle + juce::MathConstants<float>::halfPi;
                        auto a1 = rotationAngle + juce::MathConstants<float>::halfPi;
                        // keep a short dash visible at the origin, like a position mark
                        constexpr float min_sweep = .06f;
                        if (std::abs(a1 - a0) < min_sweep) {
                            const auto mid = (a0 + a1) * .5f;
                            a0 = mid - min_sweep * .5f;
                            a1 = mid + min_sweep * .5f;
                        }
                        studio_arc_.addCentredArc(geo.centre.x, geo.centre.y, geo.track_radius, geo.track_radius,
                                                  0.f, std::min(a0, a1), std::max(a0, a1), true);
                    }
                }
                if (kUseSecondSlider && show_slider2_) {
                    setSlider2Value(value2_);
                } else {
                    repaint();
                }
            }

            void setSlider2Value(const float x) {
                if constexpr (kUseSecondSlider) {
                    value2_ = x;
                    const auto rotationAngle = kStartAngle + x * (kEndAngle - kStartAngle);
                    filling2_.clear();
                    addAnnulusArc(filling2_, centre_, outer_radius_, inner_radius_,
                                  angle1_ + juce::MathConstants<float>::halfPi,
                                  rotationAngle + juce::MathConstants<float>::halfPi);
                    studio_range_.clear();
                    const auto geo = getStudioGeometry(getLocalBounds().toFloat(), thick_scale_);
                    if (geo.radius > 2.f) {
                        addArcStroke(studio_range_, geo.centre, geo.range_radius, geo.range_thickness,
                                     angle1_ + juce::MathConstants<float>::halfPi,
                                     rotationAngle + juce::MathConstants<float>::halfPi);
                    }
                    repaint();
                }
            }

            void setShowSlider2(const bool x) {
                if constexpr (kUseSecondSlider) {
                    show_slider2_ = x;
                }
            }

        private:
            UIBase& base_;
            float thick_scale_{1.f};
            juce::Point<float> centre_;
            float outer_radius_{0.f}, inner_radius_{0.f};
            juce::Rectangle<float> marker_bound_;
            float value1_{0.f}, value2_{0.f};
            float angle1_{0.f};
            float origin_{0.f};
            bool show_slider2_{false}, hovered_{false};
            juce::Path filling1_, filling2_;
            juce::Path studio_arc_, studio_range_;
        };

    public:
        explicit TwoValueRotarySlider(const juce::String& label_text, UIBase& base,
                                      const juce::String& tooltip_text = "",
                                      float thick_scale = 1.f) :
            base_(base), background_(base_, thick_scale), display_(base, thick_scale),
            slider1_(base, label_text), slider2_(base, label_text),
            label_look_and_feel_(base), label_look_and_feel1_(base), label_look_and_feel2_(base),
            text_box_laf_(base) {
            addAndMakeVisible(background_);
            for (auto const s : {&slider1_, &slider2_}) {
                s->setSliderStyle(base_.getRotaryStyle());
                s->setTextBoxStyle(juce::Slider::TextEntryBoxPosition::NoTextBox, true, 0, 0);
                s->setDoubleClickReturnValue(true, 0.0);
                s->setScrollWheelEnabled(true);
                s->setInterceptsMouseClicks(false, false);
            }

            slider1_.addListener(this);
            if constexpr (kUseSecondSlider) {
                slider2_.addListener(this);
            }
            addAndMakeVisible(display_);

            if constexpr (kUseName) {
                label_.setText(label_text, juce::dontSendNotification);
                label_.setJustificationType(juce::Justification::centred);
                label_.setBufferedToImage(true);
                label_look_and_feel_.setFontScale(1.75f);
                label_.setLookAndFeel(&label_look_and_feel_);
                label_.setBorderSize(juce::BorderSize<int>{0});
            }

            label1_.setText(getDisplayValue(slider1_), juce::dontSendNotification);
            label_look_and_feel1_.setFontScale(1.3f);
            label1_.setJustificationType(juce::Justification::centredBottom);
            label1_.setLookAndFeel(&label_look_and_feel1_);
            label1_.setBorderSize(juce::BorderSize<int>{0});

            if constexpr (kUseSecondSlider) {
                label2_.setText(getDisplayValue(slider2_), juce::dontSendNotification);
                label2_.setJustificationType(juce::Justification::centredTop);
                label2_.setLookAndFeel(&label_look_and_feel1_);
                label2_.setBorderSize(juce::BorderSize<int>{0});
            }

            for (auto& l : {&label_, &label1_, &label2_}) {
                l->setInterceptsMouseClicks(false, false);
            }

            if constexpr (kUseName) {
                addAndMakeVisible(label_);
                addChildComponent(label1_);
            } else {
                addAndMakeVisible(label1_);
            }

            setEditable(true);
            label1_.setEditable(false, true);
            label1_.addListener(this);

            if constexpr (kUseSecondSlider) {
                addChildComponent(label2_);
                label2_.setEditable(false, true);
                label2_.addListener(this);
            }

            // set up tooltip
            if (tooltip_text.length() > 0) {
                SettableTooltipClient::setTooltip(tooltip_text);
            }

            setOpaque(kOpaque);
        }

        ~TwoValueRotarySlider() override {
            slider1_.removeListener(this);
            label1_.removeListener(this);
            if constexpr (kUseSecondSlider) {
                slider2_.removeListener(this);
                label2_.removeListener(this);
            }
        }

        void visibilityChanged() override {
            if (isVisible()) {
                sliderValueChanged(&slider1_);
                if constexpr (kUseSecondSlider) {
                    sliderValueChanged(&slider2_);
                }
            }
        }

        void paint(juce::Graphics& g) override {
            juce::ignoreUnused(g);
        }

        void mouseUp(const juce::MouseEvent& event) override {
            slider1_.mouseUp(event);
            if constexpr (kUseSecondSlider) {
                slider2_.mouseUp(event);
            }
        }

        void mouseDown(const juce::MouseEvent& event) override {
            if (event.getNumberOfClicks() > 1 || event.mods.isCommandDown()) {
                return;
            }
            if (event.mods.isLeftButtonDown()) {
                slider1_.mouseDown(event);
            } else if (show_slider2_ && event.mods.isRightButtonDown()) {
                slider2_.mouseDown(event);
            }
            updateDragDistance(event.mods.isShiftDown());
        }

        void mouseDrag(const juce::MouseEvent& event) override {
            if (event.mods.isLeftButtonDown()) {
                slider1_.mouseDrag(event);
            } else if (show_slider2_ && event.mods.isRightButtonDown()) {
                slider2_.mouseDrag(event);
            }
        }

        void mouseEnter(const juce::MouseEvent& event) override {
            slider1_.mouseEnter(event);
            slider2_.mouseEnter(event);
            display_.setHovered(true);
            if constexpr (kUseName) {
                label_.setVisible(false);
                label1_.setVisible(true);
                label1_.setText(getDisplayValue(slider1_), juce::dontSendNotification);
                if constexpr (kUseSecondSlider) {
                    if (show_slider2_) {
                        label2_.setVisible(true);
                        label2_.setText(getDisplayValue(slider2_), juce::dontSendNotification);
                    }
                }
            }
        }

        void mouseExit(const juce::MouseEvent& event) override {
            slider1_.mouseExit(event);
            slider2_.mouseExit(event);
            display_.setHovered(false);
            if constexpr (kUseName) {
                if (label1_.getCurrentTextEditor() != nullptr || label2_.getCurrentTextEditor() != nullptr) {
                    return;
                }

                label_.setVisible(true);
                label1_.setVisible(false);
                if constexpr (kUseSecondSlider) {
                    if (show_slider2_) {
                        label2_.setVisible(false);
                    }
                }
            }
        }

        void mouseMove(const juce::MouseEvent& event) override {
            juce::ignoreUnused(event);
        }

        void mouseDoubleClick(const juce::MouseEvent& event) override {
            if (base_.getIsSliderDoubleClickOpenEditor() != event.mods.isCommandDown()) {
                const auto portion = event.position.y / static_cast<float>(getLocalBounds().getHeight());
                if (portion < .5f || !show_slider2_) {
                    label1_.showEditor();
                    return;
                } else {
                    label2_.showEditor();
                    return;
                }
            }
            if (event.mods.isLeftButtonDown()) {
                slider1_.mouseDoubleClick(event);
            } else if (show_slider2_ && event.mods.isRightButtonDown()) {
                slider2_.mouseDoubleClick(event);
            }
        }

        void mouseWheelMove(const juce::MouseEvent& event, const juce::MouseWheelDetails& wheel) override {
            if (!show_slider2_) {
                slider1_.mouseWheelMove(event, wheel);
            } else {
                slider1_.mouseWheelMove(event, wheel);
                slider2_.mouseWheelMove(event, wheel);
            }
        }

        void resized() override {
            const auto bound = getLocalBounds();
            background_.setBounds(bound);
            display_.setBounds(bound);
            slider1_.setBounds(bound);
            if constexpr (kUseSecondSlider) {
                slider2_.setBounds(bound);
            }
            if constexpr (kUseName) {
                const auto bound_size = std::min(bound.getWidth(), bound.getHeight());
                const auto label_bound = bound.withSizeKeepingCentre(
                    static_cast<int>(std::round(static_cast<float>(bound_size) * 0.7f)),
                    static_cast<int>(std::round(static_cast<float>(bound_size) * 0.6f)));
                label_.setBounds(label_bound);
            }

            setShowSlider2(show_slider2_);
        }

        inline juce::Slider& getSlider1() { return slider1_; }

        inline juce::Slider& getSlider2() { return slider2_; }

        void setShowSlider2(const bool x) {
            show_slider2_ = x && kUseSecondSlider;

            const auto bound = getLocalBounds().toFloat();

            auto label_bound = bound.withSizeKeepingCentre(bound.getWidth() * 0.7f,
                                                           bound.getHeight() * 0.5f);
            if (show_slider2_) {
                const auto valueBound1 = label_bound.removeFromTop(label_bound.getHeight() * 0.5f);
                const auto valueBound2 = label_bound;
                label1_.setBounds(valueBound1.toNearestInt());
                label1_.setJustificationType(juce::Justification::centredBottom);
                label2_.setVisible(true);
                label2_.setBounds(valueBound2.toNearestInt());
                label2_.setJustificationType(juce::Justification::centredTop);
            } else {
                label_bound = label_bound.withSizeKeepingCentre(label_bound.getWidth(), label_bound.getHeight() * .5f);
                label1_.setBounds(label_bound.toNearestInt());
                label2_.setVisible(false);
                label1_.setJustificationType(juce::Justification::centred);
            }
            display_.setShowSlider2(show_slider2_);
            sliderValueChanged(&slider2_);
        }

        inline void setEditable(const bool x) {
            setAlpha(x ? 1.f : .5f);
            setInterceptsMouseClicks(x, false);
        }

        void setMouseDragSensitivity(const int x) {
            drag_distance_ = x;
        }

        void setValueToText(const ValueToText& value_to_text) {
            value_to_text_ = value_to_text;
        }

        void setNameLayout(const float font_scale, const int maximum_lines) {
            label_look_and_feel_.setFontScale(font_scale);
            label_look_and_feel_.setMaximumNumberOfLines(maximum_lines);
            label_.repaint();
        }

    private:
        UIBase& base_;
        Background background_;
        Display display_;

        SnappingSlider<> slider1_, slider2_;

        label::NameLookAndFeel label_look_and_feel_, label_look_and_feel1_, label_look_and_feel2_;
        label::NameLookAndFeel text_box_laf_;

        juce::Label label_, label1_, label2_;

        bool show_slider2_{false};

        int drag_distance_{10};

        juce::String getDisplayValue(const juce::Slider& s) const {
            auto value = s.getValue();
            if (std::abs(value) < 1e-6) {
                value = 0.0;
            }
            if (value_formatter_) {
                return value_formatter_(value);
            }
            return value_to_text_(value);
        }

        void labelTextChanged(juce::Label* label_that_has_changed) override {
            juce::ignoreUnused(label_that_has_changed);
        }

        void editorShown(juce::Label* l, juce::TextEditor& editor) override {
            juce::ignoreUnused(l);
            editor.setInputRestrictions(0, permitted_characters_);

            if constexpr (kUseName) {
                label_.setVisible(false);
                label1_.setVisible(true);
                if constexpr (kUseSecondSlider) {
                    if (show_slider2_) {
                        label2_.setVisible(true);
                    }
                }
            }

            if (l != nullptr) {
                editor.setJustification(l->getJustificationType());
            } else {
                editor.setJustification(juce::Justification::centred);
            }
            editor.setIndents(2, 0);
            editor.setBorder(juce::BorderSize<int>{0});
            editor.setColour(juce::TextEditor::outlineColourId, juce::Colours::transparentBlack);
            editor.setColour(juce::TextEditor::focusedOutlineColourId, base_.getTextColour().withAlpha(.5f));
            editor.setColour(juce::TextEditor::highlightedTextColourId, base_.getTextColour());

            const juce::FontOptions font_opt{base_.getFontSize() * kFontHuge * kStudioTextScale};
            editor.setFont(font_opt);
            editor.applyFontToAllText(font_opt);
            editor.applyColourToAllText(base_.getTextColour(), true);
        }

        void editorHidden(juce::Label* l, juce::TextEditor& editor) override {
            const auto ctext = editor.getText();
            std::optional<double> format_result{std::nullopt};
            if (string_formatter_) {
                format_result = string_formatter_(ctext.toStdString());
            }
            double actual_value;
            if (format_result != std::nullopt) {
                actual_value = format_result.value();
            } else {
                const auto k = ctext.contains("k") || ctext.contains("K") ? 1000.0 : 1.0;
                actual_value = ctext.getDoubleValue() * k;
            }

            if (l == &label1_) {
                slider1_.setValueWithGesture(actual_value);
            }
            if constexpr (kUseSecondSlider) {
                if (l == &label2_) {
                    slider2_.setValueWithGesture(actual_value);
                }
            }
            if constexpr (kUseName) {
                label_.setVisible(true);
                label1_.setVisible(false);
                if constexpr (kUseSecondSlider) {
                    if (show_slider2_) {
                        label2_.setVisible(false);
                    }
                }
            }
        }

        void sliderValueChanged(juce::Slider* slider) override {
            if (slider == &slider1_) {
                // bipolar parameters (e.g. gain) draw their arc from the zero point
                const auto& range = slider1_.getNormalisableRange();
                if (range.start < 0.0 && range.end > 0.0) {
                    display_.setOrigin(static_cast<float>(range.convertTo0to1(0.0)));
                } else {
                    display_.setOrigin(0.f);
                }
                label1_.setText(getDisplayValue(slider1_), juce::dontSendNotification);
                display_.setSlider1Value(
                    static_cast<float>(slider1_.getNormalisableRange().convertTo0to1(slider1_.getValue())));
            }
            if constexpr (kUseSecondSlider) {
                if (slider == &slider2_) {
                    label2_.setText(getDisplayValue(slider2_), juce::dontSendNotification);
                    display_.setSlider2Value(
                        static_cast<float>(slider2_.getNormalisableRange().convertTo0to1(slider2_.getValue())));
                }
            }
        }

        void updateDragDistance(const bool is_shift_pressed) {
            int actual_drag_distance;
            if (is_shift_pressed) {
                actual_drag_distance = juce::roundToInt(
                    static_cast<float>(drag_distance_) * 10.f / base_.getSensitivity(SensitivityIdx::kMouseSliderFine));
            } else {
                actual_drag_distance = juce::roundToInt(
                    static_cast<float>(drag_distance_) / base_.getSensitivity(SensitivityIdx::kMouseSlider));
            }
            actual_drag_distance = std::max(actual_drag_distance, 1);
            slider1_.setMouseDragSensitivity(actual_drag_distance);
            if constexpr (kUseSecondSlider) {
                slider2_.setMouseDragSensitivity(actual_drag_distance);
            }
        }
    };
}
