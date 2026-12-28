get_target_property(has_mesh vulkan_renderer::renderer VKR_MESH)
if(NOT has_mesh)
    message(FATAL_ERROR "Blackhole needs MESH. Disable VULKAN_ENGINE_BUILD_APP for a BASE-only build.")
endif()

set(BLACKHOLE_APP_SOURCES)

include(cmake/sources_root.cmake)
add_executable(blackhole ${BLACKHOLE_APP_SOURCES})
target_link_libraries(blackhole PRIVATE vulkan_renderer::renderer)
target_include_directories(blackhole PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/render/passes")

if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
  set_target_properties(blackhole PROPERTIES
    INSTALL_RPATH "$ORIGIN/lib"
    INSTALL_RPATH_USE_LINK_PATH FALSE)
  install(TARGETS blackhole RUNTIME DESTINATION bin COMPONENT blackhole)
endif()

if(MSVC)
    target_link_libraries(blackhole PRIVATE Dbghelp)
    target_compile_options(blackhole PRIVATE /Zi)
    target_link_options(blackhole PRIVATE /DEBUG:FULL /MAP)
endif()
vkr_copy_runtime(blackhole)
