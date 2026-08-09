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
    // Picks and calls exactly one of up to three registered builders --
    // real callables that build and return a VNode, i.e. "GUI methods" --
    // based on the current DeviceClass. This is the server-side answer to
    // a responsive layout: the branch happens in C++, driven by a viewport
    // width the client reports over the ordinary event channel (see
    // main.cpp's "__client__"/"viewport" wiring and www/index.html's
    // reportViewport()), not via CSS media queries -- Lumina's own C++
    // code decides which layout gets built at all, not the browser.
    //
    // @par Per-connection, unlike the rest of the demo's state
    // clickCount/items/form are global -- every connection sees the same
    // counter, the same item list. DeviceClass is the one exception:
    // each connection's own reported viewport width (PerSocketData::
    // viewportWidth) drives its own render, so a phone and a desktop
    // open at the same time each see their own appropriate layout,
    // built and diffed against their own baseline -- see runServer()'s
    // renderAll() in main.cpp, which rebuilds and sends a personalized
    // patch batch per connection rather than broadcasting one shared one.
    class Responsive {
        public:
            using Builder = std::function<lumina::core::VNode()>;

            explicit Responsive(std::string id);

            // Each is optional; build() falls back sensibly (mobile-first)
            // if the exact matching class's builder wasn't registered --
            // see build()'s doc comment.
            Responsive& whenMobile(Builder builder);
            Responsive& whenTablet(Builder builder);
            Responsive& whenDesktop(Builder builder);

            // Calls exactly one registered builder -- the one matching
            // `device`, or the nearest registered fallback (Mobile falls
            // back to Tablet then Desktop; Desktop falls back to Tablet
            // then Mobile; Tablet falls back to Desktop then Mobile) -- and
            // wraps its VNode in a container carrying this Responsive's own
            // id. That wrapping is what lets the diff engine address "the
            // whole responsive region changed" with one SetOutputOp when
            // the device class itself flips, rather than trying to diff two
            // structurally unrelated subtrees node-by-node against each
            // other.
            // @return An empty container if no builder was ever registered
            //         -- a caller mistake, not something worth crashing
            //         over.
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
