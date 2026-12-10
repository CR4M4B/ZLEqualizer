// Copyright (C) 2026 - zsliu98
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <memory>

#include <juce_gui_basics/juce_gui_basics.h>

#include "../interface_definitions.hpp"

namespace zlgui::scrolling {
    class StyledScrollBar final : public juce::ScrollBar {
    public:
        explicit StyledScrollBar(UIBase& base, bool is_vertical = true);

        ~StyledScrollBar() override;

        [[nodiscard]] static int getThickness(float font_size);

        [[nodiscard]] static int getContentGap(float font_size);

    private:
        class LookAndFeel;

        std::unique_ptr<LookAndFeel> look_and_feel_;
    };
}
