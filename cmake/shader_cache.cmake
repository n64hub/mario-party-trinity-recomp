# Read by each of the Linux build's configures before its first project() (tools/build.sh, as
# CMAKE_PROJECT_TOP_LEVEL_INCLUDES): every custom command runs through tools/dxc_cache.py, which keeps the shaders
# dxc-linux compiles and runs everything else as it is.
set_property(GLOBAL PROPERTY RULE_LAUNCH_CUSTOM "python3 -S \"${CMAKE_CURRENT_LIST_DIR}/../tools/dxc_cache.py\"")
