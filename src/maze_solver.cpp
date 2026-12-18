#include "maze_solver.hpp"

#include <algorithm>
#include <array>
#include <iomanip>
#include <iostream>
#include <queue>
#include <stack>
#include <stdexcept>
#include <unordered_map>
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

std::string coordinateText(Coordinate location) {
    return "(" + std::to_string(location.row) + "," +
           std::to_string(location.column) + ")";
}

std::list<Coordinate> buildPath(
    Coordinate start,
    Coordinate goal,
    const std::unordered_map<Coordinate, Coordinate, CoordinateHash>& previous) {
    std::list<Coordinate> path;
    for (Coordinate current = goal;; current = previous.at(current)) {
        path.push_front(current);
        if (current == start) {
            break;
        }
    }
    return path;
}

bool comesBefore(const MazeGraph::LocationInfo& left,
                 const MazeGraph::LocationInfo& right) {
    if (left.degree != right.degree) {
        return left.degree > right.degree;
    }
    if (left.location.row != right.location.row) {
        return left.location.row < right.location.row;
    }
    return left.location.column < right.location.column;
}

} // namespace

std::size_t CoordinateHash::operator()(const Coordinate& coordinate) const noexcept {
    const std::size_t rowHash = std::hash<int>{}(coordinate.row);
    const std::size_t columnHash = std::hash<int>{}(coordinate.column);
    return rowHash ^ (columnHash << 1);
}

Maze::Maze(std::vector<std::string> rows) : rows_(std::move(rows)) {
    validate();
    locateEndpoints();
}

