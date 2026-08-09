// Image: a "next image" gallery -- one State<int> indexing into a fixed
// local array of placeholder image URLs, one Image showing the current one,
// one Label showing its alt text. Same shape as button_example.cpp (see
// that file's own top comment for the general pattern every widget-gallery
// example follows): runImageDsl() and runImageExplicit() build and serve
// the identical app two different ways, and main() picks between them via
// `--style=dsl|explicit` (default: dsl) using the shared dispatcher in
// support/ExampleCli.h.
//
// Image has no events of its own (see Image.h) -- there's nothing to
// subscribe to on the widget itself, so like every other passive widget in
// this gallery it's driven from a Button's onClick() instead, exactly like
// button_example.cpp's own click handler. The URLs below point at
// picsum.photos, a well-known stable placeholder-image service; this demo
// only cares that `src` renders as a real <img src="...">, not that any
// particular bytes actually load in whatever environment runs it.
#include "lumina/config/ConfigLoader.hpp"
#include "lumina/core/State.h"
#include "lumina/layouts/Column.h"
#include "lumina/net/Server.hpp"
#include "lumina/widgets/Button.h"
#include "lumina/widgets/Image.h"
#include "lumina/widgets/Label.h"

#include "support/ExampleCli.h"

#include <array>
#include <string>

using lumina::layouts::Column;
using lumina::layouts::ColumnProps;
using lumina::widgets::Button;
using lumina::widgets::Image;
using lumina::widgets::Label;

namespace {
    struct GalleryEntry {
        const char* url;
        const char* alt;
    };

    // Fixed gallery the demo cycles through -- not State itself, just the
    // data State<int>'s index below points into.
    constexpr std::array<GalleryEntry, 3> kImages = {{
        {"https://picsum.photos/id/237/400/300", "A black puppy lying down"},
        {"https://picsum.photos/id/1015/400/300", "A river winding through a valley"},
        {"https://picsum.photos/id/1025/400/300", "A dog wearing a knitted hat"},
    }};

    // Builder DSL version: a bare `Widget(...)` statement, written inside
    // Column's body lambda, attaches itself as a child automatically -- no
    // `.addChild()` call anywhere below. See lumina/core/Builder.h for the
    // mechanism, and its own @warning for the one sharp edge (a *named*
    // local registers when it goes out of scope, not at the line it's
    // declared) worth knowing before reaching for this on a bigger tree.
    int runImageDsl(int argc, char** argv) {
        auto config = lumina::config::ConfigLoader::load(argc, argv);

        lumina::core::State<int> imageIndex(0);

        // Called fresh on every render -- there's no persistent widget
        // tree anywhere, just plain C++ describing what the page should
        // look like *right now* (see State<T>'s own doc comment for why
        // that's the model everywhere in Lumina, not just here).
        auto buildUi = [&] {
            const GalleryEntry& current = kImages[imageIndex.get()];
            return Column(ColumnProps{.id = "app-root", .gap = 16}, [&] {
                Image("gallery-image", current.url, current.alt);
                Label("gallery-caption", current.alt);
                // Button::onClick() registers with whatever Server is
                // *currently running* (see EventBinding.h) -- but this
                // first buildUi() call happens as an argument to the
                // Server constructor below, i.e. before that Server
                // exists, so this first .onClick() call is a no-op
                // (nothing to register with yet). That's fine: this
                // first build's only job is producing the static page's
                // initial HTML, not wiring anything live, and by the
                // time any real click could possibly arrive -- which
                // needs a browser to load the page and open a WebSocket
                // connection first -- the Server has long since finished
                // constructing, and every buildUi() call after this one
                // correctly registers the handler.
                Button("next-image-btn", "Next Image").onClick([&imageIndex](const std::string&) {
                    imageIndex.update([](int i) { return (i + 1) % static_cast<int>(kImages.size()); });
                });
            }).build();
        };

        lumina::net::Server<false> server(std::move(config), buildUi().getOutput());

        // Server::renderOn() (see its own doc comment in Server.hpp) folds
        // "re-render on imageIndex changing, and also on every connection
        // open/close" into one call -- equivalent to the explicit
        // subscribe()+onConnectionsChanged() pair spelled out by hand in
        // button_example.cpp (examples/button_example.cpp), which remains
        // the from-scratch reference for what this convenience actually
        // does under the hood.
        server.renderOn(buildUi, imageIndex);

        server.runWithSignalHandling();
        return 0;
    }

    // Explicit version: the exact same app, built the traditional way --
    // every widget a named local, attached via `.addChild()` -- instead of
    // the builder DSL above. Produces an identical VNode tree and identical
    // wire behavior; compare against runImageDsl() line for line.
    int runImageExplicit(int argc, char** argv) {
        auto config = lumina::config::ConfigLoader::load(argc, argv);

        lumina::core::State<int> imageIndex(0);

        auto buildUi = [&] {
            const GalleryEntry& current = kImages[imageIndex.get()];

            Image galleryImage("gallery-image", current.url, current.alt);
            Label galleryCaption("gallery-caption", current.alt);
            Button nextButton("next-image-btn", "Next Image");
            nextButton.onClick([&imageIndex](const std::string&) {
                imageIndex.update([](int i) { return (i + 1) % static_cast<int>(kImages.size()); });
            });

            Column root("app-root");
            root.style().gap = 16;
            root.addChild(galleryImage.build());
            root.addChild(galleryCaption.build());
            root.addChild(nextButton.build());
            return root.build();
        };

        lumina::net::Server<false> server(std::move(config), buildUi().getOutput());

        // Identical wiring to runImageDsl() above -- see its own comment
        // for what Server::renderOn() is actually doing.
        server.renderOn(buildUi, imageIndex);

        server.runWithSignalHandling();
        return 0;
    }
} // namespace

int main(int argc, char** argv) {
    return lumina::examples::runWithStyleFlag(argc, argv, runImageDsl, runImageExplicit);
}
