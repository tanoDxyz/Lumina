//
// Created by syed tanveer hussain on 06/08/2026.
//

#include "lumina/layouts/Responsive.h"

#include <utility>

namespace lumina::layouts {
    Responsive::Responsive(std::string id) : id(std::move(id)) {}

    Responsive& Responsive::whenMobile(Builder builder) {
        mobileBuilder = std::move(builder);
        return *this;
    }

    Responsive& Responsive::whenTablet(Builder builder) {
        tabletBuilder = std::move(builder);
        return *this;
    }

    Responsive& Responsive::whenDesktop(Builder builder) {
        desktopBuilder = std::move(builder);
        return *this;
    }

    lumina::core::VNode Responsive::build(DeviceClass device) const {
        const Builder* chosen = nullptr;
        switch (device) {
            case DeviceClass::Mobile:
                chosen = mobileBuilder ? &mobileBuilder : (tabletBuilder ? &tabletBuilder : &desktopBuilder);
                break;
            case DeviceClass::Tablet:
                chosen = tabletBuilder ? &tabletBuilder : (desktopBuilder ? &desktopBuilder : &mobileBuilder);
                break;
            case DeviceClass::Desktop:
                chosen = desktopBuilder ? &desktopBuilder : (tabletBuilder ? &tabletBuilder : &mobileBuilder);
                break;
        }

        if (!chosen || !*chosen) {
            return lumina::core::VNode(id, "<div id=\"" + id + "\" class=\"lumina-responsive\"></div>");
        }

        lumina::core::VNode inner = (*chosen)();
        std::string html = "<div id=\"" + id + "\" class=\"lumina-responsive\">" + inner.getOutput() + "</div>";
        lumina::core::VNode wrapper(id, std::move(html));
        wrapper.addChild(std::move(inner));
        return wrapper;
    }
} // layouts
// lumina
