// HttpRoutes: multiple custom HTTP routes on *one* Server, alongside its
// own ordinary reactive WebSocket UI -- onGet()/onCustomMethod() for
// routing by method, streamFileDownload() for large-data download (the
// counterpart to onUpload()'s upload half), renderPage() for a one-shot
// widget-built HTML page with no raw HTML written by this file, and
// registerPage()/renderPageOn() for a second page that's genuinely
// *reactive* -- real clicks, real live updates. Not a widget example:
// like server_stats_example.cpp/responsive_example.cpp, this demonstrates
// core framework capability.
//
// Six routes/pages on one server:
//
//   GET  /              the ordinary reactive UI -- pick a file, see it
//                        appear below, with its own download link and a
//                        purge button.
//   POST /upload/:id    the existing onUpload() primitive (see
//                        fileupload_example.cpp), reused as-is.
//   GET  /status         a second, unrelated page built from the same
//                        Card/Column/Label API, handed to renderPage() --
//                        one plain HTML response, not interactive (see
//                        GET /counter for that).
//   GET  /counter         a third, independently reactive page via
//                        registerPage() -- its Button click round-trips
//                        over its own WebSocket connection and patches
//                        back out to every tab with /counter open, but
//                        never GET /'s own connections (see
//                        renderPageAll()'s isolation).
//   GET  /download/:name streams a previously-uploaded file back via
//                        streamFileDownload() -- chunked, backpressure-
//                        aware.
//   PURGE /files          a genuinely nonstandard verb (Varnish/Fastly use
//                        exactly this one for cache invalidation) --
//                        reads a query parameter, deletes every uploaded
//                        file, returns a small confirmation fragment.
//                        Triggered from the reactive page's own "Purge
//                        all files" button via a raw `onclick` fetch()
//                        (see below for why).
//
// Like every widget example: runHttpRoutesDsl()/runHttpRoutesExplicit()
// build and serve the same app two ways, picked by main() via
// `--style=dsl|explicit` (default: dsl) through support/ExampleCli.h.
//
// Upload a file, click "Download" to stream it back (a large file proves
// this isn't buffering the whole thing in memory), open /status in a
// second tab, open /counter in a third and click its button (open
// /counter in two tabs to see both update together, and confirm neither
// GET / nor GET /status moves), and click "Purge all files" to see PURGE
// clear the list live.
#include "lumina/config/ConfigLoader.hpp"
#include "lumina/core/Builder.h"
#include "lumina/core/State.h"
#include "lumina/layouts/Card.h"
#include "lumina/layouts/Column.h"
#include "lumina/net/Server.hpp"
#include "lumina/widgets/Button.h"
#include "lumina/widgets/FileUpload.h"
#include "lumina/widgets/Label.h"
#include "lumina/widgets/Link.h"

#include "support/ExampleCli.h"

#include <cstdint>
#include <filesystem>
#include <string>
#include <utility>
#include <vector>

using lumina::layouts::Card;
using lumina::layouts::CardProps;
using lumina::layouts::Column;
using lumina::layouts::ColumnProps;
using lumina::widgets::Button;
using lumina::widgets::FileUpload;
using lumina::widgets::Label;
using lumina::widgets::Link;

namespace {
    constexpr std::string_view kUploadDir = "http_routes_uploads";

    struct UploadedFile {
        std::string name;
        std::uintmax_t size;

        // State<T>::set() compares old vs. new via operator== to skip a
        // redundant re-render when nothing actually changed (see
        // State.h's own doc comment) -- needed here since this struct is
        // used inside a State<std::vector<UploadedFile>>.
        bool operator==(const UploadedFile&) const = default;
    };

    // `rawFilename` is untrusted, caller-supplied data (a download
    // request's `:name` path parameter here) -- keeping only the final
    // path component stops "../../etc/passwd" from reading outside
    // kUploadDir.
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

    std::vector<UploadedFile> listUploadedFiles() {
        std::vector<UploadedFile> files;
        if (!std::filesystem::exists(kUploadDir)) return files;
        for (const auto& entry : std::filesystem::directory_iterator(kUploadDir)) {
            if (!entry.is_regular_file()) continue;
            files.push_back(UploadedFile{entry.path().filename().string(), entry.file_size()});
        }
        return files;
    }

