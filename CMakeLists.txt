cmake_minimum_required(VERSION 3.16)
project(PasswordManager LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Sql)
find_package(Qt6 REQUIRED COMPONENTS Widgets Sql QUIET)

add_executable(PasswordManager
    src/main.cpp
    src/aes.cpp
    src/crypto.cpp
    src/database.cpp
    src/loginwindow.cpp
    src/mainwindow.cpp
    src/aes.h
    src/crypto.h
    src/database.h
    src/passwordgenerator.h
    src/loginwindow.h
    src/mainwindow.h
)

target_include_directories(PasswordManager PRIVATE src)
target_link_libraries(PasswordManager PRIVATE Qt6::Widgets Qt6::Sql)

# Юнит-тест ядра шифрования (векторы NIST FIPS-197)
enable_testing()
add_executable(test_aes tests/test_aes.cpp src/aes.cpp)
target_include_directories(test_aes PRIVATE src)
add_test(NAME aes_nist COMMAND test_aes)
