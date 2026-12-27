add_library(genetic genetic_solver.cpp operators.cpp)
target_link_libraries(genetic PUBLIC jigsaw_core)
