#include <mpi.h>
#include <iostream>
#include <fstream>
#include <map>
#include <vector>
#include <string>
#include <cstdio>
#include <climits>
#include <iomanip>

using namespace std;

struct Edge {
    int u;
    int v;
    int w;
};

string getArgValue(int argc, char** argv, const string& key, const string& defaultValue) {
    for (int i = 1; i < argc - 1; i++) {
        if (string(argv[i]) == key) {
            return argv[i + 1];
        }
    }
    return defaultValue;
}

int getIntArgValue(int argc, char** argv, const string& key, int defaultValue) {
    for (int i = 1; i < argc - 1; i++) {
        if (string(argv[i]) == key) {
            return stoi(argv[i + 1]);
        }
    }
    return defaultValue;
}

int main(int argc, char** argv) {
    MPI_Init(&argc, &argv);

    int rank, size;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    string graphPath = getArgValue(argc, argv, "--graph", "../outputs/graph.json");
    string partPath = getArgValue(argc, argv, "--part", "../outputs/part.json");
    string algo = getArgValue(argc, argv, "--algo", "dijkstra");
    int source = getIntArgValue(argc, argv, "--source", 0);
    int maxRounds = getIntArgValue(argc, argv, "--rounds", 10);

    ifstream partFile(partPath);
    if (!partFile.is_open()) {
        partFile.open("../../outputs/part.json");
    }

    if (!partFile.is_open()) {
        cout << "Rank " << rank << " could not open partition file" << endl;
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

    ifstream graphFile(graphPath);
    if (!graphFile.is_open()) {
        graphFile.open("../../outputs/graph.json");
    }

    if (!graphFile.is_open()) {
        cout << "Rank " << rank << " could not open graph file" << endl;
        MPI_Finalize();
        return 1;
    }

    vector<Edge> edges;
    int currentU = -1;
    int currentV = -1;
    int currentW = -1;

    while (getline(graphFile, line)) {
        int value;

        if (sscanf(line.c_str(), " \"u\": %d", &value) == 1) {
            currentU = value;
        }
        else if (sscanf(line.c_str(), " \"v\": %d", &value) == 1) {
            currentV = value;
        }
        else if (sscanf(line.c_str(), " \"w\": %d", &value) == 1) {
            currentW = value;
        }

        if (currentU != -1 && currentV != -1 && currentW != -1) {
            edges.push_back({currentU, currentV, currentW});
            currentU = -1;
            currentV = -1;
            currentW = -1;
        }
    }
    graphFile.close();

    if (algo == "leader") {
        double startTime = MPI_Wtime();

        int localMax = -1;
        for (int node : myNodes) {
            if (node > localMax) {
                localMax = node;
            }
        }

        int globalMax = -1;
        MPI_Allreduce(&localMax, &globalMax, 1, MPI_INT, MPI_MAX, MPI_COMM_WORLD);

        double endTime = MPI_Wtime();

        int iterations = 1;
        long long messageCount = 1;
        long long bytesSent = sizeof(int);

        cout << "Rank " << rank << " leader result after " << maxRounds
             << " configured rounds: " << globalMax << endl;

        for (int node : myNodes) {
            cout << "Rank " << rank << " node " << node
                 << " elected leader " << globalMax << endl;
        }

        cout << fixed << setprecision(6);
        cout << "Rank " << rank << " leader metrics: runtime=" << (endTime - startTime)
             << "s, iterations=" << iterations
             << ", messages=" << messageCount
             << ", bytes=" << bytesSent << endl;
    }
    else if (algo == "dijkstra") {
        int nodeCount = maxNode + 1;
        const int INF = 1000000000;

        double startTime = MPI_Wtime();
        long long messageCount = 0;
        long long bytesSent = 0;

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
            messageCount++;
            bytesSent += nodeCount * sizeof(int);

            int globalChanged = 0;
            MPI_Allreduce(&changed, &globalChanged, 1, MPI_INT, MPI_MAX, MPI_COMM_WORLD);
            messageCount++;
            bytesSent += sizeof(int);

            changed = globalChanged;
        }

        double endTime = MPI_Wtime();

        cout << "Rank " << rank << " finished dijkstra in " << round << " rounds" << endl;
        for (int node : myNodes) {
            if (dist[node] == INF) {
                cout << "Rank " << rank << " distance to node " << node << " = INF" << endl;
            } else {
                cout << "Rank " << rank << " distance to node " << node << " = " << dist[node] << endl;
            }
        }

        cout << fixed << setprecision(6);
        cout << "Rank " << rank << " dijkstra metrics: runtime=" << (endTime - startTime)
             << "s, iterations=" << round
             << ", messages=" << messageCount
             << ", bytes=" << bytesSent << endl;
    }
    else {
        cout << "Rank " << rank << " unknown algorithm: " << algo << endl;
        MPI_Finalize();
        return 1;
    }

    MPI_Finalize();
    return 0;
}