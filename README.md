# Conway's Game of Life

A C++ implementation of Conway's Game of Life using Raylib for graphical visualization.

## Compilation

Requires a C++ compiler and Raylib.

```bash
g++ main.cpp -o cgl -lraylib
```

## Usage

```bash
# Fullscreen
./cgl --file pattern.cells --mode fullscreen

# Custom window size
./cgl --file pattern.cells --mode sized 800x600
```
