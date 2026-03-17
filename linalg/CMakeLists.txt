#
# Asp linalg library build specification.
#

cmake_minimum_required(VERSION 3.5)

file(STRINGS version.txt VERSION)

project(asp-linalg
    VERSION ${VERSION}
    LANGUAGES C
    )

set(ABI_VERSION ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR})

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED True)

add_library(asp-linalg
    lib-linalg.c
    lib-linalg-math.c
    lib-linalg-malloc.c
    )

if(ENABLE_DEBUG)
    set_property(TARGET asp-linalg
        PROPERTY OUTPUT_NAME asp-linalg-d
        )
endif()
set_property(TARGET asp-linalg
    PROPERTY VERSION ${ABI_VERSION}
    )
if(BUILD_SHARED_LIBS)
    set_property(TARGET asp-linalg
        PROPERTY C_VISIBILITY_PRESET hidden
        )
endif()

target_compile_definitions(asp-linalg PRIVATE
    $<$<BOOL:${ENABLE_DEBUG}>:ASP_LIB_DEBUG>
    $<$<BOOL:${BUILD_SHARED_LIBS}>:USING_SHARED_LIBS>
    ASP_EXPORT_LIB_API
    )

if(BUILD_SHARED_LIBS)
    install(TARGETS asp-linalg
        DESTINATION lib
        COMPONENT Runtime
        )
endif()

if(WIN32)

    install(FILES
        linalg.asp
        DESTINATION ${CMAKE_INSTALL_PREFIX}/../asp/include/asp-lib
        COMPONENT Runtime
        )

else()

    install(FILES
        linalg.asp
        DESTINATION include/asp-lib
        COMPONENT Development
        )

endif()

if(INSTALL_DEV)

    if(NOT BUILD_SHARED_LIBS)
        install(TARGETS asp-linalg
            DESTINATION lib
            COMPONENT Development
            )
    endif()

    if(WIN32)

        install(FILES
            linalg.asps
            DESTINATION ${CMAKE_INSTALL_PREFIX}/../asp/include/asps
            COMPONENT Development
            )

    else()

        install(FILES
            linalg.asps
            DESTINATION include/asps
            COMPONENT Development
            )

    endif()

endif()
