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
    // A native file picker plus a client-driven upload progress bar --
    // the first (and, at time of writing, only) widget in this catalog
    // built on the raw-body HTTP upload primitive (see
    // `Server::onUpload()`'s and `www/index.html`'s own doc comments on
    // `data-lumina-upload`) rather than the WebSocket patch pipeline
    // every other widget reports through.
    //
    // Purely a display widget -- like Badge/Spinner/ProgressBar, it
    // reports no events of its own via EventRouter/.on(). Selecting a
    // file immediately POSTs its raw bytes to `POST /upload/:id`
    // client-side (see www/index.html's own handleFileUploadChange);
    // there is no server round trip to *start* an upload the way a
    // click or a drag needs one. What this class's own constructor/
    // setStatusText() take is the *result* of an upload -- caller-owned,
    // same "caller tracks exactly what it needs" stance every other
    // widget's own state takes -- wired via `Server::onUpload(id,
    // handler)`, not any method on this class, since receiving the
    // actual file bytes needs Server-level HTTP machinery a widget has
    // no access to (the same "wired the older way, directly against
    // Server" precedent ListView's own scroll reporting and Chip's
    // shared remove-target already established for wiring that can't
    // live at a widget's own construction site).
    //
    // The progress fill (`id + "-progress-fill"`) is the one element in
    // this entire catalog a re-render never touches: build() always
    // emits it at width:0%, and the browser mutates its `style.width`
    // directly while a real upload is in flight, entirely outside the
    // diff/patch pipeline -- see www/index.html's own doc comment on
    // why that's a deliberate, narrow exception rather than a gap.
    class FileUpload {
        public:
            explicit FileUpload(std::string id, std::string statusText = "No file selected");

            // See Chart::~Chart()'s doc comment -- same builder-DSL
            // auto-attach mechanism.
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
