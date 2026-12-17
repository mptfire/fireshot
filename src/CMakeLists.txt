# Everything except main(), so the tests can link the same code.
add_library(fireshot_core STATIC
    capturegeometry.cpp
    capturesession.cpp
    cli.cpp
    countdownbadge.cpp
    countdowncontroller.cpp
    countdownpaint.cpp
    capturewindow.cpp
    previewwindow.cpp
    output.cpp
    regionselector.cpp
    screengrabber.cpp
)

target_link_libraries(fireshot_core PUBLIC Qt6::Widgets Qt6::DBus)
# The tests include the library's headers by name.
target_include_directories(fireshot_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_definitions(fireshot_core PUBLIC FIRESHOT_VERSION="${PROJECT_VERSION}")

add_executable(fireshot main.cpp ${PROJECT_SOURCE_DIR}/assets/icons/icons.qrc ${PROJECT_SOURCE_DIR}/assets/icons/ui/ui.qrc)
target_link_libraries(fireshot PRIVATE fireshot_core)

install(TARGETS fireshot RUNTIME DESTINATION bin)
