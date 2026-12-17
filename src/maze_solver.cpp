#include "maze_solver.hpp"

#include <algorithm>
#include <array>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <utility>

namespace {

std::string displayCell(char cell) {
    switch (cell) {
        case '#': return "##";
        case '.': return "..";
        case 'S': return "SS";
        case 'G': return "GG";
        case '*': return "**";
        default: return std::string(2, cell);
    }
}

void printBorder(std::size_t columnCount) {
    std::cout << "   +";
    for (std::size_t column = 0; column < columnCount; ++column) {
        std::cout << "--+";
    }
    std::cout << '\n';
}

void printBoard(const std::vector<std::string>& rows) {
    std::size_t columnCount = 0;
    for (const std::string& row : rows) {
        columnCount = std::max(columnCount, row.size());
    }

    std::cout << "    ";
    for (std::size_t column = 0; column < columnCount; ++column) {
        std::cout << std::setw(2) << column << ' ';
    }
    std::cout << '\n';

    printBorder(columnCount);
    for (std::size_t rowIndex = 0; rowIndex < rows.size(); ++rowIndex) {
        std::cout << std::setw(2) << rowIndex << " |";
        for (std::size_t column = 0; column < columnCount; ++column) {
            const char cell = column < rows[rowIndex].size()
                                  ? rows[rowIndex][column]
                                  : ' ';
            std::cout << displayCell(cell) << '|';
        }
        std::cout << '\n';
        printBorder(columnCount);
    }
}

} // namespace

Maze::Maze(std::vector<std::string> rows) : rows_(std::move(rows)) {
    if (rows_.empty()) {
        throw std::invalid_argument("A maze must contain at least one row.");
    }
    locateEndpoints();
}

Maze Maze::sample() {
    return Maze({
        "###########",
        "#S#.......#",
        "#.#.#####.#",
        "#.#.....#.#",
        "#.#####.#.#",
        "#.......#G#",
        "###########"
    });
}

bool Maze::inBounds(Coordinate location) const {
    return location.row >= 0 &&
           location.row < static_cast<int>(rows_.size()) &&
           location.column >= 0 &&
           location.column < static_cast<int>(rows_[location.row].size());
}

bool Maze::isOpen(Coordinate location) const {
    return inBounds(location) && rows_[location.row][location.column] != '#';
}

Coordinate Maze::start() const {
    return start_;
}

Coordinate Maze::goal() const {
    return goal_;
}

void Maze::display() const {
    printBoard(rows_);
}

void Maze::displayWithPath(const std::list<Coordinate>& path) const {
    std::vector<std::string> output = rows_;
    for (const Coordinate location : path) {
        if (location == start_ || location == goal_) {
            continue;
        }
        output[location.row][location.column] = '*';
    }

    printBoard(output);
}

const std::vector<std::string>& Maze::rows() const {
    return rows_;
}

void Maze::locateEndpoints() {
    bool foundStart = false;
    bool foundGoal = false;

    for (int row = 0; row < static_cast<int>(rows_.size()); ++row) {
        for (int column = 0;
             column < static_cast<int>(rows_[row].size());
             ++column) {
            if (rows_[row][column] == 'S') {
                start_ = {row, column};
                foundStart = true;
            } else if (rows_[row][column] == 'G') {
                goal_ = {row, column};
                foundGoal = true;
            }
        }
    }

    if (!foundStart || !foundGoal) {
        throw std::invalid_argument("A maze must contain S and G.");
    }
}

MazeGraph::MazeGraph(const Maze& maze) {
    constexpr std::array<Coordinate, 4> directions{{
        {-1, 0}, {1, 0}, {0, -1}, {0, 1}
    }};

    for (int row = 0; row < static_cast<int>(maze.rows().size()); ++row) {
        for (int column = 0;
             column < static_cast<int>(maze.rows()[row].size());
             ++column) {
            const Coordinate location{row, column};
            if (!maze.isOpen(location)) {
                continue;
            }

            std::vector<Coordinate>& connected = adjacency_[location];
            for (const Coordinate direction : directions) {
                const Coordinate neighbor{
                    row + direction.row,
                    column + direction.column
                };
                if (maze.isOpen(neighbor)) {
                    connected.push_back(neighbor);
                }
            }
        }
    }
}

