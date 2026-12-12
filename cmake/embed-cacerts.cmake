# Downloads the CA certificates (curl's copy of Mozilla's) and turns them into
# cacerts.c (the array curl_cacerts, with a terminating 0, since amp-core takes
# its length with strlen) and cacerts.h (which only declares it).
#
#   cmake -DOUT_DIR=<dir> -P embed-cacerts.cmake
set(PEM "${OUT_DIR}/cacert.pem")
file(DOWNLOAD https://curl.se/ca/cacert.pem "${PEM}" STATUS st TLS_VERIFY ON)
list(GET st 0 code)
if(NOT code EQUAL 0)
  message(FATAL_ERROR "Unable to download the CA certificates: ${st}")
endif()
file(READ "${PEM}" hex HEX)
string(LENGTH "${hex}" n)
math(EXPR len "${n} / 2")
string(REGEX REPLACE "([0-9a-f][0-9a-f])" "0x\\1," bytes "${hex}")
file(WRITE "${OUT_DIR}/cacerts.c" 
  "/* Generated from https://curl.se/ca/cacert.pem by embed-cacerts.cmake */\n"
  "unsigned char curl_cacerts[] = {${bytes}0x00};\n"
  "unsigned int curl_cacerts_len = ${len};\n")
file(WRITE "${OUT_DIR}/cacerts.h" 
  "#pragma once\n"
  "#ifdef __cplusplus\nextern \"C\" {\n#endif\n"
  "extern unsigned char curl_cacerts[];\n"
  "extern unsigned int curl_cacerts_len;\n"
  "#ifdef __cplusplus\n}\n#endif\n")
