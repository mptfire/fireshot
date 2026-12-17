add_executable(tst_countdown tst_countdown.cpp)
target_link_libraries(tst_countdown PRIVATE fireshot_core Qt6::Test)
add_test(NAME countdown COMMAND tst_countdown)
set_tests_properties(countdown PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

add_executable(tst_capture tst_capture.cpp)
target_link_libraries(tst_capture PRIVATE fireshot_core Qt6::Test)
add_test(NAME capture COMMAND tst_capture)
# The preview window writes its history under XDG_DATA_HOME; keep test runs
# out of the real pictures/history directory.
set_tests_properties(capture PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen;XDG_DATA_HOME=${CMAKE_CURRENT_BINARY_DIR}/test-data")

add_executable(tst_portal tst_portal.cpp)
target_link_libraries(tst_portal PRIVATE fireshot_core Qt6::Test)
add_test(NAME portal COMMAND tst_portal)
set_tests_properties(portal PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
