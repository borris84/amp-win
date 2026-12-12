# Cross-compiling amp-win from Linux with a MinGW-w64 toolchain (for checking
# builds away from Windows; releases are built natively in MSYS2).
#
#   AMP_WIN_HOST=x86_64-w64-mingw32 cmake -DCMAKE_TOOLCHAIN_FILE=cmake/mingw-cross.cmake ...
set(CMAKE_SYSTEM_NAME Windows)
if(DEFINED ENV{AMP_WIN_HOST})
  set(AMP_WIN_HOST $ENV{AMP_WIN_HOST})
else()
  set(AMP_WIN_HOST x86_64-w64-mingw32)
endif()
string(REGEX MATCH "^[^-]+" CMAKE_SYSTEM_PROCESSOR ${AMP_WIN_HOST})
set(CMAKE_C_COMPILER ${AMP_WIN_HOST}-gcc-posix)
set(CMAKE_CXX_COMPILER ${AMP_WIN_HOST}-g++-posix)
set(CMAKE_RC_COMPILER ${AMP_WIN_HOST}-windres)
set(CMAKE_FIND_ROOT_PATH /usr/${AMP_WIN_HOST})
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
