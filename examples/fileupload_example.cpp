// FileUpload: a native file picker with a client-driven progress bar --
// one State<std::string> (the status line under the picker), one
// FileUpload, one Label. The first (and, at time of writing, only)
// widget in this catalog built on the raw-body HTTP upload primitive
// (see Server::onUpload()'s and www/index.html's own doc comments)
// rather than the WebSocket patch pipeline every other widget reports
// through. Same shape as button_example.cpp's own top comment describes
// for every widget-gallery example: runFileUploadDsl() and
// runFileUploadExplicit() build and serve the identical app two
// different ways, and main() picks between them via `--style=dsl|
// explicit` (default: dsl) using the shared dispatcher in
// support/ExampleCli.h.
//
// Pick a file in the browser -- the progress bar tracks the upload live
// (purely client-side, see www/index.html's own doc comment on why),
// and once it lands server-side this file writes it to ./uploads/ and
// updates the status line for every connected client to see. Try a file
// larger than --max-upload-bytes (default 20 MiB) to see the 413
// rejection.
#include "lumina/config/ConfigLoader.hpp"
#include "lumina/core/State.h"
#include "lumina/layouts/Column.h"
#include "lumina/net/Server.hpp"
#include "lumina/widgets/FileUpload.h"
#include "lumina/widgets/Label.h"

#include "support/ExampleCli.h"

#include <filesystem>
#include <fstream>
#include <string>

using lumina::layouts::Column;
using lumina::layouts::ColumnProps;
using lumina::widgets::FileUpload;
using lumina::widgets::Label;

namespace {
    // `rawFilename` is untrusted, caller-supplied data -- see
    // Server::onUpload()'s own doc comment. Keeping only the final path
    // component (and refusing to let that be empty or a bare "."/"..")
    // is what stops a filename like "../../etc/passwd" from writing
    // outside uploads/ at all; anything more elaborate (extension
    // allow-lists, length limits, ...) is a real app's own policy, not
    // this demo's job to model.
    std::string sanitizeFilename(const std::string& rawFilename) {
        std::string name = rawFilename;
        if (const auto slashPos = name.find_last_of("/\\"); slashPos != std::string::npos) {
            name = name.substr(slashPos + 1);
        }
        if (name.empty() || name == "." || name == "..") {
            name = "upload";
        }
        return name;
    }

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
        // reporting already established, since receiving the actual
        // uploaded bytes needs Server-level HTTP machinery no widget's
        // own .on() reaches. Runs on the same event-loop thread as every
        // other handler in this file (see Server::handleUpload()'s own
        // doc comment), so statusText.set() below re-renders exactly
        // the way any click handler's State<T>::set() would -- no
        // defer() needed.
        server.onUpload("avatar-upload", [&statusText](const std::string& filename, std::string data) {
            const std::string safeName = sanitizeFilename(filename);
            std::filesystem::create_directories("uploads");
            std::ofstream out("uploads/" + safeName, std::ios::binary);
            out.write(data.data(), static_cast<std::streamsize>(data.size()));
            statusText.set(
                "Uploaded: " + filename + " (" + std::to_string(data.size()) + " bytes) -> uploads/" + safeName);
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

        server.onUpload("avatar-upload", [&statusText](const std::string& filename, std::string data) {
            const std::string safeName = sanitizeFilename(filename);
            std::filesystem::create_directories("uploads");
            std::ofstream out("uploads/" + safeName, std::ios::binary);
            out.write(data.data(), static_cast<std::streamsize>(data.size()));
            statusText.set(
                "Uploaded: " + filename + " (" + std::to_string(data.size()) + " bytes) -> uploads/" + safeName);
        });

        server.runWithSignalHandling();
        return 0;
    }
} // namespace

int main(int argc, char** argv) {
    return lumina::examples::runWithStyleFlag(argc, argv, runFileUploadDsl, runFileUploadExplicit);
}
