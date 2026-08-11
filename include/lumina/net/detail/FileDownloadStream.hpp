#pragma once

#include <uwebsockets/App.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <memory>
#include <string_view>
#include <vector>

namespace lumina::net::detail {

/// Backing state for one in-progress Server::streamFileDownload() call --
/// see that method's doc comment for the full reasoning (chunked,
/// backpressure-aware, synchronous disk reads). Always held by a
/// `std::shared_ptr` so it survives as long as the onWritable/onAborted
/// callbacks referencing it need it to.
template <bool SSL>
struct FileDownloadStream {
    static constexpr std::size_t kChunkSize = 64 * 1024; // 64 KiB

    std::ifstream file;
    std::uintmax_t totalSize;
    std::vector<char> buffer;

    FileDownloadStream(const std::filesystem::path& path, std::uintmax_t size)
        : file(path, std::ios::binary), totalSize(size), buffer(kChunkSize) {}

    /// Reads chunks starting at `res`'s current write offset
    /// (`res->getWriteOffset()`) and sends them in a loop as long as each
    /// flushes with no backpressure, so a fast connection drains in one
    /// burst rather than one event-loop turn per chunk. A loop, not
    /// recursion -- recursing per chunk risked a stack overflow on a
    /// fast, multi-GB transfer. Stops (returning `false`) once the OS
    /// socket buffer is full; the caller resumes via `res->onWritable()`.
    /// @return `true` once the whole file has been sent; `false` if the
    ///         last chunk didn't fully flush and another `onWritable()`
    ///         call is needed.
    bool sendNextChunk(uWS::HttpResponse<SSL>* res) {
        while (true) {
            const auto offset = res->getWriteOffset();
            if (offset >= totalSize) return true; // nothing left -- tryEnd() already finished the response

            file.seekg(static_cast<std::streamoff>(offset));
            const auto toRead = std::min<std::uintmax_t>(buffer.size(), totalSize - offset);
            file.read(buffer.data(), static_cast<std::streamsize>(toRead));
            const std::string_view chunk(buffer.data(), static_cast<std::size_t>(toRead));

            const auto [wroteWithoutBackpressure, responseComplete] = res->tryEnd(chunk, totalSize);
            if (responseComplete) return true;
            if (!wroteWithoutBackpressure) return false; // backpressured -- wait for the next onWritable() call
            // else: this chunk flushed cleanly -- loop for the next one.
        }
    }
};

} // namespace lumina::net::detail