    // SuppressAutoRegister makes this safe to call from anywhere,
    // including nested inside another still-open DSL scope (see
    // server_stats_example.cpp's buildStatsCard() for the same pattern).
    lumina::core::VNode buildFileListCard(const std::vector<UploadedFile>& files) {
        lumina::core::SuppressAutoRegister noAuto;
        Card filesCard(CardProps{.id = "files-card"}, [&] {
            Label("files-title", std::format("{} file(s) uploaded", files.size()));
            for (std::size_t i = 0; i < files.size(); ++i) {
                const auto& file = files[i];
                Label(
                    "file-" + std::to_string(i) + "-label",
                    std::format("{} ({} bytes)", file.name, file.size));
                Link(
                    "file-" + std::to_string(i) + "-download", "Download",
                    "/download/" + file.name);
            }
            // A genuinely custom HTTP method ("PURGE"), not a Lumina click
            // event -- the data-lumina-event wire protocol has no notion
            // of HTTP methods, so this button carries a raw `onclick`
            // attribute (the same `.attributes()` escape hatch every
            // widget exposes) that issues one directly via fetch(), then
            // reloads. `?confirm=yes` is read back by the PURGE handler
            // itself (see onCustomMethod() below).
            Button("purge-button", "Purge all files")
                .attributes()
                .set("onclick",
                     "fetch('/files?confirm=yes',{method:'PURGE'}).then(()=>location.reload())");
        });
        return filesCard.build();
    }

    // GET /counter -- a genuinely reactive page (see
    // Server::registerPage()), not a one-shot renderPage() response like
    // GET /status. Called both by registerPage() (once, for the initial
    // HTML) and by renderPageOn() (on every counterValue mutation) -- the
    // same split GET /'s own buildUi()/renderOn() pair uses, generalized
    // to a second page. No separate wiring step for interactivity beyond
    // building the tree the ordinary way.
    lumina::core::VNode buildCounterPage(lumina::core::State<int>& counterValue) {
        return Card(CardProps{.id = "counter-card"}, [&] {
                   Label("counter-title", "A second, genuinely reactive page");
                   Label("counter-value", std::format("Clicked {} time(s)", counterValue.get()));
                   Button("counter-button", "Click me").onClick([&counterValue](const std::string&) {
                       counterValue.update([](int value) { return value + 1; });
                   });
               })
            .build();
    }

    // GET /status -- built from the same widget API the reactive UI
    // uses, but served as one plain HTML response outside the WebSocket
    // pipeline: computes a tree and hands it to renderPage(), never
    // touching a raw HTML tag itself.
    template <bool SSL>
    void handleStatusRoute(lumina::net::Server<SSL>& server, uWS::HttpResponse<SSL>* res, uWS::HttpRequest*) {
        const auto files = listUploadedFiles();
        std::uintmax_t totalBytes = 0;
        for (const auto& file : files) totalBytes += file.size;

        Card statusCard(CardProps{.id = "status-card"}, [&] {
            Label("status-title", "HTTP Routes Example -- Server Status");
            Label("status-files", std::format("{} file(s) on disk", files.size()));
            Label("status-bytes", std::format("{} total bytes", totalBytes));
        });

        server.renderPage(res, statusCard.build(), "Server Status");
    }

    // GET /download/:name -- streams a previously-uploaded file back via
    // streamFileDownload(). `server` is captured by reference; this
    // handler is registered once, before run(), and lives as long as
    // `server` does.
    template <bool SSL>
    void handleDownloadRoute(lumina::net::Server<SSL>& server, uWS::HttpResponse<SSL>* res, uWS::HttpRequest* req) {
        const std::string safeName = sanitizeFilename(std::string(req->getParameter("name")));
        server.streamFileDownload(res, std::filesystem::path(kUploadDir) / safeName);
    }

    // PURGE /files -- a genuinely nonstandard HTTP verb. Reads
    // `req->getQuery("confirm")` as a safety gate against a bare
    // `fetch('/files',{method:'PURGE'})` typo deleting everything with no
    // confirmation. `filesState.set()` runs on the same event-loop thread
    // as every other handler, so it triggers the reactive page's own
    // re-render for any tab watching live, even though this request
    // arrived over a separate HTTP connection.
    template <bool SSL>
    void handlePurgeRoute(
        lumina::net::Server<SSL>&, lumina::core::State<std::vector<UploadedFile>>& filesState,
        uWS::HttpResponse<SSL>* res, uWS::HttpRequest* req) {
        if (req->getQuery("confirm") != "yes") {
            res->writeStatus("400 Bad Request")->end("pass ?confirm=yes to actually purge");
            return;
        }
        std::error_code ec;
        if (std::filesystem::exists(kUploadDir)) {
            for (const auto& entry : std::filesystem::directory_iterator(kUploadDir)) {
                std::filesystem::remove(entry.path(), ec);
            }
        }
        filesState.set({});
        res->writeHeader("Content-Type", "text/plain; charset=utf-8");
        res->end("purged");
    }

