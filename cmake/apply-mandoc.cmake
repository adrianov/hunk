# Copyright © 2026 Peter Adrianov
# SPDX-License-Identifier: MIT

# Adds source-line tags to mandoc HTML so changed man-page blocks can be tinted.
if(NOT SRC OR NOT PATCH)
  message(FATAL_ERROR "SRC and PATCH required")
endif()
file(READ "${SRC}/html.h" hunk_html)
if(hunk_html MATCHES "src_line")
  return()
endif()
execute_process(
  COMMAND patch -p0 -i "${PATCH}"
  WORKING_DIRECTORY "${SRC}"
  RESULT_VARIABLE hunk_patch
)
if(NOT hunk_patch EQUAL 0)
  message(FATAL_ERROR "mandoc patch failed")
endif()
