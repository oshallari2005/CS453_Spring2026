#include <mpi.h>
#include <iostream>
#include <fstream>
#include <map>
#include <vector>
#include <string>
#include <cstdio>

using namespace std;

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
        cout.flush();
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

    cout << "Rank " << rank << " loaded owner map with "
         << owner.size() << " entries" << endl;
    cout.flush();

    vector<int> myNodes;
    for (auto &p : owner) {
        if (p.second == rank) {
            myNodes.push_back(p.first);
        }
    }

    cout << "Rank " << rank << " owns nodes: ";
    for (int node : myNodes) {
        cout << node << " ";
    }
    cout << endl;
    cout.flush();

    int localMax = -1;
    for (int node : myNodes) {
        if (node > localMax) {
            localMax = node;
        }
    }

    cout << "Rank " << rank << " local max = " << localMax << endl;
    cout.flush();

    int globalMax = -1;
    MPI_Allreduce(&localMax, &globalMax, 1, MPI_INT, MPI_MAX, MPI_COMM_WORLD);

    cout << "Rank " << rank << " global max = " << globalMax << endl;
    cout.flush();

    for (int node : myNodes) {
        cout << "Rank " << rank << " node " << node
             << " elected leader " << globalMax << endl;
    }
    cout.flush();

    MPI_Finalize();
    return 0;
}