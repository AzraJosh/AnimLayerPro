set(CMAKE_AUTOMOC ON)
set(CMAKE_INCLUDE_CURRENT_DIR ON)

include_directories(${CMAKE_CURRENT_SOURCE_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/../include)

add_library(AnimLayerPro SHARED
	pluginmain.cpp
	AnimLayerPane.cpp
	AnimBlendEngine.cpp
	BoneGroups.cpp
	LayerRowWidget.cpp
	BlockTimelineWidget.cpp
	../include/alp_version.h
	../include/alp_plugin.h
	../include/alp_types.h
	../include/AnimLayerPane.h
	../include/AnimBlendEngine.h
	../include/BoneGroups.h
	../include/LayerRowWidget.h
	../include/BlockTimelineWidget.h
)

target_include_directories(AnimLayerPro
	PRIVATE
	${CMAKE_CURRENT_SOURCE_DIR}
	${CMAKE_CURRENT_SOURCE_DIR}/../include
)

target_link_libraries(AnimLayerPro
	PRIVATE
	dzcore
	${DZSDK_QT_CORE_TARGET}
	${DZSDK_QT_GUI_TARGET}
	${DZSDK_QT_SCRIPT_TARGET}
)

set_target_properties(AnimLayerPro PROPERTIES
	OUTPUT_NAME "AnimLayerPro"
	PREFIX ""
	FOLDER ""
	PROJECT_LABEL "AnimLayerPro"
)
