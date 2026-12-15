# Keep MSVC source encoding consistent for the Chinese UI strings.
if(MSVC)
    add_compile_options(/utf-8)
endif()
