# Group Service
set(GROUP_SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/src/main.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/GroupService.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/GroupServiceImpl.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/DatabaseManager.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/RedisClient.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/ConsulClient.cpp
)

add_executable(group_service ${GROUP_SOURCES})

target_include_directories(group_service PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(group_service PRIVATE
    common_lib
)

