# Auth Service
set(AUTH_SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/src/main.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/AuthService.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/AuthServiceImpl.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/SessionManager.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/ConsulClient.cpp
)

add_executable(auth_service ${AUTH_SOURCES})

target_include_directories(auth_service PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(auth_service PRIVATE
    common_lib
)

