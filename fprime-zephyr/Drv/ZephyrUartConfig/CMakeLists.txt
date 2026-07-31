####
# ZephyrUartConfig: pure-autocode port definitions (no C++ sources), safe for
# native builds. See ZephyrUartConfig.fpp.
####
set(SOURCE_FILES
  "${CMAKE_CURRENT_LIST_DIR}/ZephyrUartConfig.fpp"
)

register_fprime_module()
