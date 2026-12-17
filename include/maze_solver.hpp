#ifndef MAZE_SOLVER_HPP
#define MAZE_SOLVER_HPP

#include <cstddef>
#include <functional>
#include <list>
#include <memory>
#include <queue>
#include <stack>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

struct Coordinate {
    int row{};
    int column{};

    bool operator==(const Coordinate& other) const {
        return row == other.row && column == other.column;
    }
};

struct CoordinateHash {
    std::size_t operator()(const Coordinate& coordinate) const noexcept {
        const std::size_t rowHash = std::hash<int>{}(coordinate.row);
        const std::size_t columnHash = std::hash<int>{}(coordinate.column);
        return rowHash ^ (columnHash << 1);
    }
};

class Maze {
public:
    explicit Maze(std::vector<std::string> rows);

    static Maze sample();

    bool inBounds(Coordinate location) const;
    bool isOpen(Coordinate location) const;
    Coordinate start() const;
    Coordinate goal() const;

    void display() const;
    void displayWithPath(const std::list<Coordinate>& path) const;
    const std::vector<std::string>& rows() const;

private:
    std::vector<std::string> rows_;
    Coordinate start_{};
    Coordinate goal_{};

    void locateEndpoints();
};

class MazeGraph {
public:
    explicit MazeGraph(const Maze& maze);

    const std::vector<Coordinate>& neighbors(Coordinate location) const;
    std::size_t vertexCount() const;

private:
    std::unordered_map<Coordinate, std::vector<Coordinate>, CoordinateHash> adjacency_;
};

class VisitedHashTable {
public:
    bool contains(Coordinate location) const;
    void insert(Coordinate location);
    std::size_t size() const;

private:
    std::unordered_set<Coordinate, CoordinateHash> locations_;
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
        std::vector<std::unique_ptr<Node>> children;
    };

    explicit PathTree(Coordinate rootLocation);
    Node& root();
    Node& addChild(Node& parent, Coordinate location);
    std::size_t nodeCount() const;

private:
    std::unique_ptr<Node> root_;
    std::size_t nodeCount_{};
};

struct SearchResult {
    bool found{};
    std::list<Coordinate> path;
    std::size_t exploredCount{};
};

class MazeSearch {
public:
    SearchResult breadthFirst(const MazeGraph& graph,
                              Coordinate start,
                              Coordinate goal) const;

    SearchResult depthFirst(const MazeGraph& graph,
                            Coordinate start,
                            Coordinate goal) const;
};

class MazeExplorer {
public:
    explicit MazeExplorer(Maze maze);

    void showBoard() const;
    void showPath(const std::list<Coordinate>& path) const;
    SearchResult solveWithBreadthFirstSearch();
    SearchResult solveWithDepthFirstSearch();

private:
    Maze maze_;
    MazeGraph graph_;
    PathHistory routeHistory_;
    PathTree searchTree_;
};

#endif
