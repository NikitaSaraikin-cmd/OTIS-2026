add_executable(ii03020_task_03_tests
    test_models.cpp
    test_pid.cpp
    test_simulation.cpp
)

target_link_libraries(ii03020_task_03_tests PRIVATE
    ii03020_task_03_lib
    GTest::gtest_main
)

include(GoogleTest)
gtest_discover_tests(ii03020_task_03_tests)
