
add_subdirectory(qcustomplot)


# Build options
option(ENABLE_SAMPLES "" OFF)
option(ENABLE_OPENMP "" OFF)
option(ENABLE_WIDE_CHAR "" ON)
option(BUILD_SHARED_LIBS "" OFF)

# The muparser test sources are not vendored
set(BUILD_TESTING OFF)

add_subdirectory(muparser)

# muParserTest.h has an unused parameter, which -Werror turns into an error
target_compile_options(muparser PRIVATE -Wno-unused-parameter)
