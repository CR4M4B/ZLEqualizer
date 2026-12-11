// Copyright (C) 2026 - zsliu98
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <atomic>
#include <unordered_set>

#include "component_attachment.hpp"

namespace zlgui::attachment {
    class ComponentUpdater {
    public:
        ComponentUpdater() = default;

        ComponentUpdater(const ComponentUpdater&) = delete;
        ComponentUpdater& operator=(const ComponentUpdater&) = delete;

        void addAttachment(ComponentAttachment& attachment) {
            attachments_.insert(&attachment);
        }

        void removeAttachment(ComponentAttachment& attachment) {
            attachments_.erase(&attachment);
        }

        void updateComponents() {
            if (detail::consumeFlag(updater_flag_)) {
                for (auto& attachment : attachments_) {
                    attachment->updateComponent();
                }
            }
        }

        std::atomic<bool>& getFlag() noexcept { return updater_flag_; }

    private:
        std::unordered_set<ComponentAttachment*> attachments_;
        std::atomic<bool> updater_flag_{true};
    };
}
