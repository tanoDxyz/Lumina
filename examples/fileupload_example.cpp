// FileUpload: a native file picker with a client-driven progress bar --
// one State<std::string> (the status line under the picker), one
// FileUpload, one Label. Built on the raw-body HTTP upload primitive
// (see Server::onUpload()), not the WebSocket patch pipeline every other
// widget uses. Same shape as every example here: runFileUploadDsl() and
// runFileUploadExplicit() build and serve the identical app two ways;
// main() picks via `--style=dsl|explicit` (default: dsl) through
// support/ExampleCli.h.
//
// Pick a file in the browser -- the progress bar tracks the upload live
// (purely client-side, see www/index.html). Server::onUpload() streams
// every chunk straight to ./uploads/ as it arrives, never buffering the
// whole file in memory, and calls this file's handler only once the file
// is fully written -- that's what updates the status line for every
// connected client. Try a file larger than --max-upload-bytes (default
// 20 MiB) to see the 413 rejection: whatever had already streamed to
// disk is deleted, not left behind as a truncated file.
#include "lumina/config/ConfigLoader.hpp"
#include "lumina/core/State.h"
#include "lumina/layouts/Column.h"
#include "lumina/net/Server.hpp"
#include "lumina/widgets/FileUpload.h"
#include "lumina/widgets/Label.h"

#include "support/ExampleCli.h"

#include <cstdint>
#include <string>

using lumina::layouts::Column;
using lumina::layouts::ColumnProps;
using lumina::widgets::FileUpload;
using lumina::widgets::Label;

namespace {
    int runFileUploadDsl(int argc, char** argv) {
        auto config = lumina::config::ConfigLoader::load(argc, argv);

        lumina::core::State<std::string> statusText("No file selected");

        auto buildUi = [&] {
            return Column(ColumnProps{.id = "app-root", .gap = 16}, [&] {
                Label("upload-label", "Pick a file to upload:");
                FileUpload("avatar-upload", statusText.get());
            }).build();
        };

        lumina::net::Server<false> server(std::move(config), buildUi().getOutput());
        server.renderOn(buildUi, statusText);

        // Registered once, before run() -- the same "wired the older
        // way, directly against Server" precedent ListView's own scroll
        // reporting already established, since receiving uploaded bytes
        // needs Server-level HTTP machinery no widget's own .on()
        // reaches. `filename`/`sizeBytes` describe the file Server has
        // *already* streamed to uploads/ by the time this runs -- see
        // Server::onUpload()'s own doc comment for why there's no raw
        // bytes to handle here anymore. Runs on the same event-loop
        // thread as every other handler in this file (see
        // Server::handleUpload()'s own doc comment), so statusText.set()
        // below re-renders exactly the way any click handler's
        // State<T>::set() would -- no defer() needed.
        server.onUpload(
            "avatar-upload", "uploads", [&statusText](const std::string& filename, std::uintmax_t sizeBytes) {
                statusText.set(
                    "Uploaded: " + filename + " (" + std::to_string(sizeBytes) + " bytes) -> uploads/" + filename);
            });

        server.runWithSignalHandling();
        return 0;
    }

    // Explicit version: the exact same app, built the traditional way.
    // Produces an identical VNode tree and identical wire behavior;
    // compare against runFileUploadDsl() line for line.
    int runFileUploadExplicit(int argc, char** argv) {
        auto config = lumina::config::ConfigLoader::load(argc, argv);

        lumina::core::State<std::string> statusText("No file selected");

        auto buildUi = [&] {
            Label uploadLabel("upload-label", "Pick a file to upload:");
            FileUpload upload("avatar-upload", statusText.get());

            Column root("app-root");
            root.style().gap = 16;
            root.addChild(uploadLabel.build());
            root.addChild(upload.build());
            return root.build();
        };

        lumina::net::Server<false> server(std::move(config), buildUi().getOutput());
        server.renderOn(buildUi, statusText);

        server.onUpload(
            "avatar-upload", "uploads", [&statusText](const std::string& filename, std::uintmax_t sizeBytes) {
                statusText.set(
                    "Uploaded: " + filename + " (" + std::to_string(sizeBytes) + " bytes) -> uploads/" + filename);
            });

        server.runWithSignalHandling();
        return 0;
    }
} // namespace

int main(int argc, char** argv) {
    return lumina::examples::runWithStyleFlag(argc, argv, runFileUploadDsl, runFileUploadExplicit);
}
