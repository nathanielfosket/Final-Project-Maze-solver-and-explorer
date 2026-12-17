# Maze Solver and Explorer

## Problem Statement

Finding an efficient route through a complicated environment can be difficult. A person or robot may need to determine whether a path exists, find the shortest route, or avoid locations that have already been checked.

The program can serve several purposes, including functioning as an educational route-finding tool for students, a planning aid for building designers, an emergency-response training tool, or a way for users to compare search methods in a grid-based environment. It will run entirely in the terminal so that the search process and underlying data structures remain visible.

Maze Solver and Explorer will display a text-based board, convert its walkable locations into a graph, and search for a route from a start location to a goal location. The program will show the board, the route that was found, the number of locations explored, and selected live data-structure information. Users will eventually be able to load or create a maze, choose a search method, and explore the result step by step.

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

## Planned Data Structures

- **List:** Store the final route and route history.
- **Stack:** Perform depth-first search and support backtracking.
- **Queue:** Perform breadth-first search.
- **Hash table:** Quickly record visited locations.
- **Tree:** Store the branching search paths explored from the starting point.
- **Graph:** Represent walkable locations—such as rooms or grid cells—and their connections.

