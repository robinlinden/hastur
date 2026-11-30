load("@rules_cc//cc:defs.bzl", "cc_library", "cc_test")
load("@rules_fuzzing//fuzzing:cc_defs.bzl", "cc_fuzz_test")
load("//bzl:copts.bzl", "HASTUR_COPTS", "HASTUR_FUZZ_PLATFORMS")

# TODO(robinlinden): icu breaks w/ Clang 19 + asan/ubsan, so asan is disabled here for now.
# external/icu+/_objs/common/udata.o:udata.cpp:function openCommonData(char const*, int, UErrorCode*):(.text._ZL14openCommonDataPKciP10UErrorCode+0x4a0): error: undefined reference to 'icudt78_dat'

cc_library(
    name = "rtti_hack",
    srcs = ["rtti_hack.cpp"],
    hdrs = ["rtti_hack.h"],
    copts = HASTUR_COPTS + select({
        "@platforms//os:windows": ["/GR"],
        "//conditions:default": ["-frtti"],
    }),
    tags = ["no-asan"],
    deps = ["@icu//:common"],
)

cc_library(
    name = "percent_encode",
    hdrs = ["percent_encode.h"],
    copts = HASTUR_COPTS,
    visibility = ["//visibility:public"],
    deps = ["//util:string"],
)

cc_test(
    name = "percent_encode_test",
    size = "small",
    srcs = ["percent_encode_test.cpp"],
    copts = HASTUR_COPTS,
    deps = [
        ":percent_encode",
        "//etest",
    ],
)

cc_library(
    name = "ip_serialization",
    hdrs = ["ip_serialization.h"],
    copts = HASTUR_COPTS,
    visibility = ["//visibility:public"],
)

cc_test(
    name = "ip_serialization_test",
    size = "small",
    srcs = ["ip_serialization_test.cpp"],
    copts = HASTUR_COPTS,
    deps = [
        ":ip_serialization",
        "//etest",
    ],
)

cc_library(
    name = "url",
    srcs = [
        "url.cpp",
    ],
    hdrs = ["url.h"],
    copts = HASTUR_COPTS,
    implementation_deps = [
        ":ip_serialization",
        ":percent_encode",
        ":rtti_hack",
        "//unicode:util",
        "//util:string",
        "//util:uuid",
        "@icu//:common",
        "@icu//:icudata",
    ],
    tags = [
        "no-asan",
        "no-cross",
    ],
    visibility = ["//visibility:public"],
)

cc_test(
    name = "url_test",
    size = "small",
    srcs = ["url_test.cpp"],
    copts = HASTUR_COPTS,
    tags = [
        "no-asan",
        "no-cross",
    ],
    deps = [
        ":url",
        "//etest",
        "@icu//:common",
    ],
)

cc_test(
    name = "wpt_test",
    size = "small",
    srcs = ["wpt_test.cpp"],
    args = ["$(rootpath @wpt_urltestdata//file)"],
    copts = HASTUR_COPTS,
    data = ["@wpt_urltestdata//file"],
    tags = [
        "no-asan",
        "no-cross",
    ],
    deps = [
        ":url",
        "//etest",
        "//json",
        "@icu//:common",
    ],
)

cc_fuzz_test(
    name = "url_fuzz_test",
    size = "small",
    testonly = True,
    srcs = ["url_fuzz_test.cpp"],
    copts = HASTUR_COPTS,
    corpus = glob(["url_fuzz_test_corpus/**"]),
    tags = [
        "no-asan",
        "no-cross",
        # cc_fuzz_test doesn't get along w/ --run_under.
        "no-valgrind",
    ],
    target_compatible_with = HASTUR_FUZZ_PLATFORMS,
    deps = [":url"],
)
