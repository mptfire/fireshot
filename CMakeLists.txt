cmake_minimum_required(VERSION 3.22)

project(fireshot VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(
        -Wall -Wextra -Wpedantic
        -Wformat=2 -Wformat-security
        -fstack-protector-strong
        -fstack-clash-protection
    )
    add_compile_definitions($<$<NOT:$<CONFIG:Debug>>:_FORTIFY_SOURCE=2>)
    add_link_options(-Wl,-z,relro,-z,now)
endif()

find_package(Qt6 6.2 REQUIRED COMPONENTS Widgets DBus)

option(FIRESHOT_BUILD_TESTS "Build the unit tests" ON)

add_subdirectory(src)

if(FIRESHOT_BUILD_TESTS)
    find_package(Qt6 6.2 REQUIRED COMPONENTS Test)
    enable_testing()
    add_subdirectory(tests)
endif()

include(GNUInstallDirs)
install(FILES data/org.fireshot.Fireshot.desktop
        DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
install(FILES data/fireshot.1
        DESTINATION ${CMAKE_INSTALL_MANDIR}/man1)
install(FILES data/org.fireshot.Fireshot.metainfo.xml
        DESTINATION ${CMAKE_INSTALL_DATADIR}/metainfo)
# The menu launcher may not search the install prefix's bin directory in its
# PATH (a user-local install does not), so the desktop entry must point at
# the installed binary by absolute path. Resolved at install time, so
# `cmake --install ... --prefix ...` stays correct.
install(CODE "
    set(_desktop_file \"\$ENV{DESTDIR}\${CMAKE_INSTALL_PREFIX}/${CMAKE_INSTALL_DATADIR}/applications/org.fireshot.Fireshot.desktop\")
    file(READ \"\${_desktop_file}\" _desktop_content)
    string(REPLACE \"Exec=fireshot\" \"Exec=\${CMAKE_INSTALL_PREFIX}/bin/fireshot\" _desktop_content \"\${_desktop_content}\")
    string(REPLACE \"TryExec=fireshot\" \"TryExec=\${CMAKE_INSTALL_PREFIX}/bin/fireshot\" _desktop_content \"\${_desktop_content}\")
    file(WRITE \"\${_desktop_file}\" \"\${_desktop_content}\")
")
foreach(_size 16x16 24x24 32x32 48x48 64x64 128x128 256x256)
    install(FILES assets/icons/hicolor/${_size}/apps/org.fireshot.Fireshot.png
            DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/${_size}/apps)
endforeach()
