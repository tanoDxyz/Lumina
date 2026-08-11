//
// Created by syed tanveer hussain on 06/08/2026.
//

#ifndef PROJECT_RESPONSIVE_H
#define PROJECT_RESPONSIVE_H
#include <functional>
#include <string>

#include "lumina/core/VNode.h"
#include "lumina/layouts/DeviceClass.h"

namespace lumina::layouts {
    // Picks and calls exactly one of up to three registered builders based
    // on the current DeviceClass. This is the server-side answer to a
    // responsive layout: the branch happens in C++, driven by a viewport
    // size the client reports over the event channel (see
    // responsive_example.cpp and www/index.html's reportViewport()), not
    // via CSS media queries. classifyDevice() (DeviceClass.h) turns a
    // reported size into a DeviceClass, keyed off the shorter dimension so
    // a rotated phone stays Mobile.
    //
    // @par Per-connection, unlike most State<T> (typically global).
    // DeviceClass is per-connection: each connection's reported viewport
    // drives its own render, so a phone and a desktop open at once each
    // see their own layout. Needs a hand-written per-connection render
    // loop, not Server::renderAll()/renderOn() (which broadcast one shared
    // tree) -- see responsive_example.cpp for the loop.
    class Responsive {
        public:
            using Builder = std::function<lumina::core::VNode()>;

            explicit Responsive(std::string id);

            // Each is optional; build() falls back sensibly if the exact
            // matching builder wasn't registered -- see build().
            Responsive& whenMobile(Builder builder);
            Responsive& whenTablet(Builder builder);
            Responsive& whenDesktop(Builder builder);

            // Calls the builder matching `device`, or the nearest
            // registered fallback (Mobile -> Tablet -> Desktop; Desktop ->
            // Tablet -> Mobile; Tablet -> Desktop -> Mobile), and wraps its
            // VNode in a container carrying this Responsive's id. The
            // wrapper lets the diff engine replace the whole region with
            // one SetOutputOp when the device class flips, instead of
            // diffing two unrelated subtrees node-by-node.
            // @return An empty container if no builder was ever registered.
            lumina::core::VNode build(DeviceClass device) const;

        private:
            std::string id;
            Builder mobileBuilder;
            Builder tabletBuilder;
            Builder desktopBuilder;
    };
} // layouts
// lumina

#endif //PROJECT_RESPONSIVE_H
