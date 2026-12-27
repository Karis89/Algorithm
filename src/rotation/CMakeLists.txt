add_library(rotation oriented_puzzle.cpp edge_matrix.cpp greedy.cpp genetic.cpp
                     operators.cpp crossover.cpp metrics.cpp)
target_link_libraries(rotation PUBLIC jigsaw_core)
