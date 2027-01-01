cmake_minimum_required(VERSION 3.20)

project(Cronvian
    VERSION 0.1.0
    DESCRIPTION "Cross-platform personal expense tracker"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(PkgConfig REQUIRED)

pkg_check_modules(MARIADB REQUIRED IMPORTED_TARGET libmariadb)

find_package(httplib CONFIG REQUIRED)
find_package(nlohmann_json CONFIG REQUIRED)

add_executable(cronvian
    src/main.cpp
    src/database/database.cpp
    src/database/statement.cpp
    src/database/category_repository.cpp
    src/server/http_server.cpp
)

target_link_libraries(cronvian
    PRIVATE
        PkgConfig::MARIADB
        httplib::httplib
        nlohmann_json::nlohmann_json
)

target_compile_options(cronvian
    PRIVATE
        -Wall
        -Wextra
        -Wpedantic
)

enable_testing()

add_subdirectory(tests)
