cmake_minimum_required(VERSION 3.16)
project(ticket_trend_cpp LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

add_executable(analyze
    src/main.cpp
    src/model/Ticket.cpp
    src/metrics/DailyTrendMetric.cpp
    src/metrics/CategoryShareMetric.cpp
    src/metrics/ResolveTimeMetric.cpp
    src/metrics/SatisfactionMetric.cpp
    src/metrics/AnomalyMetric.cpp
    src/metrics/ChannelPriorityMetric.cpp
    src/observers/ConsoleReporter.cpp
    src/observers/CsvWriter.cpp
    src/observers/MarkdownReporter.cpp
    src/engine/AnalysisEngine.cpp
)

target_include_directories(analyze PRIVATE include)

target_compile_options(analyze PRIVATE -Wall -Wextra)

# 静态链接运行时（仅 GNU/Clang）：零依赖可执行文件，避免 PATH 中其他 MinGW 的 libstdc++ DLL 冲突
# MSVC 不需要也不支持 -static，由编译器 ID 自动适配
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_link_options(analyze PRIVATE -static)
endif()
