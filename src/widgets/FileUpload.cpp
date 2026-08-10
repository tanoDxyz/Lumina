//
// Created by syed tanveer hussain on 10/08/2026.
//

#include "lumina/widgets/FileUpload.h"

#include "lumina/core/Builder.h"
#include "lumina/widgets/detail/LeafElement.h"

#include <utility>

namespace lumina::widgets {
    FileUpload::FileUpload(std::string id, std::string statusText)
        : id(std::move(id)), statusText(std::move(statusText)) {}

    FileUpload::~FileUpload() {
        lumina::core::registerWithCurrentParent(build());
    }

    lumina::core::VNode FileUpload::build() const {
        const std::string fillId = id + "-progress-fill";

        // Same track/fill shape ProgressBar's own build() uses (see its
        // doc comment) -- width:0% always, on every render; the browser
        // is what moves it while an upload is actually in flight (see
        // this class's own top comment), never a re-render.
        std::string innerHtml =
            "<input type=\"file\" id=\"" + id + "-input\" data-lumina-upload=\"1\" data-lumina-target=\"" + id +
            "\"/>"
            "<div style=\"position:relative;overflow:hidden;height:6px;border-radius:999px;"
            "background-color:var(--lumina-border);\">"
            "<div id=\"" +
            fillId +
            "\" style=\"height:100%;width:0%;background-color:var(--lumina-primary);\"></div>"
            "</div>"
            "<div style=\"font-size:0.85rem;opacity:0.75;\">" +
            lumina::core::escapeHtml(statusText) + "</div>";

        return detail::buildLeafElement(
            id, "div", "lumina-fileupload", "display:flex;flex-direction:column;gap:6px;", visualStyle,
            customAttributes, innerHtml);
    }
} // widgets
// lumina
