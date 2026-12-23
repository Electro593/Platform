target_link_libraries(wayland PRIVATE os)
target_link_libraries(platform PRIVATE wayland)
