cmake_minimum_required(VERSION 3.15)
project(ChatSystem VERSION 1.0.0 LANGUAGES CXX)

# C++标准
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# 编译选项
if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    add_compile_options(-g -Wall -Wextra)
else()
    add_compile_options(-O2 -DNDEBUG)
endif()

# 输出目录
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)

# 包含目录
include_directories(${CMAKE_SOURCE_DIR}/common/include)
include_directories(${CMAKE_BINARY_DIR}/common/proto)

# 查找依赖
find_package(Threads REQUIRED)

# Protobuf和gRPC配置
# 注意：如果遇到protobuf目标冲突，可以先查找gRPC（它会自动查找protobuf）
find_package(gRPC QUIET)
if(NOT gRPC_FOUND)
    # 如果gRPC未找到，尝试单独查找protobuf
    find_package(Protobuf QUIET)
    if(NOT Protobuf_FOUND)
        message(WARNING "Protobuf and gRPC not found, some features may be disabled")
        set(PROTOBUF_AVAILABLE FALSE)
        set(GRPC_AVAILABLE FALSE)
    else()
        set(PROTOBUF_AVAILABLE TRUE)
        set(GRPC_AVAILABLE FALSE)
    endif()
else()
    set(PROTOBUF_AVAILABLE TRUE)
    set(GRPC_AVAILABLE TRUE)
endif()

# 传递变量到子目录
set(PROTOBUF_AVAILABLE ${PROTOBUF_AVAILABLE} CACHE BOOL "Protobuf available")
set(GRPC_AVAILABLE ${GRPC_AVAILABLE} CACHE BOOL "gRPC available")

# 公共库
add_subdirectory(common)

# 服务
add_subdirectory(services/gateway)
add_subdirectory(services/auth)
add_subdirectory(services/message)
add_subdirectory(services/group)
add_subdirectory(services/user)
add_subdirectory(services/notification)

# 客户端
add_subdirectory(client)

# 测试
add_subdirectory(tests)

