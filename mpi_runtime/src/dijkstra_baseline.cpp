#include <mpi.h>
#include <iostream>
#include <fstream>
#include <map>
#include <vector>
#include <string>
#include <cstdio>
#include <climits>

using namespace std;

struct Edge {
    int u;
    int v;
    int w;
};

int main(int argc, char** argv) {
    MPI_Init(&argc, &argv);

    int rank, size;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    ifstream partFile("../outputs/part.json");
    if (!partFile.is_open()) {
        partFile.open("../../outputs/part.json");
    }

    if (!partFile.is_open()) {
        cout << "Rank " << rank << " could not open part.json" << endl;
        MPI_Finalize();
        return 1;
    }

    map<int, int> owner;
    string line;

    while (getline(partFile, line)) {
        int node, r;
        if (sscanf(line.c_str(), " \"%d\": %d", &node, &r) == 2) {
            owner[node] = r;
        }
    }
    partFile.close();

    vector<int> myNodes;
    int maxNode = -1;
    for (auto &entry : owner) {
        if (entry.second == rank) {
            myNodes.push_back(entry.first);
        }
        if (entry.first > maxNode) {
            maxNode = entry.first;
        }
    }

    ifstream graphFile("../outputs/graph.json");
    if (!graphFile.is_open()) {
        graphFile.open("../../outputs/graph.json");
    }

    if (!graphFile.is_open()) {
        cout << "Rank " << rank << " could not open graph.json" << endl;
        MPI_Finalize();
        return 1;
    }

    vector<Edge> edges;
    while (getline(graphFile, line)) {
        int u, v, w;
        if (sscanf(line.c_str(), " {\"u\": %d, \"v\": %d, \"w\": %d},", &u, &v, &w) == 3 ||
            sscanf(line.c_str(), " {\"u\": %d, \"v\": %d, \"w\": %d}", &u, &v, &w) == 3) {
            edges.push_back({u, v, w});
        }
    }
    graphFile.close();

    int nodeCount = maxNode + 1;
    const int INF = 1000000000;
    int source = 0;

    vector<int> dist(nodeCount, INF);

    if (owner.count(source) && owner[source] == rank) {
        dist[source] = 0;
    }

    int changed = 1;
    int round = 0;

    while (changed) {
        round++;

        vector<int> localDist = dist;
        changed = 0;

        for (const auto &edge : edges) {
            if (owner[edge.u] == rank && dist[edge.u] != INF) {
                if (dist[edge.u] + edge.w < localDist[edge.v]) {
                    localDist[edge.v] = dist[edge.u] + edge.w;
                    changed = 1;
                }
            }

            if (owner[edge.v] == rank && dist[edge.v] != INF) {
                if (dist[edge.v] + edge.w < localDist[edge.u]) {
                    localDist[edge.u] = dist[edge.v] + edge.w;
                    changed = 1;
                }
            }
        }

        MPI_Allreduce(localDist.data(), dist.data(), nodeCount, MPI_INT, MPI_MIN, MPI_COMM_WORLD);

        int globalChanged = 0;
        MPI_Allreduce(&changed, &globalChanged, 1, MPI_INT, MPI_MAX, MPI_COMM_WORLD);
        changed = globalChanged;
    }

    cout << "Rank " << rank << " finished in " << round << " rounds" << endl;
    for (int node : myNodes) {
        if (dist[node] == INF) {
            cout << "Rank " << rank << " distance to node " << node << " = INF" << endl;
        } else {
            cout << "Rank " << rank << " distance to node " << node << " = " << dist[node] << endl;
        }
    }

    MPI_Finalize();
    return 0;
}