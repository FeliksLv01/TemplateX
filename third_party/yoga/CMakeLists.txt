if(NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/source/templatex_yoga_prefix.h")
  message(FATAL_ERROR "Run python3 tools/sync_deps.py before configuring TemplateX")
endif()
templatex_module(templatex_yoga
  source/yoga/YGConfig.cpp source/yoga/YGEnums.cpp source/yoga/YGNode.cpp
  source/yoga/YGNodeLayout.cpp source/yoga/YGNodeStyle.cpp
  source/yoga/YGPixelGrid.cpp source/yoga/YGValue.cpp
  source/yoga/algorithm/AbsoluteLayout.cpp source/yoga/algorithm/Baseline.cpp
  source/yoga/algorithm/Cache.cpp source/yoga/algorithm/CalculateLayout.cpp
  source/yoga/algorithm/FlexBasis.cpp source/yoga/algorithm/FlexLine.cpp source/yoga/algorithm/PixelGrid.cpp
  source/yoga/algorithm/grid/AutoPlacement.cpp source/yoga/algorithm/grid/AutoRepeat.cpp
  source/yoga/algorithm/grid/GridLayout.cpp source/yoga/algorithm/grid/LinePlacement.cpp
  source/yoga/algorithm/grid/TrackSizing.cpp
  source/yoga/config/Config.cpp source/yoga/debug/AssertFatal.cpp
  source/yoga/debug/Log.cpp source/yoga/event/event.cpp
  source/yoga/node/LayoutResults.cpp source/yoga/node/Node.cpp
  source/yoga/style/StyleValuePool.cpp)
target_include_directories(templatex_yoga PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/source")
target_compile_options(templatex_yoga PRIVATE
  -include "${CMAKE_CURRENT_SOURCE_DIR}/source/templatex_yoga_prefix.h")
