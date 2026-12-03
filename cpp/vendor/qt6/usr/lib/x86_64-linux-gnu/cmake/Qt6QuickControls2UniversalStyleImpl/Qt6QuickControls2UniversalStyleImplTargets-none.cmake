#----------------------------------------------------------------
# Generated CMake target import file for configuration "None".
#----------------------------------------------------------------

# Commands may need to know the format version.
set(CMAKE_IMPORT_FILE_VERSION 1)

# Import target "Qt6::QuickControls2UniversalStyleImpl" for configuration "None"
set_property(TARGET Qt6::QuickControls2UniversalStyleImpl APPEND PROPERTY IMPORTED_CONFIGURATIONS NONE)
set_target_properties(Qt6::QuickControls2UniversalStyleImpl PROPERTIES
  IMPORTED_LINK_DEPENDENT_LIBRARIES_NONE "Qt6::Core;Qt6::Gui;Qt6::Qml;Qt6::QuickControls2Impl;Qt6::Quick;Qt6::QuickTemplates2"
  IMPORTED_LOCATION_NONE "${_IMPORT_PREFIX}/lib/x86_64-linux-gnu/libQt6QuickControls2UniversalStyleImpl.so.6.10.2"
  IMPORTED_SONAME_NONE "libQt6QuickControls2UniversalStyleImpl.so.6"
  )

list(APPEND _cmake_import_check_targets Qt6::QuickControls2UniversalStyleImpl )
list(APPEND _cmake_import_check_files_for_Qt6::QuickControls2UniversalStyleImpl "${_IMPORT_PREFIX}/lib/x86_64-linux-gnu/libQt6QuickControls2UniversalStyleImpl.so.6.10.2" )

# Commands beyond this point should not need to know the version.
set(CMAKE_IMPORT_FILE_VERSION)
