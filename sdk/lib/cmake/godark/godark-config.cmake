
####### Expanded from @PACKAGE_INIT@ by configure_package_config_file() #######
####### Any changes to this file will be overwritten by the next CMake run ####
####### The input file was godark-config.cmake.in                            ########

get_filename_component(PACKAGE_PREFIX_DIR "${CMAKE_CURRENT_LIST_DIR}/../../../" ABSOLUTE)

macro(set_and_check _var _file)
  set(${_var} "${_file}")
  if(NOT EXISTS "${_file}")
    message(FATAL_ERROR "File or directory ${_file} referenced by variable ${_var} does not exist !")
  endif()
endmacro()

macro(check_required_components _NAME)
  foreach(comp ${${_NAME}_FIND_COMPONENTS})
    if(NOT ${_NAME}_${comp}_FOUND)
      if(${_NAME}_FIND_REQUIRED_${comp})
        set(${_NAME}_FOUND FALSE)
      endif()
    endif()
  endforeach()
endmacro()

####################################################################################

include(CMakeFindDependencyMacro)

find_dependency(Threads REQUIRED)
find_dependency(Boost REQUIRED COMPONENTS system)
find_dependency(OpenSSL REQUIRED)
if(OPENSSL_VERSION VERSION_LESS "3.2" OR NOT EXISTS "${OPENSSL_INCLUDE_DIR}/openssl/hpke.h")
  message(FATAL_ERROR
    "OpenSSL ${OPENSSL_VERSION} at ${OPENSSL_INCLUDE_DIR} is not usable.\n"
    "Configure failed: godark requires OpenSSL 3.2 or newer and openssl/hpke.h.\n"
    "OpenSSL 3.0 does not provide HPKE. Set OPENSSL_ROOT_DIR to an OpenSSL 3.2+ install.")
endif()
find_dependency(Protobuf REQUIRED)
find_dependency(nlohmann_json CONFIG REQUIRED)
find_dependency(ZLIB REQUIRED)

include("${CMAKE_CURRENT_LIST_DIR}/godark-targets.cmake")

check_required_components(godark)
