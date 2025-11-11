cmake_minimum_required(VERSION 3.14)
project(SkipListTests)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Найти GoogleTest
find_package(GTest REQUIRED)

# Добавить исполняемый файл
add_executable(skip_list_tests
    main.cpp
    test_skip_list.cpp
)

# Подключить заголовки и библиотеки GoogleTest
target_link_libraries(skip_list_tests GTest::gtest GTest::gtest_main)