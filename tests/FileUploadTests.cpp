#include "lumina/widgets/FileUpload.h"

#include <catch2/catch_test_macros.hpp>

using lumina::widgets::FileUpload;

TEST_CASE("FileUpload: build() carries its own id and a native file input", "[widgets][fileupload]") {
    FileUpload upload("avatar-upload");
    auto node = upload.build();
    CHECK(node.getId() == "avatar-upload");
    const std::string& html = node.getOutput();
    CHECK(html.find("id=\"avatar-upload\"") != std::string::npos);
    CHECK(html.find("type=\"file\"") != std::string::npos);
    CHECK(html.find("data-lumina-upload=\"1\"") != std::string::npos);
    CHECK(html.find("data-lumina-target=\"avatar-upload\"") != std::string::npos);
}

TEST_CASE("FileUpload: the progress fill starts at width:0%, always", "[widgets][fileupload]") {
    FileUpload upload("avatar-upload");
    const std::string html = upload.build().getOutput();
    CHECK(html.find("id=\"avatar-upload-progress-fill\"") != std::string::npos);
    CHECK(html.find("width:0%") != std::string::npos);
}

TEST_CASE("FileUpload: defaults to \"No file selected\" and reflects setStatusText()", "[widgets][fileupload]") {
    FileUpload upload("avatar-upload");
    CHECK(upload.build().getOutput().find(">No file selected<") != std::string::npos);

    upload.setStatusText("Uploaded: cat.png (42 KB)");
    CHECK(upload.build().getOutput().find(">Uploaded: cat.png (42 KB)<") != std::string::npos);
}

TEST_CASE("FileUpload: status text is HTML-escaped", "[widgets][fileupload]") {
    FileUpload upload("avatar-upload", "<script>alert(1)</script>");
    const std::string html = upload.build().getOutput();
    CHECK(html.find("<script>alert") == std::string::npos);
    CHECK(html.find("&lt;script&gt;") != std::string::npos);
}

TEST_CASE("FileUpload: reports no events of its own", "[widgets][fileupload]") {
    // No .on()/.onX() at all -- see this class's own top comment for why
    // wiring an actual upload's bytes happens via Server::onUpload(),
    // not through this widget. Nothing to assert beyond "this compiles
    // without an EventRouter" -- there is no handler-registration API to
    // exercise here at all.
    FileUpload upload("avatar-upload");
    (void)upload.build();
}
