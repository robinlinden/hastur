// SPDX-FileCopyrightText: 2026 Zixu-Toby-He
//
// SPDX-License-Identifier: BSD-2-Clause

#include "browser/fragment.h"

#include "dom/dom.h"
#include "etest/etest2.h"
#include "layout/layout_box.h"
#include "style/styled_node.h"
#include "uri/uri.h"

#include <cstddef>
#include <deque>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace {

struct TestElement {
    std::string id;
    int y{};
    bool has_layout_box{true};
};

// Builds a document of sibling divs with IDs and a layout tree where each div
// is a box at the given y offset. Runs fn with the live document and layout.
template<typename Fn>
void with_test_page(std::vector<TestElement> const &elements, int page_height, int viewport_height, Fn &&fn) {
    dom::Document dom;
    dom::Element body{.name{"body"}};
    for (auto const &element : elements) {
        body.children.push_back(dom::Element{.name{"div"}, .attributes{{"id", element.id}}});
    }

    dom.html_node = dom::Element{.name{"html"}, .children{std::move(body)}};
    auto const &body_element = std::get<dom::Element>(dom.html().children.at(0));

    std::deque<style::StyledNode> style_nodes;
    style_nodes.push_back(style::StyledNode{.node = dom.html_node});
    style_nodes.push_back(style::StyledNode{.node = dom.html().children.at(0)});

    layout::LayoutBox body_box{.node = &style_nodes.at(1), .dimensions{.content{0, 0, 100, page_height}}};
    for (std::size_t i = 0; i < elements.size(); ++i) {
        if (!elements[i].has_layout_box) {
            continue;
        }

        style_nodes.push_back(style::StyledNode{.node = body_element.children.at(i)});
        body_box.children.push_back(
                layout::LayoutBox{.node = &style_nodes.back(), .dimensions{.content{0, elements[i].y, 100, 20}}});
    }

    layout::LayoutBox root_box{
            .node = &style_nodes.at(0),
            .dimensions{.content{0, 0, 100, page_height}},
            .children{std::move(body_box)},
    };

    fn(dom, root_box, viewport_height);
}

// Resolves href against the current page, just like following a link does.
std::optional<browser::FragmentNavigation> click_link(uri::Uri const &current,
        std::string_view href,
        dom::Document const &dom,
        layout::LayoutBox const &layout,
        int viewport_height) {
    auto target = uri::Uri::parse(std::string{href}, current);
    if (!target) {
        return std::nullopt;
    }

    return browser::navigate_fragment(current, *target, dom, &layout, viewport_height);
}

} // namespace

