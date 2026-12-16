add_library(ii03020_task_03_lib STATIC
    models.cpp
    pid_controller.cpp
    simulation.cpp
)

target_include_directories(ii03020_task_03_lib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

add_executable(ii03020_task_03_app main.cpp)
target_link_libraries(ii03020_task_03_app PRIVATE ii03020_task_03_lib)
