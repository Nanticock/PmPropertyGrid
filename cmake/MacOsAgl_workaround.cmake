#
# macOS tahoe + XCode 26 removed lib AGL (https://qt-project.atlassian.net/browse/QTBUG-137687, https://forum.qt.io/topic/163262/ld-framework-agl-not-found-on-macos-tahoe/2)
# However there is this workaround described here:
# - https://github.com/AcademySoftwareFoundation/xstudio/blob/bb05faa3a57ac9fd8854e1b9a62c2c657f859498/CMakeLists.txt#L19
# - https://blog.troid.tech/a-workaround-for-framework-agl-not-found-for-qt-on-macos
#

if (NOT APPLE)
    return()
endif()

if(TARGET WrapOpenGL::WrapOpenGL)
    return()
endif()

find_package(OpenGL REQUIRED)

add_library(WrapOpenGL::WrapOpenGL INTERFACE IMPORTED)

target_link_libraries(WrapOpenGL::WrapOpenGL
    INTERFACE
        OpenGL::GL
)
