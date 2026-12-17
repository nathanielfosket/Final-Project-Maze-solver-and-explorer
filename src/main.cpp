#include "maze_solver.hpp"

#include <iostream>

int main() {
    MazeExplorer explorer(Maze::sample());

    std::cout << "Maze Solver and Explorer\n\n";
    std::cout << "--- SIMPLE TEST MAZE ---\n";
    explorer.showBoard();

    const SearchResult result = explorer.solveWithBreadthFirstSearch();

    std::cout << "\n--- BREADTH-FIRST SEARCH RESULT ---\n";
    if (!result.found) {
        std::cout << "No route was found.\n";
        return 0;
    }

    std::cout << "Route found in " << result.path.size()
              << " locations after exploring " << result.exploredCount
              << " locations.\n\n";

    std::cout << "\n--- MAZE WITH ROUTE ---\n";
    explorer.showPath(result.path);

    return 0;
}
