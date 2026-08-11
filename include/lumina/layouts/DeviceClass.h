//
// Created by syed tanveer hussain on 06/08/2026.
//

#ifndef PROJECT_DEVICECLASS_H
#define PROJECT_DEVICECLASS_H

#include <algorithm>
#include <string>

namespace lumina::layouts {
    enum class DeviceClass { Mobile, Tablet, Desktop };

    // Fallback: classifies a viewport into conventional breakpoints
    // (Bootstrap/Tailwind-style: <768px mobile, <1024px tablet, else
    // desktop), keyed off the *shorter* of the two dimensions so a phone
    // rotated to landscape doesn't misread as a tablet. Still just a guess
    // from pixels though -- large phones can report CSS dimensions that
    // overlap a small tablet's -- so this is used only when the client
    // didn't report a real classification (see the overload below).
    inline DeviceClass classifyDevice(int viewportWidth, int viewportHeight) {
        const int shortEdge = std::min(viewportWidth, viewportHeight);
        if (shortEdge < 768) return DeviceClass::Mobile;
        if (shortEdge < 1024) return DeviceClass::Tablet;
        return DeviceClass::Desktop;
    }

    // Primary classification: trusts the client's own report (see
    // www/index.html's classifyDeviceClientSide()) over guessing from
    // pixels, since the client can read navigator.userAgent and
    // maxTouchPoints -- signals the server never sees otherwise.
    // `reportedClass` should be "mobile"/"tablet"/"desktop" (see
    // reportViewport()'s wire format); anything else (empty, malformed, or
    // an older client) falls through to the width/height overload above,
    // so a connection is never left unclassified.
    inline DeviceClass classifyDevice(const std::string& reportedClass, int viewportWidth, int viewportHeight) {
        if (reportedClass == "mobile") return DeviceClass::Mobile;
        if (reportedClass == "tablet") return DeviceClass::Tablet;
        if (reportedClass == "desktop") return DeviceClass::Desktop;
        return classifyDevice(viewportWidth, viewportHeight);
    }
} // layouts
// lumina

#endif //PROJECT_DEVICECLASS_H
