# Сборка и проверка проекта без CMake.
# Скрипт надёжно работает и в путях с кириллицей, где mingw32-make
# не справляется с именами файлов.

$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $MyInvocation.MyCommand.Path
Set-Location $root

New-Item -ItemType Directory -Force build | Out-Null

$flags = @("-std=c++11", "-Wall", "-Wextra", "-pedantic", "-I", "include")
$core = @(
    "src/Text.cpp",
    "src/Money.cpp",
    "src/Date.cpp",
    "src/Expense.cpp",
    "src/ExpenseTracker.cpp",
    "src/Storage.cpp",
    "src/Report.cpp"
)

Write-Host "Сборка приложения..."
& g++ @flags @core "src/ConsoleUI.cpp" "src/main.cpp" -o "build/personal_expenses.exe"
if ($LASTEXITCODE -ne 0) {
    throw "Не удалось собрать приложение"
}

Write-Host "Сборка тестов..."
& g++ @flags "tests/expense_tracker_test.cpp" "src/ConsoleUI.cpp" @core -o "build/expense_tests.exe"
if ($LASTEXITCODE -ne 0) {
    throw "Не удалось собрать тесты"
}

Write-Host "Запуск тестов..."
& ".\build\expense_tests.exe"
if ($LASTEXITCODE -ne 0) {
    throw "Тесты не пройдены"
}

Write-Host "Готово: build/personal_expenses.exe"
