add_executable(database_tests
    database_tests.cpp
    ../src/database/database.cpp
    ../src/database/statement.cpp
)

target_link_libraries(database_tests
    PRIVATE
        PkgConfig::MARIADB
)

target_compile_options(database_tests
    PRIVATE
        -Wall
        -Wextra
        -Wpedantic
)

add_test(
    NAME database_tests
    COMMAND database_tests
)
