cmake_minimum_required(VERSION 3.20)
file(STRINGS VERSION APP_VERSION LIMIT_COUNT 1)
project(htmlscan VERSION ${APP_VERSION} LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
add_compile_options(-Wall -Wextra -Wpedantic)

find_package(LibXml2 REQUIRED)

add_library(htmlcore STATIC src/core.c)
target_include_directories(htmlcore PUBLIC src ${LIBXML2_INCLUDE_DIR})
target_link_libraries(htmlcore PUBLIC LibXml2::LibXml2)

add_executable(htmlscan src/main.c)
target_compile_definitions(htmlscan PRIVATE APP_VERSION="${PROJECT_VERSION}")
target_link_libraries(htmlscan PRIVATE htmlcore)

install(TARGETS htmlscan RUNTIME DESTINATION bin)
install(FILES packaging/htmlscan.conf DESTINATION /etc/htmlscan)
