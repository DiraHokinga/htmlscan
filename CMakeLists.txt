cmake_minimum_required(VERSION 3.20)
file(STRINGS VERSION APP_VERSION LIMIT_COUNT 1)
project(htmlscan VERSION ${APP_VERSION} LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
add_compile_options(-Wall -Wextra -Wpedantic)

find_package(LibXml2 REQUIRED)
find_package(PkgConfig REQUIRED)
pkg_check_modules(MHD REQUIRED IMPORTED_TARGET libmicrohttpd)

add_library(htmlcore STATIC src/core.c)
target_include_directories(htmlcore PUBLIC src ${LIBXML2_INCLUDE_DIR})
target_link_libraries(htmlcore PUBLIC LibXml2::LibXml2)

add_executable(htmlscan src/main.c src/http.c)
target_compile_definitions(htmlscan PRIVATE APP_VERSION="${PROJECT_VERSION}")
target_link_libraries(htmlscan PRIVATE htmlcore PkgConfig::MHD)

install(TARGETS htmlscan RUNTIME DESTINATION bin)
install(FILES packaging/htmlscan.conf DESTINATION /etc/htmlscan)

include(CTest)
if(BUILD_TESTING)
    add_executable(test_core tests/test_core.c)
    target_link_libraries(test_core PRIVATE htmlcore)
    add_test(NAME core COMMAND test_core)

    add_test(NAME cli_version COMMAND htmlscan --version)
    set_tests_properties(cli_version PROPERTIES
        PASS_REGULAR_EXPRESSION "${PROJECT_VERSION}")

    add_test(NAME cli_headings COMMAND htmlscan headings ${CMAKE_CURRENT_SOURCE_DIR}/tests/data/sample.html)
    set_tests_properties(cli_headings PROPERTIES
        PASS_REGULAR_EXPRESSION "\\[H1\\] Main Heading")

    add_test(NAME cli_bad_args COMMAND htmlscan --no-such-option)
    set_tests_properties(cli_bad_args PROPERTIES WILL_FAIL TRUE)

    add_test(NAME http_api COMMAND ${CMAKE_CURRENT_SOURCE_DIR}/tests/test_http.sh $<TARGET_FILE:htmlscan>)
endif()
