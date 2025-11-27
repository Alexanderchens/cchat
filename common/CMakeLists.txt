# Protocol Buffers定义
file(GLOB PROTO_FILES "proto/*.proto")

# 检查protobuf和gRPC是否可用
if(NOT DEFINED PROTOBUF_AVAILABLE)
    # 如果变量未定义，尝试查找
    find_package(gRPC QUIET)
    if(gRPC_FOUND)
        set(PROTOBUF_AVAILABLE TRUE)
        set(GRPC_AVAILABLE TRUE)
    else()
        find_package(Protobuf QUIET)
        if(Protobuf_FOUND)
            set(PROTOBUF_AVAILABLE TRUE)
            set(GRPC_AVAILABLE FALSE)
        else()
            set(PROTOBUF_AVAILABLE FALSE)
            set(GRPC_AVAILABLE FALSE)
        endif()
    endif()
endif()

# 只有在protobuf可用时才生成代码
if(PROTOBUF_AVAILABLE OR GRPC_AVAILABLE)
    if(GRPC_AVAILABLE)
        # 使用gRPC的protobuf
        include(CMakeFindDependencyMacro)
        find_dependency(Protobuf)
    endif()
    
    if(Protobuf_FOUND)
        # gRPC代码生成（如果可用，使用gRPC生成，否则只生成protobuf）
        if(GRPC_AVAILABLE)
            # 查找gRPC插件
            find_program(gRPC_CPP_PLUGIN grpc_cpp_plugin
                PATHS /opt/homebrew/bin /usr/local/bin /usr/bin
                NO_DEFAULT_PATH
            )
            if(NOT gRPC_CPP_PLUGIN)
                find_program(gRPC_CPP_PLUGIN grpc_cpp_plugin)
            endif()
            
            if(gRPC_CPP_PLUGIN)
                foreach(proto_file ${PROTO_FILES})
                    get_filename_component(proto_name ${proto_file} NAME_WE)
                    set(proto_path "${CMAKE_CURRENT_SOURCE_DIR}/proto/${proto_name}.proto")
                    
                    set(grpc_srcs "${CMAKE_CURRENT_BINARY_DIR}/${proto_name}.grpc.pb.cc")
                    set(grpc_hdrs "${CMAKE_CURRENT_BINARY_DIR}/${proto_name}.grpc.pb.h")
                    set(pb_srcs "${CMAKE_CURRENT_BINARY_DIR}/${proto_name}.pb.cc")
                    set(pb_hdrs "${CMAKE_CURRENT_BINARY_DIR}/${proto_name}.pb.h")
                    
                    add_custom_command(
                        OUTPUT "${grpc_srcs}" "${grpc_hdrs}" "${pb_srcs}" "${pb_hdrs}"
                        COMMAND protobuf::protoc
                        ARGS --grpc_out "${CMAKE_CURRENT_BINARY_DIR}"
                             --cpp_out "${CMAKE_CURRENT_BINARY_DIR}"
                             -I "${CMAKE_CURRENT_SOURCE_DIR}/proto"
                             --plugin=protoc-gen-grpc="${gRPC_CPP_PLUGIN}"
                             "${proto_path}"
                        DEPENDS "${proto_path}"
                        COMMENT "Generating gRPC code for ${proto_name}"
                    )
                    
                    list(APPEND GRPC_SRCS "${grpc_srcs}" "${pb_srcs}")
                    list(APPEND GRPC_HDRS "${grpc_hdrs}" "${pb_hdrs}")
                endforeach()
            else()
                message(WARNING "grpc_cpp_plugin not found, falling back to protobuf only")
                protobuf_generate_cpp(PROTO_SRCS PROTO_HDRS ${PROTO_FILES})
            endif()
        else()
            # 只生成protobuf代码
            protobuf_generate_cpp(PROTO_SRCS PROTO_HDRS ${PROTO_FILES})
        endif()
    endif()
else()
    message(WARNING "Protobuf not available, proto files will not be compiled")
    set(PROTO_SRCS "")
    set(PROTO_HDRS "")
    set(GRPC_SRCS "")
    set(GRPC_HDRS "")
endif()

# 公共源文件
set(COMMON_SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/src/Message.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/Logger.cpp
)

# 检查文件是否存在并添加
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/src/DatabaseManager.cpp")
    list(APPEND COMMON_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/src/DatabaseManager.cpp)
endif()

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/src/RedisClient.cpp")
    list(APPEND COMMON_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/src/RedisClient.cpp)
endif()

# 公共库
set(ALL_COMMON_SOURCES ${COMMON_SOURCES})