Maze Maze::sample() {
    return Maze({
        "###############",
        "#S....#.......#",
        "#.###.#.#####.#",
        "#...#.#.....#.#",
        "###.#.#####.#.#",
        "#...#.....#.#G#",
        "#.#########.#.#",
        "#...........#.#",
        "###############"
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

const std::vector<std::string>& Maze::rows() const {
    return rows_;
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

void Maze::validate() const {
    if (rows_.empty() || rows_[0].empty()) {
        throw std::invalid_argument("The maze cannot be empty.");
    }

    const std::size_t expectedWidth = rows_[0].size();
    const std::string validCharacters = "#.SG";
    int startCount = 0;
    int goalCount = 0;

    for (const std::string& row : rows_) {
        if (row.size() != expectedWidth) {
            throw std::invalid_argument("Every maze row must have the same width.");
        }

        for (const char cell : row) {
            if (validCharacters.find(cell) == std::string::npos) {
                throw std::invalid_argument(
                    "Maze cells may only contain #, ., S, or G.");
            }
            if (cell == 'S') {
                ++startCount;
            } else if (cell == 'G') {
                ++goalCount;
            }
        }
    }

    if (startCount != 1 || goalCount != 1) {
        throw std::invalid_argument(
            "A maze must contain exactly one S and exactly one G.");
    }
}

void Maze::locateEndpoints() {
    for (int row = 0; row < static_cast<int>(rows_.size()); ++row) {
        for (int column = 0;
             column < static_cast<int>(rows_[row].size());
             ++column) {
            if (rows_[row][column] == 'S') {
                start_ = {row, column};
            } else if (rows_[row][column] == 'G') {
                goal_ = {row, column};
            }
        }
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

std::vector<MazeGraph::LocationInfo> MazeGraph::sortedLocationsByDegree() const {
    std::vector<LocationInfo> sorted;

    // Insertion sort: highest-degree locations appear first.
    for (const auto& entry : adjacency_) {
        const LocationInfo candidate{entry.first, entry.second.size()};
        auto insertPosition = sorted.begin();
        while (insertPosition != sorted.end() &&
               !comesBefore(candidate, *insertPosition)) {
            ++insertPosition;
        }
        sorted.insert(insertPosition, candidate);
    }
    return sorted;
}

VisitedHashTable::VisitedHashTable(std::size_t initialCapacity)
    : table_(std::max<std::size_t>(8, initialCapacity)) {}

std::size_t VisitedHashTable::indexFor(Coordinate location) const {
    return CoordinateHash{}(location) % table_.size();
}

bool VisitedHashTable::contains(Coordinate location) const {
    std::size_t index = indexFor(location);
    for (std::size_t probes = 0; probes < table_.size(); ++probes) {
        const Slot& slot = table_[index];
        if (!slot.occupied) {
            return false;
        }
        if (slot.location == location) {
            return true;
        }
        index = (index + 1) % table_.size();
    }
    return false;
}

bool VisitedHashTable::insert(Coordinate location) {
    if (contains(location)) {
        return false;
    }

    if ((size_ + 1) * 10 >= table_.size() * 7) {
        rehash(table_.size() * 2);
    }

    std::size_t index = indexFor(location);
    while (table_[index].occupied) {
        index = (index + 1) % table_.size();
    }
    table_[index] = {location, true};
    ++size_;
    return true;
}

void VisitedHashTable::clear() {
    for (Slot& slot : table_) {
        slot.occupied = false;
    }
    size_ = 0;
}

std::size_t VisitedHashTable::size() const {
    return size_;
}

void VisitedHashTable::rehash(std::size_t newCapacity) {
    std::vector<Slot> oldTable = std::move(table_);
    table_.assign(std::max<std::size_t>(8, newCapacity), Slot{});
    size_ = 0;

    for (const Slot& slot : oldTable) {
        if (slot.occupied) {
            insert(slot.location);
        }
    }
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

PathTree::PathTree(Coordinate rootLocation) {
    reset(rootLocation);
}

void PathTree::reset(Coordinate rootLocation) {
    root_ = std::make_unique<Node>();
    root_->location = rootLocation;
    root_->parent = nullptr;
    nodeCount_ = 1;
}

PathTree::Node& PathTree::root() {
    return *root_;
}

PathTree::Node& PathTree::addChild(Node& parent, Coordinate location) {
    auto child = std::make_unique<Node>();
    child->location = location;
    child->parent = &parent;
    parent.children.push_back(std::move(child));
    ++nodeCount_;
    return *parent.children.back();
}

std::size_t PathTree::nodeCount() const {
    return nodeCount_;
}

void PathTree::print(std::ostream& output, std::size_t maximumNodes) const {
    std::size_t printedNodes = 0;
    printNode(*root_, output, 0, maximumNodes, printedNodes);
    if (printedNodes >= maximumNodes && nodeCount_ > maximumNodes) {
        output << "... tree output truncated after " << maximumNodes
               << " nodes ...\n";
    }
}

void PathTree::printNode(const Node& node,
                         std::ostream& output,
                         std::size_t depth,
                         std::size_t maximumNodes,
                         std::size_t& printedNodes) {
    if (printedNodes >= maximumNodes) {
        return;
    }

    output << std::string(depth * 2, ' ') << "- "
           << coordinateText(node.location) << '\n';
    ++printedNodes;

    for (const std::unique_ptr<Node>& child : node.children) {
        printNode(*child, output, depth + 1, maximumNodes, printedNodes);
    }
}

SearchResult MazeSearch::breadthFirst(const MazeGraph& graph,
                                      Coordinate start,
                                      Coordinate goal,
                                      PathTree& searchTree) const {
    SearchResult result;
    std::queue<Coordinate> pending;
    VisitedHashTable visited;
    std::unordered_map<Coordinate, Coordinate, CoordinateHash> previous;
    std::unordered_map<Coordinate, PathTree::Node*, CoordinateHash> treeNodes;

    pending.push(start);
    visited.insert(start);
    treeNodes[start] = &searchTree.root();

    while (!pending.empty()) {
        result.maximumPending = std::max(result.maximumPending, pending.size());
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
            PathTree::Node& child = searchTree.addChild(
                *treeNodes.at(current), neighbor);
            treeNodes[neighbor] = &child;
            pending.push(neighbor);
        }
    }

    result.visitedCount = visited.size();
    result.treeNodeCount = searchTree.nodeCount();
    if (result.found) {
        result.path = buildPath(start, goal, previous);
    }
    return result;
}

SearchResult MazeSearch::depthFirst(const MazeGraph& graph,
                                    Coordinate start,
                                    Coordinate goal,
                                    PathTree& searchTree) const {
    SearchResult result;
    std::stack<Coordinate> pending;
    VisitedHashTable visited;
    std::unordered_map<Coordinate, Coordinate, CoordinateHash> previous;
    std::unordered_map<Coordinate, PathTree::Node*, CoordinateHash> treeNodes;

    pending.push(start);
    visited.insert(start);
    treeNodes[start] = &searchTree.root();

    while (!pending.empty()) {
        result.maximumPending = std::max(result.maximumPending, pending.size());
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
            PathTree::Node& child = searchTree.addChild(
                *treeNodes.at(current), neighbor);
            treeNodes[neighbor] = &child;
            pending.push(neighbor);
        }
    }

    result.visitedCount = visited.size();
    result.treeNodeCount = searchTree.nodeCount();
    if (result.found) {
        result.path = buildPath(start, goal, previous);
    }
    return result;
}

MazeExplorer::MazeExplorer(Maze maze)
    : maze_(std::move(maze)),
      graph_(maze_),
      searchTree_(maze_.start()) {}

void MazeExplorer::loadMaze(Maze maze) {
    maze_ = std::move(maze);
    graph_ = MazeGraph(maze_);
    routeHistory_.clear();
    searchTree_.reset(maze_.start());
}

void MazeExplorer::showBoard() const {
    maze_.display();
}

void MazeExplorer::showPath(const std::list<Coordinate>& path) const {
    maze_.displayWithPath(path);
}

void MazeExplorer::showSearchTree(std::size_t maximumNodes) const {
    std::cout << "\n--- SEARCH TREE ---\n";
    searchTree_.print(std::cout, maximumNodes);
}

void MazeExplorer::showSortedLocations(std::size_t limit) const {
    const std::vector<MazeGraph::LocationInfo> locations =
        graph_.sortedLocationsByDegree();
    const std::size_t amount = std::min(limit, locations.size());

    std::cout << "\n--- MOST CONNECTED LOCATIONS ---\n";
    std::cout << "Sorted with insertion sort by number of open neighbors.\n";
    for (std::size_t index = 0; index < amount; ++index) {
        const auto& location = locations[index];
        std::cout << std::setw(2) << index + 1 << ". "
                  << coordinateText(location.location) << " - "
                  << location.degree << " connections\n";
    }
}

void MazeExplorer::showLiveData(const SearchResult& result,
                                const std::string& algorithm) const {
    std::cout << "\n--- LIVE DATA STRUCTURES ---\n";
    std::cout << "Algorithm: " << algorithm << '\n';
    std::cout << "List route entries: " << result.path.size() << '\n';
    std::cout << "Stack/queue maximum pending: " << result.maximumPending << '\n';
    std::cout << "Hash table visited locations: " << result.visitedCount << '\n';
    std::cout << "Tree nodes created: " << result.treeNodeCount << '\n';
    std::cout << "Graph walkable locations: " << graph_.vertexCount() << '\n';
    std::cout << "Route history entries: " << routeHistory_.size() << '\n';
}

SearchResult MazeExplorer::solveWithBreadthFirstSearch() {
    searchTree_.reset(maze_.start());
    routeHistory_.clear();
    SearchResult result = MazeSearch{}.breadthFirst(
        graph_, maze_.start(), maze_.goal(), searchTree_);
    for (const Coordinate location : result.path) {
        routeHistory_.add(location);
    }
    return result;
}

SearchResult MazeExplorer::solveWithDepthFirstSearch() {
    searchTree_.reset(maze_.start());
    routeHistory_.clear();
    SearchResult result = MazeSearch{}.depthFirst(
        graph_, maze_.start(), maze_.goal(), searchTree_);
    for (const Coordinate location : result.path) {
        routeHistory_.add(location);
    }
    return result;
}
