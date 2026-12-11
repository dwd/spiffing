find_package(GTest REQUIRED)

add_executable(spiffing-unittests
    test_lacv.cc
    test_classification.cc
    test_spif.cc
    test_label.cc
    test_nato.cc
    test_nato_policy.cc
)
target_link_libraries(spiffing-unittests PRIVATE spiffing spiffing-asn GTest::gtest GTest::gtest_main)

include(GoogleTest)
gtest_discover_tests(spiffing-unittests)
