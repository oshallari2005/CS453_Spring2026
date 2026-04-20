# MPI Distributed Algorithms Report

## Overview / Approach

This project implements a distributed graph processing system using MPI. The overall idea is to simulate how graph algorithms operate in a distributed environment by partitioning a graph across multiple MPI ranks.

Each rank is responsible for a subset of nodes and communicates with other ranks to perform global computations. The system supports two main algorithms: leader election and distributed shortest path computation using Dijkstra’s algorithm.

The goal is to demonstrate how distributed systems coordinate to solve graph problems efficiently using message passing.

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

## Implementation Details

The system reads graph and partition data from JSON files and distributes work across MPI processes.

- Each rank loads the full graph but only processes its assigned nodes  
- Communication between ranks is done using MPI primitives  
- Leader election uses `MPI_Allreduce` to compute a global maximum  
- Dijkstra uses a round-based approach where:
  - each rank relaxes edges locally  
  - distances are synchronized using `MPI_Allreduce`  
  - the algorithm terminates when no updates occur  

This design ensures correctness while keeping the implementation simple and synchronized.

---

## Leader Election

### Algorithm

- Each node initially holds its own ID  
- `MPI_Allreduce` is used to compute the global maximum  
- All nodes agree on the maximum node ID  

### Expected Results

We expect leader election to complete in a single iteration because it relies on a global reduction operation.

### Actual Results

- Graph 1 → leader = 4  
- Graph 2 → leader = 6  

This matches expectations, as the algorithm efficiently computes the maximum node ID across all ranks.

---

## Distributed Dijkstra

### Algorithm

- Each rank maintains distances for its assigned nodes  
- Distances are initialized to infinity except the source node  
- Each iteration:
  - Relax edges locally  
  - Synchronize distances using `MPI_Allreduce`  
- Algorithm stops when no updates occur  

### Expected Results

We expect Dijkstra to take multiple iterations depending on the graph structure. Larger graphs or graphs with longer paths should require more rounds.

### Actual Results

#### Graph 1 (Small)

- Iterations: 3  
- Distances:
  - 0 = 0  
  - 1 = 2  
  - 2 = 2  
  - 3 = 5  
  - 4 = 13  

#### Graph 2 (Medium)

- Iterations: 4  
- Distances:
  - 0 = 0  
  - 1 = 15  
  - 2 = 30  
  - 3 = 20  
  - 4 = 7  
  - 5 = 9  
  - 6 = 3  

The results confirm the hypothesis that larger graphs require more iterations.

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

## Experimental Hypothesis

We hypothesized that increasing graph size would increase runtime, number of iterations, and communication cost. We also expected Dijkstra to require more communication rounds than leader election due to repeated distance updates.

---

## Insights and Design Decisions

- `MPI_Allreduce` was chosen for leader election because it efficiently computes a global value across all ranks  
- A synchronous round-based Dijkstra was used for simplicity and correctness  
- Partitioning nodes contiguously simplifies ownership and communication  
- Debugging MPI synchronization was one of the main challenges  
- Ensuring correct distance propagation required careful global updates  

---

## Assumptions

- Graph is connected  
- Edge weights are positive  
- Node IDs are unique integers  
- MPI processes run synchronously  

---

## Challenges

- Parsing JSON graph files correctly  
- Debugging MPI communication behavior  
- Ensuring synchronization across ranks  
- Fixing incorrect distance propagation  

---

## Conclusion

This project successfully demonstrates:

- Graph generation with reproducibility  
- Partitioning across MPI ranks  
- Correct leader election  
- Correct distributed shortest path computation  

It shows how distributed systems can coordinate using MPI to solve graph problems efficiently.