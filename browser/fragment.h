// SPDX-FileCopyrightText: 2026 Zixu-Toby-He
//
// SPDX-License-Identifier: BSD-2-Clause

#ifndef BROWSER_FRAGMENT_H_
#define BROWSER_FRAGMENT_H_

#include "dom/dom.h"
#include "layout/layout_box.h"
#include "uri/uri.h"

#include <optional>

namespace browser {

struct FragmentNavigation {
    // The scroll offset, in layout pixels, needed to bring the target into
    // view. Not set if no rendered element matches the fragment.
    std::optional<int> scroll_offset;
};

// Returns std::nullopt if navigating from `current` to `target` requires
// loading a new document. A same-document fragment navigation returns the
// scroll offset needed to bring its target into view.
//
// https://html.spec.whatwg.org/multipage/browsing-the-web.html#scroll-to-fragid
[[nodiscard]] std::optional<FragmentNavigation> navigate_fragment(uri::Uri const &current,
        uri::Uri const &target,
        dom::Document const &dom,
        layout::LayoutBox const *layout,
        int viewport_height);

} // namespace browser

#endif
