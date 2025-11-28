cmake_minimum_required(VERSION 3.8)
project(ros2_controller)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# Dependencys
find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(std_msgs REQUIRED)

# unsere Executable hinzufügen
add_executable(controller_node src/controller_node.cpp)
ament_target_dependencies(controller_node
  rclcpp
  std_msgs
)

# Executables installieren
install(TARGETS controller_node
  DESTINATION lib/${PROJECT_NAME}
)

# festlegen, dass wir ament nutzen
ament_package()