const std::vector<Coordinate>& MazeGraph::neighbors(Coordinate location) const {
    static const std::vector<Coordinate> empty;
    const auto found = adjacency_.find(location);
    return found == adjacency_.end() ? empty : found->second;
}

std::size_t MazeGraph::vertexCount() const {
    return adjacency_.size();
}

bool VisitedHashTable::contains(Coordinate location) const {
    return locations_.find(location) != locations_.end();
}

void VisitedHashTable::insert(Coordinate location) {
    locations_.insert(location);
}

std::size_t VisitedHashTable::size() const {
    return locations_.size();
}

void PathHistory::add(Coordinate location) {
    locations_.push_back(location);
}

void PathHistory::clear() {
    locations_.clear();
}

std::size_t PathHistory::size() const {
    return locations_.size();
}

PathTree::PathTree(Coordinate rootLocation)
    : root_(std::make_unique<Node>()), nodeCount_(1) {
    root_->location = rootLocation;
}

PathTree::Node& PathTree::root() {
    return *root_;
}

PathTree::Node& PathTree::addChild(Node& parent, Coordinate location) {
    parent.children.push_back(std::make_unique<Node>());
    parent.children.back()->location = location;
    ++nodeCount_;
    return *parent.children.back();
}

std::size_t PathTree::nodeCount() const {
    return nodeCount_;
}

SearchResult MazeSearch::breadthFirst(const MazeGraph& graph,
                                      Coordinate start,
                                      Coordinate goal) const {
    SearchResult result;
    std::queue<Coordinate> pending;
    VisitedHashTable visited;
    std::unordered_map<Coordinate, Coordinate, CoordinateHash> previous;

    pending.push(start);
    visited.insert(start);

    while (!pending.empty()) {
        const Coordinate current = pending.front();
        pending.pop();
        ++result.exploredCount;

        if (current == goal) {
            result.found = true;
            break;
        }

        for (const Coordinate neighbor : graph.neighbors(current)) {
            if (visited.contains(neighbor)) {
                continue;
            }
            visited.insert(neighbor);
            previous[neighbor] = current;
            pending.push(neighbor);
        }
    }

    if (!result.found) {
        return result;
    }

    for (Coordinate current = goal;; current = previous.at(current)) {
        result.path.push_front(current);
        if (current == start) {
            break;
        }
    }

    return result;
}

SearchResult MazeSearch::depthFirst(const MazeGraph& graph,
                                    Coordinate start,
                                    Coordinate goal) const {
    SearchResult result;
    std::stack<Coordinate> pending;
    VisitedHashTable visited;
    std::unordered_map<Coordinate, Coordinate, CoordinateHash> previous;

    pending.push(start);
    visited.insert(start);

    while (!pending.empty()) {
        const Coordinate current = pending.top();
        pending.pop();
        ++result.exploredCount;

        if (current == goal) {
            result.found = true;
            break;
        }

        for (const Coordinate neighbor : graph.neighbors(current)) {
            if (visited.contains(neighbor)) {
                continue;
            }
            visited.insert(neighbor);
            previous[neighbor] = current;
            pending.push(neighbor);
        }
    }

    if (!result.found) {
        return result;
    }

    for (Coordinate current = goal;; current = previous.at(current)) {
        result.path.push_front(current);
        if (current == start) {
            break;
        }
    }

    return result;
}

MazeExplorer::MazeExplorer(Maze maze)
    : maze_(std::move(maze)),
      graph_(maze_),
      searchTree_(maze_.start()) {}

void MazeExplorer::showBoard() const {
    maze_.display();
}

void MazeExplorer::showPath(const std::list<Coordinate>& path) const {
    maze_.displayWithPath(path);
}

SearchResult MazeExplorer::solveWithBreadthFirstSearch() {
    SearchResult result = MazeSearch{}.breadthFirst(
        graph_, maze_.start(), maze_.goal());
    routeHistory_.clear();
    for (const Coordinate location : result.path) {
        routeHistory_.add(location);
    }
    return result;
}

SearchResult MazeExplorer::solveWithDepthFirstSearch() {
    SearchResult result = MazeSearch{}.depthFirst(
        graph_, maze_.start(), maze_.goal());
    routeHistory_.clear();
    for (const Coordinate location : result.path) {
        routeHistory_.add(location);
    }
    return result;
}
