# Include this helper from the desktop launcher's CMake build after Rust is available.
# Usage: include(cmake/rv-engine.cmake)
find_program(CARGO_EXECUTABLE cargo REQUIRED)

set(RV_ENGINE_DIR "${CMAKE_CURRENT_LIST_DIR}/../rust/rv-engine")
set(RV_ENGINE_TARGET_DIR "${CMAKE_BINARY_DIR}/rv-engine-target")

if(WIN32)
    set(RV_ENGINE_LIBRARY "${RV_ENGINE_TARGET_DIR}/release/rv_engine.dll")
elseif(APPLE)
    set(RV_ENGINE_LIBRARY "${RV_ENGINE_TARGET_DIR}/release/librv_engine.dylib")
else()
    set(RV_ENGINE_LIBRARY "${RV_ENGINE_TARGET_DIR}/release/librv_engine.so")
endif()

add_custom_command(
    OUTPUT "${RV_ENGINE_LIBRARY}"
    COMMAND "${CMAKE_COMMAND}" -E env "CARGO_TARGET_DIR=${RV_ENGINE_TARGET_DIR}"
            "${CARGO_EXECUTABLE}" build --manifest-path "${RV_ENGINE_DIR}/Cargo.toml" --release
    WORKING_DIRECTORY "${RV_ENGINE_DIR}"
    DEPENDS
        "${RV_ENGINE_DIR}/Cargo.toml"
        "${RV_ENGINE_DIR}/src/lib.rs"
    COMMENT "Building RV Engine Rust component"
    VERBATIM
)

add_custom_target(rv_engine_build DEPENDS "${RV_ENGINE_LIBRARY}")
