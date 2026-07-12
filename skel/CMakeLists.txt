cmake_minimum_required(VERSION 3.18)
project(skel LANGUAGES CXX)

# Dogfoods the modern consumption path decided in t.08: find the installed
# Trescone package and link its namespaced target. Trescone::trescone pulls in
# Tango::Tango (and thus omniORB/zmq/log4tango + C++17) transitively.
find_package(Trescone REQUIRED)

add_executable(skel
  src/skel.cpp
  src/main.cpp)

target_link_libraries(skel PRIVATE Trescone::trescone)