int main() {
    etest::Suite s{"browser::fragment"};

    s.add_test("clicking a fragment link scrolls to the matching element", [](etest::IActions &a) {
        with_test_page({{"first", 40}, {"second", 120}},
                300,
                100,
                [&a](dom::Document const &dom, layout::LayoutBox const &layout, int viewport_height) {
                    auto const current = uri::Uri::parse("https://example.com/page").value();
                    auto navigation = click_link(current, "#second", dom, layout, viewport_height);
                    a.require(navigation.has_value());
                    a.expect_eq(navigation->scroll_offset, 120);
                });
    });

    s.add_test("clicking a fragment link without a matching element updates the url but doesn't scroll",
            [](etest::IActions &a) {
                with_test_page({{"first", 40}, {"second", 120}},
                        300,
                        100,
                        [&a](dom::Document const &dom, layout::LayoutBox const &layout, int viewport_height) {
                            auto const current = uri::Uri::parse("https://example.com/page").value();
                            auto navigation = click_link(current, "#missing", dom, layout, viewport_height);
                            a.require(navigation.has_value());
                            a.expect(!navigation->scroll_offset.has_value());
                        });
            });

    s.add_test("clicking a fragment link to the same document using an absolute url scrolls", [](etest::IActions &a) {
        with_test_page({{"first", 40}},
                300,
                100,
                [&a](dom::Document const &dom, layout::LayoutBox const &layout, int viewport_height) {
                    auto const current = uri::Uri::parse("https://example.com/page").value();
                    auto navigation =
                            click_link(current, "https://example.com/page#first", dom, layout, viewport_height);
                    a.require(navigation.has_value());
                    a.expect_eq(navigation->scroll_offset, 40);
                });
    });

    s.add_test("clicking a fragment link while already on a fragment scrolls", [](etest::IActions &a) {
        with_test_page({{"first", 40}, {"second", 120}},
                300,
                100,
                [&a](dom::Document const &dom, layout::LayoutBox const &layout, int viewport_height) {
                    auto const current = uri::Uri::parse("https://example.com/page?x=1#first").value();

                    auto navigation = click_link(current, "#second", dom, layout, viewport_height);
                    a.require(navigation.has_value());
                    a.expect_eq(navigation->scroll_offset, 120);

                    auto top = click_link(current, "#", dom, layout, viewport_height);
                    a.require(top.has_value());
                    a.expect_eq(top->scroll_offset, 0);
                });
    });

    s.add_test("links to other documents, or with another query, are not fragment navigations", [](etest::IActions &a) {
        with_test_page({{"first", 40}},
                300,
                100,
                [&a](dom::Document const &dom, layout::LayoutBox const &layout, int viewport_height) {
                    auto const current = uri::Uri::parse("https://example.com/page").value();

                    a.expect(!click_link(current, "other#first", dom, layout, viewport_height).has_value());
                    a.expect(!click_link(current, "?x=1#first", dom, layout, viewport_height).has_value());
                    a.expect(!click_link(current, "https://other.example/page#first", dom, layout, viewport_height)
                                    .has_value());
                    a.expect(
                            !click_link(current, "https://example.com/page", dom, layout, viewport_height).has_value());
                });
    });

    s.add_test("empty fragments scroll to the top of the document", [](etest::IActions &a) {
        with_test_page({{"first", 40}},
                300,
                100,
                [&a](dom::Document const &dom, layout::LayoutBox const &layout, int viewport_height) {
                    auto const current = uri::Uri::parse("https://example.com/page").value();
                    auto navigation = click_link(current, "#", dom, layout, viewport_height);
                    a.require(navigation.has_value());
                    a.expect_eq(navigation->scroll_offset, 0);
                });
    });

    s.add_test("fragment ids are percent-decoded before matching", [](etest::IActions &a) {
        with_test_page({{"café", 150}, {"a b+c", 170}, {"a&b=c", 190}, {"#hash", 210}, {"100%", 230}, {"100%25", 250}},
                500,
                100,
                [&a](dom::Document const &dom, layout::LayoutBox const &layout, int viewport_height) {
                    auto const current = uri::Uri::parse("https://example.com/page").value();
                    auto expect_offset = [&a, &current, &dom, &layout, viewport_height](
                                                 std::string_view href, std::optional<int> expected) {
                        auto navigation = click_link(current, href, dom, layout, viewport_height);
                        a.require(navigation.has_value());
                        a.expect_eq(navigation->scroll_offset, expected);
                    };

                    expect_offset("#caf%C3%A9", 150);
                    expect_offset("#café", 150);
                    expect_offset("#a%20b+c", 170);
                    expect_offset("#a&b=c", 190);
                    expect_offset("#%23hash", 210);
                    expect_offset("#100%25", 230);
                    expect_offset("#100%", 230);
                    expect_offset("#100%2525", 250);
                    expect_offset("#missing%20id", std::nullopt);
                    expect_offset("#%FF", std::nullopt);
                });
    });

    s.add_test("fragment targets without a layout box don't scroll", [](etest::IActions &a) {
        with_test_page({{"hidden", 40, false}, {"visible", 80}},
                300,
                100,
                [&a](dom::Document const &dom, layout::LayoutBox const &layout, int viewport_height) {
                    auto const current = uri::Uri::parse("https://example.com/page").value();

                    auto hidden = click_link(current, "#hidden", dom, layout, viewport_height);
                    a.require(hidden.has_value());
                    a.expect(!hidden->scroll_offset.has_value());

                    auto visible = click_link(current, "#visible", dom, layout, viewport_height);
                    a.require(visible.has_value());
                    a.expect_eq(visible->scroll_offset, 80);
                });
    });

    s.add_test("fragment scroll offsets are clamped to the page", [](etest::IActions &a) {
        with_test_page({{"bottom", 280}},
                300,
                100,
                [&a](dom::Document const &dom, layout::LayoutBox const &layout, int viewport_height) {
                    auto const current = uri::Uri::parse("https://example.com/page").value();
                    auto navigation = click_link(current, "#bottom", dom, layout, viewport_height);
                    a.require(navigation.has_value());
                    a.expect_eq(navigation->scroll_offset, 200);
                });

        with_test_page({{"top", 40}},
                100,
                200,
                [&a](dom::Document const &dom, layout::LayoutBox const &layout, int viewport_height) {
                    auto const current = uri::Uri::parse("https://example.com/page").value();
                    auto navigation = click_link(current, "#top", dom, layout, viewport_height);
                    a.require(navigation.has_value());
                    a.expect_eq(navigation->scroll_offset, 0);
                });
    });

    s.add_test("navigating to the current url with a fragment scrolls to it", [](etest::IActions &a) {
        with_test_page({{"first", 40}, {"second", 120}},
                300,
                100,
                [&a](dom::Document const &dom, layout::LayoutBox const &layout, int viewport_height) {
                    // This is the same lookup as when a page is loaded with a fragment in its URL.
                    auto const current = uri::Uri::parse("https://example.com/page#second").value();
                    auto navigation = browser::navigate_fragment(current, current, dom, &layout, viewport_height);
                    a.require(navigation.has_value());
                    a.expect_eq(navigation->scroll_offset, 120);
                });
    });

    s.add_test("fragment navigation without a layout doesn't scroll", [](etest::IActions &a) {
        with_test_page({{"first", 40}},
                300,
                100,
                [&a](dom::Document const &dom, layout::LayoutBox const &, int viewport_height) {
                    auto const current = uri::Uri::parse("https://example.com/page").value();
                    auto const target = uri::Uri::parse("#first", current).value();
                    auto navigation = browser::navigate_fragment(current, target, dom, nullptr, viewport_height);
                    a.require(navigation.has_value());
                    a.expect(!navigation->scroll_offset.has_value());

                    auto const top_target = uri::Uri::parse("#", current).value();
                    auto top = browser::navigate_fragment(current, top_target, dom, nullptr, viewport_height);
                    a.require(top.has_value());
                    a.expect_eq(top->scroll_offset, 0);
                });
    });

    return s.run();
}
