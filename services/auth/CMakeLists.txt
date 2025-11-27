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

# 链接libcurl（ConsulClient需要）
find_package(CURL QUIET)
if(CURL_FOUND)
    target_link_libraries(auth_service PRIVATE ${CURL_LIBRARIES})
    target_include_directories(auth_service PRIVATE ${CURL_INCLUDE_DIRS})
else()
    find_package(PkgConfig QUIET)
    if(PKG_CONFIG_FOUND)
        pkg_check_modules(CURL libcurl)
        if(CURL_FOUND)
            target_link_libraries(auth_service PRIVATE ${CURL_LIBRARIES})
            target_include_directories(auth_service PRIVATE ${CURL_INCLUDE_DIRS})
        endif()
    endif()
endif()

if(NOT CURL_FOUND)
    target_link_libraries(auth_service PRIVATE curl)
endif()

