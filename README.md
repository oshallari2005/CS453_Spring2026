# NetGameSim to MPI Distributed Algorithms Project

## Overview
This project implements a distributed MPI-based system that:
- Generates a connected weighted graph
- Partitions the graph across MPI ranks
- Runs Leader Election
- Runs Distributed Dijkstra Shortest Paths

---

## Requirements

- CMake 3.10+
- OpenMPI (or MPICH)
- C++11 compiler
- Python3

---

## Build Instructions

mkdir build
cd build
cmake ..
make

---

## End-to-End Example

1. Generate Graph
./tools/graph_export/run.sh configs/small.conf outputs/graph.json

2. Partition Graph
./tools/partition/run.sh outputs/graph.json --ranks 2 --out outputs/part.json

3. Run Leader Election
cd build
mpirun -np 2 ./ngs_mpi --algo leader

4. Run Dijkstra
mpirun -np 2 ./ngs_mpi --algo dijkstra --source 0

---

## Project Structure

tools/
  graph_export/
  partition/

mpi_runtime/
  src/

configs/
  small.conf
  medium.conf

outputs/
  graph.json
  part.json

---

## Design

Graph:
- Nodes are 0 to N-1
- Connected graph
- Positive weights

Partition:
- Nodes split across ranks
- Each node belongs to one rank

Leader Election:
- Uses MPI_Allreduce
- Finds max node ID

Dijkstra:
- Iterative relaxation
- Uses MPI_Allreduce
- Works for positive weights

---

## Metrics

- runtime
- iterations
- messages
- bytes sent

---

## Experiments

Graph 1:
- 5 nodes
- leader = 4

Graph 2:
- 7 nodes
- leader = 6

---

## Assumptions

- Graph is connected
- Positive weights
- Unique node IDs