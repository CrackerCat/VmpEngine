# For more information about using CMake with Android Studio, read the
# documentation: https://d.android.com/studio/projects/add-native-code.html.
# For more examples on how to use CMake, see https://github.com/android/ndk-samples.

# Sets the minimum CMake version required for this project.
cmake_minimum_required(VERSION 3.22.1)

# Declares the project name. The project name can be accessed via ${ PROJECT_NAME},
# Since this is the top level CMakeLists.txt, the project name is also accessible
# with ${CMAKE_PROJECT_NAME} (both CMake variables are in-sync within the top level
# build script scope).
project("vmpengine")

# 1. 强制开启 -fPIC (位置无关代码)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

# 2. 核心编译选项配置
add_compile_options(
        -fPIC
        -fvisibility=hidden        # 隐藏内部符号，减少导出表负担
        -ffunction-sections        # 将每个函数放在独立段中，便于后续按需提取或优化
        -fdata-sections            # 将每个数据放在独立段中
        -O2                        # 优化大小和性能平衡
)

# 3. 链接选项配置：静态链接 C++ 库和 GCC 库
# 使用标记让编译器在链接时尽量合并/删除未使用的段 (Dead code elimination)
add_link_options(
        "-static-libgcc"
        "-static-libstdc++"
        "-Wl,--gc-sections"        # 配合 -ffunction-sections 剔除无用代码
        "-Wl,--exclude-libs,ALL"   # 隐藏所有链接库的符号
)

add_library(${CMAKE_PROJECT_NAME} SHARED
        # List C/C++ source files with relative paths to this CMakeLists.txt.
        zNativeLib.cpp

        zTypeSystem.cpp
        zVmEngine.cpp
        zVmOpcodes.cpp
        zByteCodeReader.cpp
        zFunction.cpp

        zLog.cpp)

# Specifies libraries CMake should link to your target library. You
# can link libraries from various origins, such as libraries defined in this
# build script, prebuilt third-party libraries, or Android system libraries.
target_link_libraries(${CMAKE_PROJECT_NAME}
        # List libraries link to the target library
        android
        log)



