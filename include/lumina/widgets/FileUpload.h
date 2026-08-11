//
// Created by syed tanveer hussain on 10/08/2026.
//

#ifndef PROJECT_FILEUPLOAD_H
#define PROJECT_FILEUPLOAD_H
#include <string>

#include "lumina/core/VNode.h"
#include "lumina/style/Attributes.h"
#include "lumina/style/Style.h"

namespace lumina::widgets {
    // A file picker with a client-driven upload progress bar. Unlike
    // other widgets, it's built on the raw-body HTTP upload primitive
    // (see `Server::onUpload()`) rather than the WebSocket patch pipeline.
    //
    // Purely a display widget -- it reports no events. Selecting a file
    // POSTs its bytes directly to `POST /upload/:id` client-side (see
    // www/index.html's handleFileUploadChange); there's no server round
    // trip to start an upload. The constructor and setStatusText() take
    // the *result* of an upload, wired via `Server::onUpload(id,
    // handler)`, since receiving the file bytes needs Server-level HTTP
    // machinery a widget doesn't have.
    //
    // The progress fill (`id + "-progress-fill"`) is never touched by a
    // re-render: build() always emits it at width:0%, and the browser
    // mutates its `style.width` directly during an upload, outside the
    // diff/patch pipeline.
    class FileUpload {
        public:
            explicit FileUpload(std::string id, std::string statusText = "No file selected");

            // Same builder-DSL auto-attach mechanism as Chart::~Chart().
            ~FileUpload();

            FileUpload& setStatusText(std::string text) { statusText = std::move(text); return *this; }

            lumina::style::Style& style() { return visualStyle; }
            const lumina::style::Style& style() const { return visualStyle; }

            // Extra HTML attributes beyond Style -- see Button::attributes()
            // for the full explanation. Applied to the file input itself.
            lumina::style::Attributes& attributes() { return customAttributes; }
            const lumina::style::Attributes& attributes() const { return customAttributes; }

            lumina::core::VNode build() const;

        private:
            std::string id;
            std::string statusText;
            lumina::style::Style visualStyle;
            lumina::style::Attributes customAttributes;
    };
} // widgets
// lumina

#endif //PROJECT_FILEUPLOAD_H
