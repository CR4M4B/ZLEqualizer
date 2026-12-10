// Copyright (C) 2026 - zsliu98
// This file is part of ZLEqualizer
//
// ZLEqualizer is free software: you can redistribute it and/or modify it under the terms of the GNU Affero General Public License Version 3 as published by the Free Software Foundation.
//
// ZLEqualizer is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU Affero General Public License for more details.
//
// You should have received a copy of the GNU Affero General Public License along with ZLEqualizer. If not, see <https://www.gnu.org/licenses/>.

#pragma once

#include "../../../state/ui_state.hpp"

#include "../../../PluginProcessor.hpp"
#include "../../helper/helper.hpp"
#include "../../multilingual/tooltip_helper.hpp"

namespace zlpanel {
    class BackgroundPanel final : public juce::Component {
    public:
        explicit BackgroundPanel(PluginProcessor& p, zlgui::UIState& base,
                                 const multilingual::TooltipHelper& tooltip_helper);

        void paint(juce::Graphics& g) override;

        void updateSampleRate(double sample_rate);

        void setFrequencyLabelsVisible(bool visible);

    private:
        static constexpr std::array kFreqValues = {
            20.f, 50.f, 100.f, 200.f, 500.f, 1000.f, 2000.f, 5000.f,
            10000.f, 20000.f, 50000.f, 100000.f
        };

        static constexpr std::array kMinorFreqValues = {
            30.f, 40.f, 60.f, 70.f, 80.f, 90.f,
            300.f, 400.f, 600.f, 700.f, 800.f, 900.f,
            3000.f, 4000.f, 6000.f, 7000.f, 8000.f, 9000.f,
            30000.f, 40000.f, 60000.f, 70000.f, 80000.f, 90000.f
        };

        zlgui::UIState& base_;
        double freq_max_{0.};
        bool frequency_labels_visible_{true};

        juce::Colour grid_colour_, minor_grid_colour_, zero_db_colour_;

        void drawDisplayGlow(juce::Graphics& g) const;

        void drawFreqs(juce::Graphics& g) const;

        void drawDBs(juce::Graphics& g) const;

        void lookAndFeelChanged() override;
    };
}
