# 为 example 统一创建可执行目标、链接依赖，并加入总目标 `delta_grfx_examples`。
# 参数：
# - target: example 目标名
# - source: 入口源文件（通常是 main.cpp）
# - LIBS: 需要 PRIVATE 链接的库列表（可选）
function(delta_grfx_add_example target source)
    cmake_parse_arguments(ARG "" "" "LIBS" ${ARGN})
    add_executable(${target} ${source})
    if(ARG_LIBS)
        target_link_libraries(${target} PRIVATE ${ARG_LIBS})
    endif()
    if(TARGET delta_grfx_examples)
        add_dependencies(delta_grfx_examples ${target})
    endif()
    delta_grfx_add_demo_content_command(${target} ${source})
endfunction()

# 给目标挂载项目级公共配置（编译特性、公共头目录）。
# 参数：
# - target: 目标名
# - visibility: PRIVATE / PUBLIC / INTERFACE
function(delta_grfx_use_common target visibility)
    target_link_libraries(${target} ${visibility}
        delta_project_options
        delta_project_headers
    )
endfunction()

# 为可执行目标设置运行时 content root。
# 该定义故意挂在 executable 上，而不是 engine library 上，使每个 app/demo 可拥有自己的 content。
function(delta_grfx_set_content_root target content_dir)
    if(NOT TARGET ${target})
        message(FATAL_ERROR "delta_grfx_set_content_root requires an existing target: ${target}.")
    endif()

    cmake_path(
        ABSOLUTE_PATH content_dir
        BASE_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
        NORMALIZE
        OUTPUT_VARIABLE absolute_content_dir
    )

    target_compile_definitions(${target} PRIVATE
        DELTA_GRFX_CONTENT_DIR="${absolute_content_dir}"
    )
endfunction()

# 将 OBJECT 库包装成 STATIC 库，避免源码向消费目标传播。
# 参数：
# - static_target: 输出的 STATIC 库名
# - object_target: 输入的 OBJECT 库名
function(delta_grfx_define_static_from_object static_target object_target)
    add_library(${static_target} STATIC
        $<TARGET_OBJECTS:${object_target}>
    )
    delta_grfx_use_common(${static_target} PUBLIC)
endfunction()

# 创建 "OBJECT + STATIC" 模块。
# 典型用于 src 下的实现模块，减少重复 CMake 样板代码。
# 关键参数：
# - OBJECT_TARGET / STATIC_TARGET: 必填，分别为对象库和静态库名称
# - SOURCES: 必填，源码列表
# - OBJECT_*: 作用在 OBJECT 目标上的链接与编译定义
# - STATIC_*: 作用在 STATIC 目标上的链接依赖
function(delta_grfx_add_object_static_module)
    cmake_parse_arguments(ARG
        ""
        "OBJECT_TARGET;STATIC_TARGET"
        "SOURCES;OBJECT_PRIVATE_LIBS;OBJECT_PUBLIC_LIBS;OBJECT_PRIVATE_DEFINITIONS;OBJECT_PUBLIC_DEFINITIONS;STATIC_PUBLIC_LIBS;STATIC_PRIVATE_LIBS"
        ${ARGN}
    )

    if(NOT ARG_OBJECT_TARGET OR NOT ARG_STATIC_TARGET)
        message(FATAL_ERROR "delta_grfx_add_object_static_module requires OBJECT_TARGET and STATIC_TARGET.")
    endif()

    if(NOT ARG_SOURCES)
        message(FATAL_ERROR "delta_grfx_add_object_static_module requires SOURCES for ${ARG_OBJECT_TARGET}.")
    endif()

    add_library(${ARG_OBJECT_TARGET} OBJECT ${ARG_SOURCES})
    delta_grfx_use_common(${ARG_OBJECT_TARGET} PRIVATE)

    if(ARG_OBJECT_PRIVATE_LIBS)
        target_link_libraries(${ARG_OBJECT_TARGET} PRIVATE ${ARG_OBJECT_PRIVATE_LIBS})
    endif()
    if(ARG_OBJECT_PUBLIC_LIBS)
        target_link_libraries(${ARG_OBJECT_TARGET} PUBLIC ${ARG_OBJECT_PUBLIC_LIBS})
    endif()
    if(ARG_OBJECT_PRIVATE_DEFINITIONS)
        target_compile_definitions(${ARG_OBJECT_TARGET} PRIVATE ${ARG_OBJECT_PRIVATE_DEFINITIONS})
    endif()
    if(ARG_OBJECT_PUBLIC_DEFINITIONS)
        target_compile_definitions(${ARG_OBJECT_TARGET} PUBLIC ${ARG_OBJECT_PUBLIC_DEFINITIONS})
    endif()

    delta_grfx_define_static_from_object(${ARG_STATIC_TARGET} ${ARG_OBJECT_TARGET})

    if(ARG_STATIC_PUBLIC_LIBS)
        target_link_libraries(${ARG_STATIC_TARGET} PUBLIC ${ARG_STATIC_PUBLIC_LIBS})
    endif()
    if(ARG_STATIC_PRIVATE_LIBS)
        target_link_libraries(${ARG_STATIC_TARGET} PRIVATE ${ARG_STATIC_PRIVATE_LIBS})
    endif()
