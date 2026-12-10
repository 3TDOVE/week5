#----------------------------------------------------------------
# Generated CMake target import file.
#----------------------------------------------------------------

# Commands may need to know the format version.
set(CMAKE_IMPORT_FILE_VERSION 1)

# Import target "armor_detector_core::armor_detector_core" for configuration ""
set_property(TARGET armor_detector_core::armor_detector_core APPEND PROPERTY IMPORTED_CONFIGURATIONS NOCONFIG)
set_target_properties(armor_detector_core::armor_detector_core PROPERTIES
  IMPORTED_LOCATION_NOCONFIG "${_IMPORT_PREFIX}/lib/libarmor_detector_core.so"
  IMPORTED_SONAME_NOCONFIG "libarmor_detector_core.so"
  )

list(APPEND _cmake_import_check_targets armor_detector_core::armor_detector_core )
list(APPEND _cmake_import_check_files_for_armor_detector_core::armor_detector_core "${_IMPORT_PREFIX}/lib/libarmor_detector_core.so" )

# Commands beyond this point should not need to know the version.
set(CMAKE_IMPORT_FILE_VERSION)
