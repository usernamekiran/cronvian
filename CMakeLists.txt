cmake_minimum_required(VERSION 3.20)

project(Daybook
    VERSION 0.1.0
    DESCRIPTION "Cross-platform personal expense tracker"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(PkgConfig REQUIRED)

pkg_check_modules(MARIADB REQUIRED IMPORTED_TARGET libmariadb)

add_executable(daybook
    src/main.cpp
    src/database/database.cpp
    src/database/statement.cpp
    src/database/category_repository.cpp
)

target_link_libraries(daybook
    PRIVATE
        PkgConfig::MARIADB
)

target_compile_options(daybook
    PRIVATE
        -Wall
        -Wextra
        -Wpedantic
)

enable_testing()

add_subdirectory(tests)
