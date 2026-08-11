#pragma once

#include <cstdint>
#include <filesystem>
#include <fstream>
#include <utility>

namespace lumina::net::detail {

/// Backing state for one in-progress streamed upload -- see
/// Server::onUpload()'s doc comment for the full reasoning (each
/// request-body chunk is written straight to disk, never buffered in
/// memory). Always held by a `std::shared_ptr` so it survives as long as
/// the onData/onAborted callbacks referencing it need it to.
struct UploadFileWriter {
    std::filesystem::path path;
    std::ofstream file;
    std::uint64_t bytesWritten = 0;
    // Set once (by an over-cap rejection or a client abort) so every
    // subsequent onData call for this upload becomes a no-op -- uWS keeps
    // delivering body bytes even after the response has ended, and
    // without this guard they'd get written to a file already deleted.
    bool failed = false;

    explicit UploadFileWriter(std::filesystem::path destinationPath)
        : path(std::move(destinationPath)), file(path, std::ios::binary) {}

    /// Closes the file handle and deletes whatever was written so far --
    /// used for both "exceeded maxUploadBytes" and "client aborted
    /// mid-upload", so a partial file never sits on disk looking
    /// complete.
    void discardPartialFile() {
        failed = true;
        if (file.is_open()) file.close();
        std::error_code ec;
        std::filesystem::remove(path, ec);
    }
};

} // namespace lumina::net::detail
