#ifndef MAZE_SOLVER_HPP
#define MAZE_SOLVER_HPP

#include <cstddef>
#include <functional>
#include <list>
#include <memory>
#include <ostream>
#include <string>
#include <unordered_map>
#include <vector>

struct Coordinate {
    int row{};
    int column{};

    bool operator==(const Coordinate& other) const {
        return row == other.row && column == other.column;
    }
};

struct CoordinateHash {
    std::size_t operator()(const Coordinate& coordinate) const noexcept;
};

class Maze {
public:
    explicit Maze(std::vector<std::string> rows);

    static Maze sample();

    bool inBounds(Coordinate location) const;
    bool isOpen(Coordinate location) const;
    Coordinate start() const;
    Coordinate goal() const;
    const std::vector<std::string>& rows() const;

    void display() const;
    void displayWithPath(const std::list<Coordinate>& path) const;

private:
    std::vector<std::string> rows_;
    Coordinate start_{};
    Coordinate goal_{};

    void validate() const;
    void locateEndpoints();
};

class MazeGraph {
public:
    struct LocationInfo {
        Coordinate location{};
        std::size_t degree{};
    };

    explicit MazeGraph(const Maze& maze);

    const std::vector<Coordinate>& neighbors(Coordinate location) const;
    std::size_t vertexCount() const;
    std::vector<LocationInfo> sortedLocationsByDegree() const;

private:
    std::unordered_map<Coordinate, std::vector<Coordinate>, CoordinateHash> adjacency_;
};

class VisitedHashTable {
public:
    explicit VisitedHashTable(std::size_t initialCapacity = 16);

    bool contains(Coordinate location) const;
    bool insert(Coordinate location);
    void clear();
    std::size_t size() const;

private:
    struct Slot {
        Coordinate location{};
        bool occupied{};
    };

    std::vector<Slot> table_;
    std::size_t size_{};

    std::size_t indexFor(Coordinate location) const;
    void rehash(std::size_t newCapacity);
};

class PathHistory {
public:
    void add(Coordinate location);
    void clear();
    std::size_t size() const;

private:
    std::list<Coordinate> locations_;
};

class PathTree {
public:
    struct Node {
        Coordinate location{};
        Node* parent{};
        std::vector<std::unique_ptr<Node>> children;
    };

    explicit PathTree(Coordinate rootLocation);

    void reset(Coordinate rootLocation);
    Node& root();
    Node& addChild(Node& parent, Coordinate location);
    std::size_t nodeCount() const;
    void print(std::ostream& output, std::size_t maximumNodes = 100) const;

private:
    std::unique_ptr<Node> root_;
    std::size_t nodeCount_{};

    static void printNode(const Node& node,
                          std::ostream& output,
                          std::size_t depth,
                          std::size_t maximumNodes,
                          std::size_t& printedNodes);
};

struct SearchResult {
    bool found{};
    std::list<Coordinate> path;
    std::size_t exploredCount{};
    std::size_t visitedCount{};
    std::size_t maximumPending{};
    std::size_t treeNodeCount{};
};

class MazeSearch {
public:
    SearchResult breadthFirst(const MazeGraph& graph,
                              Coordinate start,
                              Coordinate goal,
                              PathTree& searchTree) const;

    SearchResult depthFirst(const MazeGraph& graph,
                            Coordinate start,
                            Coordinate goal,
                            PathTree& searchTree) const;
};

class MazeExplorer {
public:
    explicit MazeExplorer(Maze maze);

    void loadMaze(Maze maze);
    void showBoard() const;
    void showPath(const std::list<Coordinate>& path) const;
    void showSearchTree(std::size_t maximumNodes = 100) const;
    void showSortedLocations(std::size_t limit = 10) const;
    void showLiveData(const SearchResult& result,
                      const std::string& algorithm) const;

    SearchResult solveWithBreadthFirstSearch();
    SearchResult solveWithDepthFirstSearch();

private:
    Maze maze_;
    MazeGraph graph_;
    PathHistory routeHistory_;
    PathTree searchTree_;
};

#endif
