// Copyright (C) 2026 - zsliu98
// This file is part of ZLEqualizer
//
// ZLEqualizer is free software: you can redistribute it and/or modify it under the terms of the GNU Affero General Public License Version 3 as published by the Free Software Foundation.
//
// ZLEqualizer is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU Affero General Public License for more details.
//
// You should have received a copy of the GNU Affero General Public License along with ZLEqualizer. If not, see <https://www.gnu.org/licenses/>.

#include "property.hpp"

#include "state_schema.hpp"
#include "state_definitions.hpp"

namespace zlstate {
    namespace {
        bool isThemeParameterID(const juce::String& id) {
            if (id == PColourMap1Idx::kID || id == PColourMap2Idx::kID) {
                return true;
            }
            for (const auto& name : kColourNames) {
                const auto prefix = juce::String(std::string(name)) + "_";
                if (id.startsWith(prefix) && id.length() == prefix.length() + 1) {
                    return true;
                }
            }
            return false;
        }

        // drop the stored colours once, so that the new default theme shows up on existing installs
        void migrateVisualTheme(juce::ValueTree& state) {
            if (static_cast<int>(state.getProperty(kVisualThemeProperty, 0)) >= kVisualThemeVersion) {
                return;
            }
            for (int i = state.getNumChildren() - 1; i >= 0; --i) {
                const auto child = state.getChild(i);
                if (isThemeParameterID(child.getProperty("id").toString())) {
                    state.removeChild(i, nullptr);
                }
            }
            state.setProperty(kVisualThemeProperty, kVisualThemeVersion, nullptr);
        }
    }

    Property::Property() {
    }

    Property::Property(juce::AudioProcessorValueTreeState& apvts) {
        loadAPVTS(apvts);
    }

    void Property::loadAPVTS(juce::AudioProcessorValueTreeState& apvts) {
        std::lock_guard<std::mutex> lock_guard{mutex_};
        loadAPVTSFromFile(apvts);
        // a fresh (or freshly migrated) state already uses the current theme defaults
        apvts.state.setProperty(kVisualThemeProperty, kVisualThemeVersion, nullptr);
    }

    void Property::loadAPVTSFromFile(juce::AudioProcessorValueTreeState& apvts) {
        if (checkCreateDirectory()) {
            if (const auto xml = juce::XmlDocument::parse(kUIPath); xml) {
                const auto loaded_state = juce::ValueTree::fromXml(*xml);
                if (!loaded_state.hasType(zlstate::schema::kUISettings) &&
                    !loaded_state.hasType(zlstate::schema::legacy::kUISettings)) {
                    return;
                }

                juce::ValueTree migrated_state(zlstate::schema::kUISettings);
                migrated_state.copyPropertiesAndChildrenFrom(loaded_state, nullptr);
                const auto theme_outdated = static_cast<int>(
                    migrated_state.getProperty(kVisualThemeProperty, 0)) < kVisualThemeVersion;
                migrateVisualTheme(migrated_state);
                apvts.replaceState(migrated_state);

                if (loaded_state.hasType(zlstate::schema::legacy::kUISettings) || theme_outdated) {
                    if (const auto migrated_xml = migrated_state.createXml(); migrated_xml) {
                        migrated_xml->writeTo(kUIPath);
                    }
                }
            }
        }
    }

    void Property::saveAPVTS(juce::AudioProcessorValueTreeState& apvts) {
        std::lock_guard<std::mutex> lock{mutex_};
        if (checkCreateDirectory()) {
            if (const auto xml = apvts.copyState().createXml(); xml) {
                if (!xml->writeTo(kUIPath)) {
                    return;
                }
            }
        }
    }

    bool Property::checkCreateDirectory() const {
        // create directory if not exists
        if (!kPath.isDirectory()) {
            if (!kPath.createDirectory()) {
                return false;
            }
        }
        // check if UI preset exists
        if (kUIPath.existsAsFile()) {
            return true;
        }
        // check if old UI preset exists
        // yes -> copy old UI preset to UI preset
        if (kOldUIPath.existsAsFile()) {
            if (const auto c_res = kOldUIPath.copyFileTo(kUIPath); c_res) {
                if (const auto d_res = kOldUIPath.deleteFile(); d_res) {
                    return true;
                }
            }
        }
        // no -> create a blank UI preset
        const auto res = kUIPath.create();
        return res.wasOk();
    }
}
