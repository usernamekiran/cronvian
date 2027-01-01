add_executable(category_repository_tests
    category_repository_tests.cpp
    ../src/database/database.cpp
    ../src/database/statement.cpp
    ../src/database/category_repository.cpp
)

target_link_libraries(category_repository_tests
    PRIVATE
        PkgConfig::MARIADB
)

target_compile_options(category_repository_tests
    PRIVATE
        -Wall
        -Wextra
        -Wpedantic
)

add_test(
    NAME category_repository_tests
    COMMAND category_repository_tests
)
