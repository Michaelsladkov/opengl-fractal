set(SRCS
    main.cpp
    Window.cpp
    Window.h

    Shaders/fractal.fs
    Shaders/fractal.vs

    resources.qrc
)

find_package(Qt5 COMPONENTS Widgets REQUIRED)

add_executable(fractal-app ${SRCS})

target_link_libraries(fractal-app
    PRIVATE
        Qt5::Widgets
        FGL::Base
        thirdparty::tinygltf
)