endfunction()

# 计算 example 资产输出目录并回传到调用方变量。
# 输出格式：$<TARGET_FILE_DIR:target>/assets/examples/<relative_dir>
function(delta_grfx_example_assets_dir out_var target relative_dir)
    set(${out_var} "$<TARGET_FILE_DIR:${target}>/assets/examples/${relative_dir}" PARENT_SCOPE)
endfunction()

# 为指定目标添加 "拷贝文件到输出目录" 的 POST_BUILD 命令。
# 参数：
# - target: 目标名
# - output_dir: 输出目录
# - comment: 构建日志注释
# - ARGN: 一个或多个待拷贝文件
function(delta_grfx_add_copy_files_command target output_dir comment)
    if(${ARGC} LESS 4)
        message(FATAL_ERROR "delta_grfx_add_copy_files_command requires at least one source file.")
    endif()

    set(source_files ${ARGN})
    add_custom_command(TARGET ${target} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory ${output_dir}
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${source_files}
        ${output_dir}
        COMMENT "${comment}"
        VERBATIM
    )
endfunction()

# 为指定目标添加 "拷贝整个目录" 的 POST_BUILD 命令。
function(delta_grfx_add_copy_directory_command target source_dir output_dir comment)
    add_custom_command(TARGET ${target} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory ${output_dir}
        COMMAND ${CMAKE_COMMAND} -E copy_directory ${source_dir} ${output_dir}
        COMMENT "${comment}"
        VERBATIM
    )
endfunction()

# 如果 demo 入口源文件所在目录有 content/，构建后复制到该 demo exe 旁边。
# 例：demos/foo/main.cpp + demos/foo/content/ -> $<TARGET_FILE_DIR:target>/content/
function(delta_grfx_add_demo_content_command target source)
    if(NOT TARGET ${target})
        message(FATAL_ERROR "delta_grfx_add_demo_content_command requires an existing target: ${target}.")
    endif()

    get_filename_component(source_file "${source}" ABSOLUTE BASE_DIR "${CMAKE_CURRENT_SOURCE_DIR}")
    get_filename_component(source_dir "${source_file}" DIRECTORY)
    set(content_dir "${source_dir}/content")

    delta_grfx_set_content_root(${target} "${content_dir}")

    if(EXISTS "${content_dir}")
        delta_grfx_add_copy_directory_command(
            ${target}
            "${content_dir}"
            "$<TARGET_FILE_DIR:${target}>/content"
            "Copying ${target} content directory"
        )
    else()
        message(WARNING "Demo target ${target} has no content directory: ${content_dir}")
    endif()
endfunction()

# 为指定目标添加 glslc 编译命令（POST_BUILD）。
# 常用于把 GLSL 编译为 SPIR-V 输出到资产目录。
function(delta_grfx_add_glslc_command target source_file output_file comment)
    get_filename_component(output_dir "${output_file}" DIRECTORY)
    add_custom_command(TARGET ${target} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory ${output_dir}
        COMMAND glslc ${source_file} -o ${output_file}
        COMMENT "${comment}"
        VERBATIM
    )
endfunction()
