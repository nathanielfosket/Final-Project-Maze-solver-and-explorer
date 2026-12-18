#include "maze_solver.hpp"

#include <iostream>
#include <limits>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace {

int readInteger(const std::string& prompt, int minimum, int maximum) {
    while (true) {
        std::cout << prompt;
        int value{};
        if (std::cin >> value && value >= minimum && value <= maximum) {
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            return value;
        }

        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Please enter a number from " << minimum << " to "
                  << maximum << ".\n";
    }
}

void printMenu() {
    std::cout << "\n================ MAZE SOLVER ================\n"
              << "1. Display current maze\n"
              << "2. Solve with breadth-first search\n"
              << "3. Solve with depth-first search\n"
              << "4. Display the search tree\n"
              << "5. Display sorted graph locations\n"
              << "6. Create a custom maze\n"
              << "7. Run built-in tests\n"
              << "0. Exit\n"
              << "==============================================\n";
}

void displaySearchResult(MazeExplorer& explorer,
                         const SearchResult& result,
                         const std::string& algorithm) {
    std::cout << "\n--- " << algorithm << " RESULT ---\n";
    if (!result.found) {
        std::cout << "No route was found.\n";
    } else {
        std::cout << "Route found in " << result.path.size()
                  << " locations after exploring " << result.exploredCount
                  << " locations.\n";
        explorer.showPath(result.path);
    }
    explorer.showLiveData(result, algorithm);
}

std::optional<Maze> readCustomMaze() {
    const int rowCount = readInteger("Number of rows (3-30): ", 3, 30);
    const int columnCount = readInteger("Number of columns (3-60): ", 3, 60);

    std::vector<std::string> rows;
    rows.reserve(static_cast<std::size_t>(rowCount));

    std::cout << "Enter each row using # for walls, . for open cells, S for "
              << "start, and G for goal.\n";
    for (int row = 0; row < rowCount; ++row) {
        while (true) {
            std::cout << "Row " << row << ": ";
            std::string line;
            std::getline(std::cin, line);
            if (static_cast<int>(line.size()) != columnCount) {
                std::cout << "That row must contain exactly " << columnCount
                          << " characters.\n";
                continue;
            }
            rows.push_back(std::move(line));
            break;
        }
    }

    try {
        return Maze(std::move(rows));
    } catch (const std::invalid_argument& error) {
        std::cout << "The maze was rejected: " << error.what() << '\n';
        return std::nullopt;
    }
}

void runBuiltInTests() {
    int passed = 0;
    int total = 0;
    const auto check = [&passed, &total](bool condition,
                                         const std::string& name) {
        ++total;
        if (condition) {
            ++passed;
            std::cout << "PASS: " << name << '\n';
        } else {
            std::cout << "FAIL: " << name << '\n';
        }
    };

    const Maze sample = Maze::sample();
    const MazeGraph graph(sample);
    MazeSearch search;

    PathTree breadthTree(sample.start());
    const SearchResult breadth = search.breadthFirst(
        graph, sample.start(), sample.goal(), breadthTree);
    check(breadth.found, "breadth-first search finds the goal");
    check(!breadth.path.empty() && breadth.path.front() == sample.start() &&
              breadth.path.back() == sample.goal(),
          "breadth-first route starts at S and ends at G");

    PathTree depthTree(sample.start());
    const SearchResult depth = search.depthFirst(
        graph, sample.start(), sample.goal(), depthTree);
    check(depth.found, "depth-first search finds the goal");
    check(depth.treeNodeCount > 0, "depth-first search builds a search tree");

    VisitedHashTable visited(4);
    for (int index = 0; index < 25; ++index) {
        visited.insert({index, index + 1});
    }
    check(visited.size() == 25 && visited.contains({12, 13}),
          "hash table stores and finds visited locations");

    const std::vector<MazeGraph::LocationInfo> sorted =
        graph.sortedLocationsByDegree();
    bool sortedCorrectly = true;
    for (std::size_t index = 1; index < sorted.size(); ++index) {
        if (sorted[index - 1].degree < sorted[index].degree) {
            sortedCorrectly = false;
            break;
        }
    }
    check(sortedCorrectly, "insertion sort orders locations by degree");

    bool invalidMazeRejected = false;
    try {
        Maze invalid({"#####", "#S..#", "#####"});
    } catch (const std::invalid_argument&) {
        invalidMazeRejected = true;
    }
    check(invalidMazeRejected, "invalid mazes are rejected");

    std::cout << "\nTests passed: " << passed << "/" << total << '\n';
}

} // namespace

int main() {
    try {
        MazeExplorer explorer(Maze::sample());
        std::cout << "Maze Solver and Explorer - C++17\n";
        std::cout << "Use the menu to compare search methods and data structures.\n";

        bool running = true;
        while (running) {
            printMenu();
            const int choice = readInteger("Choose an option: ", 0, 7);

            try {
                switch (choice) {
                    case 1:
                        std::cout << "\n--- CURRENT MAZE ---\n";
                        explorer.showBoard();
                        break;
                    case 2:
                        displaySearchResult(
                            explorer,
                            explorer.solveWithBreadthFirstSearch(),
                            "BREADTH-FIRST SEARCH");
                        break;
                    case 3:
                        displaySearchResult(
                            explorer,
                            explorer.solveWithDepthFirstSearch(),
                            "DEPTH-FIRST SEARCH");
                        break;
                    case 4:
                        explorer.showSearchTree();
                        break;
                    case 5:
                        explorer.showSortedLocations();
                        break;
                    case 6: {
                        std::optional<Maze> customMaze = readCustomMaze();
                        if (customMaze.has_value()) {
                            explorer.loadMaze(std::move(*customMaze));
                            std::cout << "Custom maze loaded successfully.\n";
                        }
                        break;
                    }
                    case 7:
                        std::cout << "\n--- BUILT-IN TESTS ---\n";
                        runBuiltInTests();
                        break;
                    case 0:
                        running = false;
                        std::cout << "Goodbye.\n";
                        break;
                }
            } catch (const std::exception& error) {
                std::cout << "Operation failed: " << error.what() << '\n';
            }
        }
    } catch (const std::exception& error) {
        std::cerr << "Program could not start: " << error.what() << '\n';
        return 1;
    }

    return 0;
}