    int runHttpRoutesDsl(int argc, char** argv) {
        auto config = lumina::config::ConfigLoader::load(argc, argv);

        lumina::core::State<std::vector<UploadedFile>> filesState(listUploadedFiles());
        lumina::core::State<int> counterValue(0);

        auto buildUi = [&] {
            // Built before the Column below opens its own builder scope
            // -- see buildFileListCard()'s own doc comment for why.
            lumina::core::VNode filesCard = buildFileListCard(filesState.get());

            return Column(ColumnProps{.id = "app-root", .gap = 16}, [&] {
                Label("upload-label", "Pick a file to upload:");
                FileUpload("main-upload", "");
                Link("status-link", "Open /status in a new tab", "/status")
                    .attributes()
                    .set("target", "_blank");
                Link("counter-link", "Open /counter in a new tab", "/counter")
                    .attributes()
                    .set("target", "_blank");
                lumina::core::registerWithCurrentParent(std::move(filesCard));
            }).build();
        };
        auto buildCounter = [&] { return buildCounterPage(counterValue); };

        lumina::net::Server<false> server(std::move(config), buildUi().getOutput());
        server.renderOn(buildUi, filesState);
        server.registerPage("counter", "/counter", buildCounter);
        server.renderPageOn("counter", buildCounter, counterValue);

        server.onUpload(
            "main-upload", kUploadDir,
            [&filesState](const std::string&, std::uintmax_t) { filesState.set(listUploadedFiles()); });

        server.onGet(
            "/status", [&server](uWS::HttpResponse<false>* res, uWS::HttpRequest* req) {
                handleStatusRoute(server, res, req);
            });
        server.onGet(
            "/download/:name", [&server](uWS::HttpResponse<false>* res, uWS::HttpRequest* req) {
                handleDownloadRoute(server, res, req);
            });
        server.onCustomMethod(
            "PURGE", "/files", [&server, &filesState](uWS::HttpResponse<false>* res, uWS::HttpRequest* req) {
                handlePurgeRoute(server, filesState, res, req);
            });

        server.runWithSignalHandling();
        return 0;
    }

    // Explicit version: the exact same app, built the traditional way.
    // Produces an identical VNode tree and identical wire behavior;
    // compare against runHttpRoutesDsl() line for line.
    int runHttpRoutesExplicit(int argc, char** argv) {
        auto config = lumina::config::ConfigLoader::load(argc, argv);

        lumina::core::State<std::vector<UploadedFile>> filesState(listUploadedFiles());
        lumina::core::State<int> counterValue(0);

        auto buildUi = [&] {
            Label uploadLabel("upload-label", "Pick a file to upload:");
            FileUpload upload("main-upload", "");
            Link statusLink("status-link", "Open /status in a new tab", "/status");
            statusLink.attributes().set("target", "_blank");
            Link counterLink("counter-link", "Open /counter in a new tab", "/counter");
            counterLink.attributes().set("target", "_blank");

            Column root("app-root");
            root.style().gap = 16;
            root.addChild(uploadLabel.build());
            root.addChild(upload.build());
            root.addChild(statusLink.build());
            root.addChild(counterLink.build());
            root.addChild(buildFileListCard(filesState.get()));
            return root.build();
        };
        auto buildCounter = [&] { return buildCounterPage(counterValue); };

        lumina::net::Server<false> server(std::move(config), buildUi().getOutput());
        server.renderOn(buildUi, filesState);
        server.registerPage("counter", "/counter", buildCounter);
        server.renderPageOn("counter", buildCounter, counterValue);

        server.onUpload(
            "main-upload", kUploadDir,
            [&filesState](const std::string&, std::uintmax_t) { filesState.set(listUploadedFiles()); });

        server.onGet(
            "/status", [&server](uWS::HttpResponse<false>* res, uWS::HttpRequest* req) {
                handleStatusRoute(server, res, req);
            });
        server.onGet(
            "/download/:name", [&server](uWS::HttpResponse<false>* res, uWS::HttpRequest* req) {
                handleDownloadRoute(server, res, req);
            });
        server.onCustomMethod(
            "PURGE", "/files", [&server, &filesState](uWS::HttpResponse<false>* res, uWS::HttpRequest* req) {
                handlePurgeRoute(server, filesState, res, req);
            });

        server.runWithSignalHandling();
        return 0;
    }
} // namespace

int main(int argc, char** argv) {
    return lumina::examples::runWithStyleFlag(argc, argv, runHttpRoutesDsl, runHttpRoutesExplicit);
}
