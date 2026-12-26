load("@rules_cc//cc:defs.bzl", "cc_library", "cc_test")
load("//bzl:copts.bzl", "HASTUR_COPTS")

cc_library(
    name = "tui",
    srcs = ["tui.cpp"],
    hdrs = ["tui.h"],
    copts = HASTUR_COPTS,
    visibility = ["//visibility:public"],
    deps = ["//layout"],
    implementation_deps = [
        "//css",
        "//style",
        "@ftxui//:dom",
        "@ftxui//:screen",
    ],
)

cc_test(
    name = "tui_test",
    size = "small",
    srcs = ["tui_test.cpp"],
    copts = HASTUR_COPTS,
    deps = [
        ":tui",
        "//css",
        "//dom",
        "//etest",
        "//layout",
        "//style",
        "//util:string",
    ],
)
