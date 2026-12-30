target_link_libraries(wayland PRIVATE os)
target_link_libraries(wayland PRIVATE util)
target_link_libraries(platform PRIVATE $<LINK_LIBRARY:WHOLE_ARCHIVE,wayland>)
