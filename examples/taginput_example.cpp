// TagInput: a row of removable tag pills plus a draft text field -- one
// State<TagState> (committed tags plus the draft field's live text),
// one TagInput, one Label echoing the tag count. Uses the same live
// `input` event Autocomplete does; typing a comma commits the draft as
// a new tag and clears it, handled entirely by this example's own
// onInput(), not TagInput's. Like every widget example:
// runTagInputDsl()/runTagInputExplicit() build and serve the same app
// two ways, picked by main() via `--style=dsl|explicit` (default: dsl)
// through support/ExampleCli.h.
//
// Type in the browser, then a comma -- the word before it becomes a
// pill; click a pill's "x" to remove it.
#include "lumina/config/ConfigLoader.hpp"
#include "lumina/core/State.h"
#include "lumina/layouts/Column.h"
#include "lumina/net/Server.hpp"
#include "lumina/widgets/Label.h"
#include "lumina/widgets/TagInput.h"

#include "support/ExampleCli.h"

#include <format>
#include <string>
#include <vector>

using lumina::layouts::Column;
using lumina::layouts::ColumnProps;
using lumina::widgets::Label;
using lumina::widgets::TagInput;

namespace {
    struct TagState {
        std::vector<std::string> tags = {"C++", "Rust"};
        std::string draft;
    };

    // Comma commits the typed word as a new tag and clears the draft.
    // Blank/whitespace-only entries (e.g. a lone ",") are dropped
    // rather than becoming an empty pill.
    void handleInput(lumina::core::State<TagState>& tagState, const std::string& value) {
        if (!value.empty() && value.back() == ',') {
            std::string tag = value.substr(0, value.size() - 1);
            while (!tag.empty() && tag.front() == ' ') tag.erase(tag.begin());
            while (!tag.empty() && tag.back() == ' ') tag.pop_back();
            tagState.update([&tag](TagState current) {
                if (!tag.empty()) current.tags.push_back(tag);
                current.draft.clear();
                return current;
            });
        } else {
            tagState.update([&value](TagState current) {
                current.draft = value;
                return current;
            });
        }
    }

    void handleRemove(lumina::core::State<TagState>& tagState, const std::string& tag) {
        tagState.update([&tag](TagState current) {
            std::erase(current.tags, tag);
            return current;
        });
    }

    int runTagInputDsl(int argc, char** argv) {
        auto config = lumina::config::ConfigLoader::load(argc, argv);

        lumina::core::State<TagState> tagState(TagState{});

        auto buildUi = [&] {
            const TagState& s = tagState.get();
            return Column(ColumnProps{.id = "app-root", .gap = 16}, [&] {
                Label("count-label", std::format("{} tag(s)", s.tags.size()));

                TagInput field("skills", s.tags, s.draft, "Add a skill, then a comma...");
                field.onInput([&tagState](const std::string& value) { handleInput(tagState, value); });
                field.onRemoveTag([&tagState](const std::string& tag) { handleRemove(tagState, tag); });
            }).build();
        };

        lumina::net::Server<false> server(std::move(config), buildUi().getOutput());
        server.renderOn(buildUi, tagState);

        server.runWithSignalHandling();
        return 0;
    }

    // Explicit version: the exact same app, built the traditional way.
    // Produces an identical VNode tree and identical wire behavior;
    // compare against runTagInputDsl() line for line.
    int runTagInputExplicit(int argc, char** argv) {
        auto config = lumina::config::ConfigLoader::load(argc, argv);

        lumina::core::State<TagState> tagState(TagState{});

        auto buildUi = [&] {
            const TagState& s = tagState.get();

            Label countLabel("count-label", std::format("{} tag(s)", s.tags.size()));

            TagInput field("skills", s.tags, s.draft, "Add a skill, then a comma...");
            field.onInput([&tagState](const std::string& value) { handleInput(tagState, value); });
            field.onRemoveTag([&tagState](const std::string& tag) { handleRemove(tagState, tag); });

            Column root("app-root");
            root.style().gap = 16;
            root.addChild(countLabel.build());
            root.addChild(field.build());
            return root.build();
        };

        lumina::net::Server<false> server(std::move(config), buildUi().getOutput());
        server.renderOn(buildUi, tagState);

        server.runWithSignalHandling();
        return 0;
    }
} // namespace

int main(int argc, char** argv) {
    return lumina::examples::runWithStyleFlag(argc, argv, runTagInputDsl, runTagInputExplicit);
}
