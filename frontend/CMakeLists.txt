
#project(frontend)


# file(GLOB_RECURSE SRCS *.cpp)

# include_directories(${CMAKE_SOURCE_DIR})


# add_executable(frontend_libOTe  ${SRCS})

# target_link_libraries(frontend_libOTe libOTe_Tests tests_cryptoTools)


# if(MSVC)
#     target_compile_options(frontend_libOTe PRIVATE $<$<COMPILE_LANGUAGE:CXX>:/std:c++${LIBOTE_STD_VER}>)
    

#    target_compile_options(frontend_libOTe PRIVATE "/bigobj")
# else()
#    target_compile_options(frontend_libOTe PRIVATE $<$<COMPILE_LANGUAGE:CXX>:-std=c++${LIBOTE_STD_VER}>)
# endif()


#project(frontend)

# 1. 抓取所有 cpp 文件 (虽然抓了，但我们下面只挑我们需要的文件编译)
file(GLOB_RECURSE SRCS *.cpp)

include_directories(${CMAKE_SOURCE_DIR})

# =========================================================================
# 【关键修改】注释掉原本的 frontend_libOTe
# 它现在因为 C++20 标志问题和多重 main 函数问题会报错，阻碍编译
# 既然我们只跑自己的实验，直接关掉它即可。
# =========================================================================
# add_executable(frontend_libOTe  ${SRCS})
# target_link_libraries(frontend_libOTe libOTe_Tests tests_cryptoTools)
# if(MSVC)
#     target_compile_options(frontend_libOTe PRIVATE $<$<COMPILE_LANGUAGE:CXX>:/std:c++${LIBOTE_STD_VER}>)
#     target_compile_options(frontend_libOTe PRIVATE "/bigobj")
# else()
#     target_compile_options(frontend_libOTe PRIVATE $<$<COMPILE_LANGUAGE:CXX>:-std=c++${LIBOTE_STD_VER}>)
# endif()


# =========================================================================
# 【你的 Ring-LPN 程序】
# =========================================================================
add_executable(my_rl_vole my_rl_vole.cpp)

# 链接库
target_link_libraries(my_rl_vole libOTe coproto)

# 包含头文件路径
target_include_directories(my_rl_vole PRIVATE ${CMAKE_SOURCE_DIR}) 

# 【强制开启 C++20】解决 coroutine 报错
target_compile_options(my_rl_vole PRIVATE $<$<COMPILE_LANGUAGE:CXX>:-std=c++20>)