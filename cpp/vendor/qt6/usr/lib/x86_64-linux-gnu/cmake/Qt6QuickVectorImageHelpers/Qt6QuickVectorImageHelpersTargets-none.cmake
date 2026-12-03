#----------------------------------------------------------------
# Generated CMake target import file for configuration "None".
#----------------------------------------------------------------

# Commands may need to know the format version.
set(CMAKE_IMPORT_FILE_VERSION 1)

# Import target "Qt6::QuickVectorImageHelpers" for configuration "None"
set_property(TARGET Qt6::QuickVectorImageHelpers APPEND PROPERTY IMPORTED_CONFIGURATIONS NONE)
set_target_properties(Qt6::QuickVectorImageHelpers PROPERTIES
  IMPORTED_LINK_DEPENDENT_LIBRARIES_NONE "Qt6::Quick;Qt6::QuickVectorImageGeneratorPrivate;Qt6::Qml"
  IMPORTED_LOCATION_NONE "${_IMPORT_PREFIX}/lib/x86_64-linux-gnu/libQt6QuickVectorImageHelpers.so.6.10.2"
  IMPORTED_SONAME_NONE "libQt6QuickVectorImageHelpers.so.6"
  )

list(APPEND _cmake_import_check_targets Qt6::QuickVectorImageHelpers )
list(APPEND _cmake_import_check_files_for_Qt6::QuickVectorImageHelpers "${_IMPORT_PREFIX}/lib/x86_64-linux-gnu/libQt6QuickVectorImageHelpers.so.6.10.2" )

# Commands beyond this point should not need to know the version.
set(CMAKE_IMPORT_FILE_VERSION)
