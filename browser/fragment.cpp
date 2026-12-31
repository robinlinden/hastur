// SPDX-FileCopyrightText: 2026 Zixu-Toby-He
//
// SPDX-License-Identifier: BSD-2-Clause

#include "browser/fragment.h"

#include "url/percent_encode.h"

#include <algorithm>
#include <optional>
#include <string_view>
#include <variant>

namespace browser {
namespace {

bool is_same_document(uri::Uri const &a, uri::Uri const &b) {
    return a.scheme == b.scheme && a.authority == b.authority && a.path == b.path && a.query == b.query;
}

// NOLINTNEXTLINE(misc-no-recursion)
dom::Element const *element_with_id(dom::Element const &element, std::string_view id) {
    if (auto const it = element.attributes.find("id"); it != element.attributes.end() && it->second == id) {
        return &element;
    }

    for (auto const &child : element.children) {
        auto const *child_element = std::get_if<dom::Element>(&child);
        if (child_element == nullptr) {
            continue;
        }

        if (auto const *match = element_with_id(*child_element, id); match != nullptr) {
            return match;
        }
    }

    return nullptr;
}

// NOLINTNEXTLINE(misc-no-recursion)
layout::LayoutBox const *box_for_element(layout::LayoutBox const &box, dom::Element const *element) {
    if (box.node != nullptr) {
        if (auto const *box_element = std::get_if<dom::Element>(&box.node->node);
                box_element != nullptr && box_element == element) {
            return &box;
        }
    }

    for (auto const &child : box.children) {
        if (auto const *match = box_for_element(child, element); match != nullptr) {
            return match;
        }
    }

    return nullptr;
}

std::optional<int> fragment_scroll_offset(
        dom::Document const &dom, layout::LayoutBox const *layout, std::string_view fragment, int viewport_height) {
    // An empty fragment refers to the top of the document.
    if (fragment.empty()) {
        return 0;
    }

    if (layout == nullptr) {
        return std::nullopt;
    }

    // The fragment is percent-decoded before being compared against element IDs.
    auto const id = url::percent_decode(fragment);
    auto const *element = element_with_id(dom.html(), id);
    if (element == nullptr) {
        return std::nullopt;
    }

    auto const *box = box_for_element(*layout, element);
    if (box == nullptr) {
        return std::nullopt;
    }

    // Don't allow scrolling past the end of the document.
    auto const max_scroll_offset = std::max(0, layout->dimensions.margin_box().height - viewport_height);
    return std::clamp(box->dimensions.border_box().y, 0, max_scroll_offset);
}

} // namespace

std::optional<FragmentNavigation> navigate_fragment(uri::Uri const &current,
        uri::Uri const &target,
        dom::Document const &dom,
        layout::LayoutBox const *layout,
        int viewport_height) {
    // A '#' in the URI is what makes this a fragment navigation. Without one,
    // the document has to be loaded again.
    if (!target.uri.contains('#') || !is_same_document(current, target)) {
        return std::nullopt;
    }

    return FragmentNavigation{
            .scroll_offset = fragment_scroll_offset(dom, layout, target.fragment, viewport_height),
    };
}

} // namespace browser
