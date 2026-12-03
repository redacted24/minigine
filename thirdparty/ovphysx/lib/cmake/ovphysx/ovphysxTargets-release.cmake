#----------------------------------------------------------------
# Generated CMake target import file for configuration "Release".
#----------------------------------------------------------------

# Commands may need to know the format version.
set(CMAKE_IMPORT_FILE_VERSION 1)

# Import target "ovphysx::ovphysx" for configuration "Release"
set_property(TARGET ovphysx::ovphysx APPEND PROPERTY IMPORTED_CONFIGURATIONS RELEASE)
set_target_properties(ovphysx::ovphysx PROPERTIES
  IMPORTED_LOCATION_RELEASE "${_IMPORT_PREFIX}/lib/libovphysx.so.0.8.0"
  IMPORTED_SONAME_RELEASE "libovphysx.so.0"
  )

list(APPEND _IMPORT_CHECK_TARGETS ovphysx::ovphysx )
list(APPEND _IMPORT_CHECK_FILES_FOR_ovphysx::ovphysx "${_IMPORT_PREFIX}/lib/libovphysx.so.0.8.0" )

# Commands beyond this point should not need to know the version.
set(CMAKE_IMPORT_FILE_VERSION)
