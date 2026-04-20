#!/bin/bash

CONFIG_FILE=$1
OUT_FILE=$2

if [ -z "$CONFIG_FILE" ] || [ -z "$OUT_FILE" ]; then
  echo "Usage: ./tools/graph_export/run.sh configs/small.conf outputs/graph.json"
  exit 1
fi

python3 - <<PY
import json
import random

config_file = "$CONFIG_FILE"
out_file = "$OUT_FILE"

config = {}
with open(config_file, "r") as f:
    for line in f:
        line = line.strip()
        if not line or line.startswith("#"):
            continue
        key, value = line.split("=")
        config[key.strip()] = int(value.strip())

n = config.get("nodes", 5)
seed = config.get("seed", 123)

random.seed(seed)

nodes = list(range(n))
edges = []

for i in range(n - 1):
    w = random.randint(1, 20)
    edges.append({"u": i, "v": i + 1, "w": w})

extra_edges = config.get("extra_edges", 0)
added = 0
while added < extra_edges:
    u = random.randint(0, n - 1)
    v = random.randint(0, n - 1)
    if u == v:
        continue
    if u > v:
        u, v = v, u

    exists = False
    for e in edges:
        if e["u"] == u and e["v"] == v:
            exists = True
            break

    if exists:
        continue

    w = random.randint(1, 20)
    edges.append({"u": u, "v": v, "w": w})
    added += 1

graph = {
    "seed": seed,
    "nodes": nodes,
    "edges": edges
}

with open(out_file, "w") as f:
    json.dump(graph, f, indent=2)

print(f"Wrote graph to {out_file} with seed {seed}")
PY