//
// Created by syed tanveer hussain on 06/08/2026.
//

#ifndef PROJECT_DEVICECLASS_H
#define PROJECT_DEVICECLASS_H

namespace lumina::layouts {
    enum class DeviceClass { Mobile, Tablet, Desktop };

    // Classifies a reported viewport width using conventional breakpoints
    // (matches common Bootstrap/Tailwind thresholds: <768px mobile,
    // <1024px tablet, else desktop). Not configurable today -- add a
    // threshold parameter if a caller ever needs different cutoffs.
    inline DeviceClass classifyDevice(int viewportWidth) {
        if (viewportWidth < 768) return DeviceClass::Mobile;
        if (viewportWidth < 1024) return DeviceClass::Tablet;
        return DeviceClass::Desktop;
    }
} // layouts
// lumina

#endif //PROJECT_DEVICECLASS_H
