# Copyright (c) 2026 Antony Kasera
# SPDX-License-Identifier: Apache-2.0

if(CONFIG_FLEXLIB)
  set(FLEXLIB_DIR ${ZEPHYR_CURRENT_MODULE_DIR})
  zephyr_library_named(flexlib)
  zephyr_include_directories(${FLEXLIB_DIR}/arch)

  foreach(lib utils math dsp nn)
    string(TOUPPER ${lib} LIB)
    if(CONFIG_FLEXLIB_${LIB})
      file(GLOB srcs ${FLEXLIB_DIR}/${lib}/src/*.c)
      zephyr_library_sources(${srcs})
      zephyr_include_directories(${FLEXLIB_DIR}/${lib}/include)
    endif()
  endforeach()

  if(CONFIG_FLEXLIB_CXX)
    zephyr_include_directories(${FLEXLIB_DIR}/cxx/include)
  endif()

  zephyr_compile_definitions_ifndef(CONFIG_FLEXLIB_ASSERT FX_DISABLE_ASSERT)
  zephyr_compile_definitions_ifdef(CONFIG_FLEXLIB_CRC_SMALL FU_CRC_SMALL)
  zephyr_compile_definitions_ifdef(CONFIG_FLEXLIB_MATH_LUT_IN_RAM FM_LUT_IN_RAM)
  zephyr_compile_definitions_ifdef(CONFIG_FLEXLIB_FFT_LUT_IN_RAM FD_LUT_IN_RAM)
  if(CONFIG_FLEXLIB_DSP)
    zephyr_compile_definitions(FD_FFT_MAX=${CONFIG_FLEXLIB_FFT_MAX}U)
  endif()
  foreach(mode UP AWAY GEMMLOWP TFLITE)
    zephyr_compile_definitions_ifdef(CONFIG_FLEXLIB_ROUND_${mode}
                                     FNN_ROUNDING=FNN_ROUND_${mode})
  endforeach()
endif()
