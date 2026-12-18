# Maze Solver and Explorer

## Problem Statement

Finding an efficient route through a complicated environment can be difficult. A person or robot may need to determine whether a path exists, find the shortest route, or avoid locations that have already been checked.

The program can serve several purposes, including functioning as an educational route-finding tool for students, a planning aid for building designers, an emergency-response training tool, or a way for users to compare search methods in a grid-based environment. It will run entirely in the terminal so that the search process and underlying data structures remain visible.

Maze Solver and Explorer displays a text-based board, converts its walkable locations into a graph, and searches for a route from a start location to a goal location. It shows the board, the route that was found, the number of locations explored, and live data-structure information.

## Features

- Display a formatted maze with row and column coordinates.
- Solve the maze with breadth-first search.
- Solve the maze with depth-first search and stack-based backtracking.
- Display the search tree created during a search.
- Display graph locations sorted by the number of open neighbors.
- Create a custom maze from terminal input.
- Reject invalid maze dimensions, characters, or missing start/goal locations.
- Run seven built-in tests covering searching, sorting, hashing, trees, and error handling.

## Build Instructions

From the project folder, compile the program with:

```bash
g++ -std=c++17 -Wall -Wextra -pedantic src/main.cpp src/maze_solver.cpp -Iinclude -o maze_solver
```

On Windows PowerShell, run the program with:

```powershell
.\maze_solver.exe
```

On Linux or macOS, run the program with:

```bash
./maze_solver
```

## Usage

After starting the program, choose an option from the menu:

1. Display the current maze
2. Solve with breadth-first search
3. Solve with depth-first search
4. Display the search tree
5. Display sorted graph locations
6. Create a custom maze
7. Run built-in tests
0. Exit

Custom mazes use these characters:

- `#` - wall
- `.` - open location
- `S` - starting location
- `G` - goal location

The maze must be rectangular and contain exactly one `S` and one `G`.

## Data Structures and Algorithms

- **List:** Stores the final route and route history.
- **Stack:** Performs depth-first search and supports backtracking.
- **Queue:** Performs breadth-first search.
- **Hash table:** Quickly records visited locations using open addressing and linear probing.
- **Tree:** Stores the branching search paths explored from the starting point.
- **Graph:** Represents walkable locations and their connections.
- **Insertion sort:** Sorts open graph locations by the number of connections they have.

## Project Files

```text
include/maze_solver.hpp  - Class and data-structure declarations
src/maze_solver.cpp      - Maze, graph, search, tree, hash-table, and sorting implementations
src/main.cpp             - Menu, custom input, built-in tests, and program entry point
```