include("${VITASDK}/share/vita.cmake" REQUIRED)

set(VITA_APP_NAME "Pocket Wormhole")
set(VITA_TITLEID  "PWHL00001")
set(VPK_NAME pocketwormhole)
set(EXECUTABLE_NAME pocketwormhole)

set(VITA_VERSION "${GAME_VERSION}") # see CMakeLists.txt

# ATTRIBUTE2=12: the bigger memory budget (up to 365 MB user memory)
set(VITA_MKSFOEX_FLAGS "${VITA_MKSFOEX_FLAGS} -d ATTRIBUTE2=12")
vita_create_self(${EXECUTABLE_NAME}.self ${EXECUTABLE_NAME})

# The engine's resources (XftlResources): the parent's
# app/src/main/assets/resources/, read from app0:resources/. Only those the
# port uses so far: the shaders, the fonts' overrides, the engine's own
# strings and its font (the datafile selection's Roboto).
set(RESOURCE_FILES)
file(GLOB RESOURCES RELATIVE "${CMAKE_SOURCE_DIR}/app/src/main/assets/resources"
    "${CMAKE_SOURCE_DIR}/app/src/main/assets/resources/shaders/*.glsl"
    "${CMAKE_SOURCE_DIR}/app/src/main/assets/resources/assets/font-data-override.xml"
    "${CMAKE_SOURCE_DIR}/app/src/main/assets/resources/assets/lang/*.xml"
    "${CMAKE_SOURCE_DIR}/app/src/main/assets/resources/baked/roboto.font")
foreach(f ${RESOURCES})
    list(APPEND RESOURCE_FILES FILE "${CMAKE_SOURCE_DIR}/app/src/main/assets/resources/${f}" "resources/${f}")
endforeach()

vita_create_vpk(${VPK_NAME}.vpk ${VITA_TITLEID} ${EXECUTABLE_NAME}.self
    VERSION ${VITA_VERSION}
    NAME ${VITA_APP_NAME}
    FILE ${CMAKE_SOURCE_DIR}/vita/sce_sys/icon0.png sce_sys/icon0.png
    FILE ${CMAKE_SOURCE_DIR}/vita/sce_sys/pic0.png sce_sys/pic0.png
    FILE ${CMAKE_SOURCE_DIR}/vita/sce_sys/livearea/contents/bg.png sce_sys/livearea/contents/bg.png
    FILE ${CMAKE_SOURCE_DIR}/vita/sce_sys/livearea/contents/startup.png sce_sys/livearea/contents/startup.png
    FILE ${CMAKE_SOURCE_DIR}/vita/sce_sys/livearea/contents/template.xml sce_sys/livearea/contents/template.xml
    ${RESOURCE_FILES}
)