# 只有在protobuf代码生成成功时才添加proto文件
# 注意：直接添加文件路径，不要检查是否存在（文件在构建时才会生成）
if(PROTOBUF_AVAILABLE OR GRPC_AVAILABLE)
    if(Protobuf_FOUND)
        if(PROTO_SRCS)
            list(APPEND ALL_COMMON_SOURCES ${PROTO_SRCS})
        endif()
    endif()
    
    if(GRPC_AVAILABLE)
        if(GRPC_SRCS)
            list(APPEND ALL_COMMON_SOURCES ${GRPC_SRCS})
        endif()
    endif()
endif()

# 确保至少有一些源文件
if(NOT ALL_COMMON_SOURCES)
    message(WARNING "No source files found for common_lib, adding placeholder")
    # 创建一个空的源文件作为占位符
    file(WRITE ${CMAKE_CURRENT_BINARY_DIR}/empty.cpp "")
    list(APPEND ALL_COMMON_SOURCES ${CMAKE_CURRENT_BINARY_DIR}/empty.cpp)
endif()

add_library(common_lib STATIC ${ALL_COMMON_SOURCES})

target_include_directories(common_lib PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_CURRENT_BINARY_DIR}
)

if(GRPC_AVAILABLE)
    target_include_directories(common_lib PUBLIC ${gRPC_INCLUDE_DIRS})
    if(Protobuf_INCLUDE_DIRS)
        target_include_directories(common_lib PUBLIC ${Protobuf_INCLUDE_DIRS})
    endif()
elseif(PROTOBUF_AVAILABLE)
    if(Protobuf_INCLUDE_DIRS)
        target_include_directories(common_lib PUBLIC ${Protobuf_INCLUDE_DIRS})
    endif()
endif()

target_link_libraries(common_lib PUBLIC
    Threads::Threads
)

if(GRPC_AVAILABLE)
    target_link_libraries(common_lib PUBLIC 
        gRPC::grpc++
        gRPC::grpc++_reflection
    )
    target_include_directories(common_lib PUBLIC ${gRPC_INCLUDE_DIRS})
elseif(PROTOBUF_AVAILABLE)
    target_link_libraries(common_lib PUBLIC ${Protobuf_LIBRARIES})
    target_include_directories(common_lib PUBLIC ${Protobuf_INCLUDE_DIRS})
endif()

# MySQL客户端（需要手动安装）
find_library(MYSQL_LIB mysqlclient PATHS /usr/lib /usr/local/lib /opt/homebrew/lib)
find_path(MYSQL_INCLUDE_DIR mysql/mysql.h PATHS /usr/include /usr/local/include /opt/homebrew/include)
if(MYSQL_LIB AND MYSQL_INCLUDE_DIR)
    target_link_libraries(common_lib PUBLIC ${MYSQL_LIB})
    target_include_directories(common_lib PUBLIC ${MYSQL_INCLUDE_DIR})
    target_compile_definitions(common_lib PUBLIC HAVE_MYSQL)
else()
    message(STATUS "MySQL not found, DatabaseManager will be disabled")
endif()

# Redis客户端（hiredis）
find_path(HIREDIS_INCLUDE_DIR 
    hiredis/hiredis.h 
    PATHS 
        /usr/include 
        /usr/local/include 
        /opt/homebrew/include
        /opt/homebrew/Cellar/hiredis/*/include
    NO_DEFAULT_PATH
)

find_library(HIREDIS_LIB 
    hiredis 
    PATHS 
        /usr/lib 
        /usr/local/lib 
        /opt/homebrew/lib
        /opt/homebrew/Cellar/hiredis/*/lib
    NO_DEFAULT_PATH
)

# 如果没找到，尝试默认路径
if(NOT HIREDIS_INCLUDE_DIR)
    find_path(HIREDIS_INCLUDE_DIR hiredis/hiredis.h)
endif()

if(NOT HIREDIS_LIB)
    find_library(HIREDIS_LIB hiredis)
endif()

if(HIREDIS_INCLUDE_DIR AND HIREDIS_LIB)
    target_include_directories(common_lib PUBLIC ${HIREDIS_INCLUDE_DIR})
    target_link_libraries(common_lib PUBLIC ${HIREDIS_LIB})
    target_compile_definitions(common_lib PUBLIC HAVE_HIREDIS)
    message(STATUS "Found hiredis: ${HIREDIS_INCLUDE_DIR}, ${HIREDIS_LIB}")
else()
    message(STATUS "hiredis not found, RedisClient will be disabled")
    message(STATUS "  Include dirs searched: /usr/include, /usr/local/include, /opt/homebrew/include")
    message(STATUS "  Library dirs searched: /usr/lib, /usr/local/lib, /opt/homebrew/lib")
endif()

