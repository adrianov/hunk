# Download the ripgrep release for this build and place `rg` in OUTDIR.
if(EXISTS "${OUTDIR}/rg")
  return()
endif()
file(MAKE_DIRECTORY "${OUTDIR}")
set(archive "${OUTDIR}/ripgrep.tar.gz")
file(DOWNLOAD "${URL}" "${archive}" EXPECTED_HASH SHA256=${SHA256} SHOW_PROGRESS)
execute_process(
  COMMAND ${CMAKE_COMMAND} -E tar xf "${archive}"
  WORKING_DIRECTORY "${OUTDIR}"
  COMMAND_ERROR_IS_FATAL ANY
)
file(GLOB found "${OUTDIR}/ripgrep-*/rg")
list(LENGTH found count)
if(NOT count EQUAL 1)
  message(FATAL_ERROR "ripgrep archive did not contain one rg binary")
endif()
list(GET found 0 binary)
file(COPY "${binary}" DESTINATION "${OUTDIR}")
file(CHMOD "${OUTDIR}/rg" PERMISSIONS OWNER_READ OWNER_WRITE OWNER_EXECUTE GROUP_READ GROUP_EXECUTE WORLD_READ WORLD_EXECUTE)
