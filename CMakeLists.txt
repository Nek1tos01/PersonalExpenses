cmake_minimum_required(VERSION 3.10)
project(PersonalExpenses CXX)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(expense_core
    src/Text.cpp
    src/Money.cpp
    src/Date.cpp
    src/Expense.cpp
    src/ExpenseTracker.cpp
    src/Storage.cpp
    src/Report.cpp
)
target_include_directories(expense_core PUBLIC include)

add_executable(personal_expenses
    src/main.cpp
    src/ConsoleUI.cpp
)
target_link_libraries(personal_expenses PRIVATE expense_core)

add_executable(expense_tests
    tests/expense_tracker_test.cpp
    src/ConsoleUI.cpp
)
target_link_libraries(expense_tests PRIVATE expense_core)

if (CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(expense_core PRIVATE -Wall -Wextra -pedantic)
    target_compile_options(personal_expenses PRIVATE -Wall -Wextra -pedantic)
    target_compile_options(expense_tests PRIVATE -Wall -Wextra -pedantic)
endif()

enable_testing()
add_test(NAME expense_tests COMMAND expense_tests)

foreach(scenario save_failure wide_input load_failure missing forecast)
    add_test(NAME console_${scenario} COMMAND ${CMAKE_COMMAND}
        "-DAPP=$<TARGET_FILE:personal_expenses>"
        "-DAREA=${CMAKE_CURRENT_BINARY_DIR}/test-data"
        "-DCASE=${scenario}"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/console_regression.cmake")
endforeach()
