// Autocomplete: a text field with a live-filtered suggestion dropdown --
// one State<SearchState> (the live query plus whether the dropdown
// should be open), one Autocomplete, one Label echoing the current
// query. The first (and, at time of writing, only) widget in this
// catalog built on the live `input` event primitive (see www/index.html's
// own doc comment on handleInputEvent) rather than "change" -- see
// TextInput.h's own doc comment for why "change" stays the catalog's
// default and this is the deliberate exception. Same shape as
// button_example.cpp's own top comment describes for every widget-gallery
// example: runAutocompleteDsl() and runAutocompleteExplicit() build and
// serve the identical app two different ways, and main() picks between
// them via `--style=dsl|explicit` (default: dsl) using the shared
// dispatcher in support/ExampleCli.h.
//
// Type in the browser -- suggestions filter live, no need to press Enter
// or click away first; click one to select it.
#include "lumina/config/ConfigLoader.hpp"
#include "lumina/core/State.h"
#include "lumina/layouts/Column.h"
#include "lumina/net/Server.hpp"
#include "lumina/widgets/Autocomplete.h"
#include "lumina/widgets/Label.h"

#include "support/ExampleCli.h"

#include <algorithm>
#include <cctype>
#include <string>
#include <vector>

using lumina::layouts::Column;
using lumina::layouts::ColumnProps;
using lumina::widgets::Autocomplete;
using lumina::widgets::Label;

namespace {
    // A small fixed pool -- this catalog's own widget names, so the demo
    // needs no separate "sample data" concept. Filtering (a plain
    // case-insensitive substring match, capped at 6 results) is entirely
    // this example's own job, not Autocomplete's -- see Autocomplete.h's
    // own top comment on why the widget owns none of it.
    std::vector<std::string> filterWords(const std::string& query) {
        static const std::vector<std::string> pool = {
            "Autocomplete", "Avatar", "Badge", "Breadcrumb", "Button", "Calendar", "Chart", "Checkbox",
            "Chip", "ColorPicker", "DatePicker", "Dialog", "Divider", "Expansion", "Gauge", "GlowButton",
            "Image", "Knob", "Label", "Link", "ListView", "Menu", "NumberInput", "Picker", "ProgressBar",
            "RadioGroup", "Rating", "Slider", "Spinner", "Stepper", "Switch", "Table", "Tabs", "TextArea",
            "TextInput", "Timeline", "TimePicker", "Tooltip", "Tree",
        };
        if (query.empty()) return {};
        auto toLower = [](std::string s) {
            std::ranges::transform(s, s.begin(), [](unsigned char c) { return std::tolower(c); });
            return s;
        };
        const std::string lowerQuery = toLower(query);
        std::vector<std::string> matches;
        for (const auto& word : pool) {
            if (toLower(word).find(lowerQuery) != std::string::npos) {
                matches.push_back(word);
                if (matches.size() >= 6) break;
            }
        }
        return matches;
    }

    struct SearchState {
        std::string query;
        // Distinct from "query is non-empty" -- selecting a suggestion
        // sets `query` to that suggestion's own text, which would still
        // match itself if this were derived from `query` alone, leaving
        // the dropdown open right after a selection. Explicit state
        // instead, same "caller tracks exactly what it needs, not what
        // could be derived" stance as every other widget's own FormState
        // in this catalog.
        bool showSuggestions = false;
    };

    int runAutocompleteDsl(int argc, char** argv) {
        auto config = lumina::config::ConfigLoader::load(argc, argv);

        lumina::core::State<SearchState> search(SearchState{});

        auto buildUi = [&] {
            const SearchState& s = search.get();
            return Column(ColumnProps{.id = "app-root", .gap = 16}, [&] {
                Label("query-label", s.query.empty() ? "Type to search..." : "Query: " + s.query);

                Autocomplete field("word-search", s.query, "Search widget names...");
                field.setSuggestions(s.showSuggestions ? filterWords(s.query) : std::vector<std::string>{});
                field.onInput([&search](const std::string& value) {
                    search.update([&value](SearchState current) {
                        current.query = value;
                        current.showSuggestions = !value.empty();
                        return current;
                    });
                });
                field.onSelect([&search](const std::string& chosen) {
                    search.update([&chosen](SearchState current) {
                        current.query = chosen;
                        current.showSuggestions = false;
                        return current;
                    });
                });
            }).build();
        };

        lumina::net::Server<false> server(std::move(config), buildUi().getOutput());
        server.renderOn(buildUi, search);

        server.runWithSignalHandling();
        return 0;
    }

    // Explicit version: the exact same app, built the traditional way.
    // Produces an identical VNode tree and identical wire behavior;
    // compare against runAutocompleteDsl() line for line.
    int runAutocompleteExplicit(int argc, char** argv) {
        auto config = lumina::config::ConfigLoader::load(argc, argv);

        lumina::core::State<SearchState> search(SearchState{});

        auto buildUi = [&] {
            const SearchState& s = search.get();

            Label queryLabel("query-label", s.query.empty() ? "Type to search..." : "Query: " + s.query);

            Autocomplete field("word-search", s.query, "Search widget names...");
            field.setSuggestions(s.showSuggestions ? filterWords(s.query) : std::vector<std::string>{});
            field.onInput([&search](const std::string& value) {
                search.update([&value](SearchState current) {
                    current.query = value;
                    current.showSuggestions = !value.empty();
                    return current;
                });
            });
            field.onSelect([&search](const std::string& chosen) {
                search.update([&chosen](SearchState current) {
                    current.query = chosen;
                    current.showSuggestions = false;
                    return current;
                });
            });

            Column root("app-root");
            root.style().gap = 16;
            root.addChild(queryLabel.build());
            root.addChild(field.build());
            return root.build();
        };

        lumina::net::Server<false> server(std::move(config), buildUi().getOutput());
        server.renderOn(buildUi, search);

        server.runWithSignalHandling();
        return 0;
    }
} // namespace

int main(int argc, char** argv) {
    return lumina::examples::runWithStyleFlag(argc, argv, runAutocompleteDsl, runAutocompleteExplicit);
}
