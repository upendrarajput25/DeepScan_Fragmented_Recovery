# This code is from the CMake FAQ

if (NOT EXISTS "D:/Agy_Deepscan/DeepScanRecover/build-vs2019/install_manifest.txt")
  message(FATAL_ERROR "Cannot find install manifest: \"D:/Agy_Deepscan/DeepScanRecover/build-vs2019/install_manifest.txt\"")
endif(NOT EXISTS "D:/Agy_Deepscan/DeepScanRecover/build-vs2019/install_manifest.txt")

file(READ "D:/Agy_Deepscan/DeepScanRecover/build-vs2019/install_manifest.txt" files)
string(REGEX REPLACE "\n" ";" files "${files}")
list(REVERSE files)
foreach (file ${files})
  message(STATUS "Uninstalling \"$ENV{DESTDIR}${file}\"")
    if (EXISTS "$ENV{DESTDIR}${file}")
      execute_process(
        COMMAND "C:/Program Files (x86)/Microsoft Visual Studio/2019/BuildTools/Common7/IDE/CommonExtensions/Microsoft/CMake/CMake/bin/cmake.exe" -E remove "$ENV{DESTDIR}${file}"
        OUTPUT_VARIABLE rm_out
        RESULT_VARIABLE rm_retval
      )
    if(NOT ${rm_retval} EQUAL 0)
      message(FATAL_ERROR "Problem when removing \"$ENV{DESTDIR}${file}\"")
    endif (NOT ${rm_retval} EQUAL 0)
  else (EXISTS "$ENV{DESTDIR}${file}")
    message(STATUS "File \"$ENV{DESTDIR}${file}\" does not exist.")
  endif (EXISTS "$ENV{DESTDIR}${file}")
endforeach(file)
