load("@rules_cc//cc:defs.bzl", "cc_library", "cc_test")
load("//bzl:copts.bzl", "HASTUR_COPTS")

cc_library(
    name = "fragment",
    srcs = ["fragment.cpp"],
    hdrs = ["fragment.h"],
    copts = HASTUR_COPTS,
    visibility = ["//visibility:public"],
    deps = [
        "//dom",
        "//layout",
        "//uri",
        "//url:percent_encode",
    ],
)

cc_test(
    name = "fragment_test",
    size = "small",
    srcs = ["fragment_test.cpp"],
    copts = HASTUR_COPTS,
    deps = [
        ":fragment",
        "//dom",
        "//etest",
        "//layout",
        "//style",
        "//uri",
    ],
)

alias(
    name = "browser",
    actual = "//browser/gui",
    tags = ["no-cross"],
    visibility = ["//visibility:public"],
)

alias(
    name = "tui",
    actual = "//browser/tui",
    visibility = ["//visibility:public"],
)
