target_link_libraries(platform PRIVATE $<LINK_LIBRARY:WHOLE_ARCHIVE,os>)
target_link_libraries(platform PRIVATE $<LINK_LIBRARY:WHOLE_ARCHIVE,util>)
