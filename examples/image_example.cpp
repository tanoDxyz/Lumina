// Image: a "next image" gallery -- one State<int> indexing into a fixed
// local array of placeholder image URLs, one Image showing the current one,
// one Label showing its alt text. Like every widget example:
// runImageDsl()/runImageExplicit() build and serve the same app two ways,
// picked by main() via `--style=dsl|explicit` (default: dsl) through
// support/ExampleCli.h.
//
// Image has no events of its own, so it's driven from a Button's
// onClick(). URLs point at picsum.photos (a stable placeholder-image
// service); this demo only cares that `src` renders as a real
// `<img src="...">`.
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

    // Builder DSL version: a bare `Widget(...)` statement inside Column's
    // body lambda attaches itself as a child automatically -- no
    // `.addChild()` below. See lumina/core/Builder.h for the mechanism.
    int runImageDsl(int argc, char** argv) {
        auto config = lumina::config::ConfigLoader::load(argc, argv);

        lumina::core::State<int> imageIndex(0);

        // Called fresh on every render -- no persistent widget tree, just
        // plain C++ describing what the page looks like right now.
        auto buildUi = [&] {
            const GalleryEntry& current = kImages[imageIndex.get()];
            return Column(ColumnProps{.id = "app-root", .gap = 16}, [&] {
                Image("gallery-image", current.url, current.alt);
                Label("gallery-caption", current.alt);
                // Registers with whatever Server is currently running --
                // this first buildUi() call happens before the Server
                // below exists, so this registration is a harmless no-op;
                // every later buildUi() call registers correctly.
                Button("next-image-btn", "Next Image").onClick([&imageIndex](const std::string&) {
                    imageIndex.update([](int i) { return (i + 1) % static_cast<int>(kImages.size()); });
                });
            }).build();
        };

        lumina::net::Server<false> server(std::move(config), buildUi().getOutput());

        // Folds "re-render on imageIndex changing, plus on connection
        // open/close" into one call -- see button_example.cpp for the
        // explicit subscribe()+onConnectionsChanged() pair this replaces.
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

        server.renderOn(buildUi, imageIndex);

        server.runWithSignalHandling();
        return 0;
    }
} // namespace

int main(int argc, char** argv) {
    return lumina::examples::runWithStyleFlag(argc, argv, runImageDsl, runImageExplicit);
}
