# MPI Distributed Algorithms Report

## Overview
This project implements distributed graph processing using MPI. The system generates a graph, partitions it across ranks, and runs two algorithms:
- Leader Election
- Distributed Dijkstra Shortest Path

---

## Graph Generation
Graphs are generated using a custom tool.

Properties:
- Nodes are labeled from 0 to N-1
- Graph is connected using a base chain structure
- Extra edges are added randomly
- Edge weights are positive (1–20)
- A seed is used for reproducibility

---

## Partitioning Strategy
Nodes are partitioned across MPI ranks using contiguous assignment.

Example (2 ranks, 5 nodes):
- Rank 0 → nodes 0,1,2
- Rank 1 → nodes 3,4

Each node is assigned to exactly one rank.

---

## Leader Election

### Algorithm
- Each node initially holds its own ID
- MPI_Allreduce is used to compute the global maximum
- All nodes agree on the maximum node ID

### Results
- Graph 1 → leader = 4
- Graph 2 → leader = 6

---

## Distributed Dijkstra

### Algorithm
- Each rank maintains distances for its assigned nodes
- Distances are initialized to infinity except the source node
- Each iteration:
  - Relax edges locally
  - Use MPI_Allreduce to synchronize distances
- Algorithm stops when no updates occur

### Correctness
- Works because all edge weights are positive
- Global synchronization ensures consistent distances

---

## Metrics

Metrics collected:
- Runtime (seconds)
- Iterations (rounds)
- Message count
- Bytes sent

### Leader Election
- Iterations: 1
- Messages: 1
- Bytes: 4

### Dijkstra (Graph 1)
- Iterations: 3
- Messages: 6
- Bytes: 72

### Dijkstra (Graph 2)
- Iterations: 4
- Messages: 8
- Bytes: 128

---

## Experiments

### Graph 1 (Small)
- Nodes: 5
- Leader: 4
- Distances:
  - 0 = 0
  - 1 = 2
  - 2 = 2
  - 3 = 5
  - 4 = 13

### Graph 2 (Medium)
- Nodes: 7
- Leader: 6
- Distances:
  - 0 = 0
  - 1 = 15
  - 2 = 30
  - 3 = 20
  - 4 = 7
  - 5 = 9
  - 6 = 3

---

## Assumptions

- Graph is connected
- Edge weights are positive
- Node IDs are unique integers
- MPI processes run synchronously

---

## Challenges

- Parsing JSON graph files correctly
- Debugging MPI behavior
- Ensuring synchronization across ranks
- Fixing incorrect distance propagation

---

## Conclusion

This project successfully:
- Generates graphs with reproducibility
- Partitions nodes across MPI ranks
- Performs correct leader election
- Computes correct shortest paths using distributed Dijkstra

It demonstrates how distributed systems can process graph algorithms using MPI.