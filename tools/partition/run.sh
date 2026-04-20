#!/bin/bash

GRAPH_FILE=$1
shift

RANKS=2
OUT_FILE="outputs/part.json"

while [[ $# -gt 0 ]]; do
  case $1 in
    --ranks)
      RANKS="$2"
      shift 2
      ;;
    --out)
      OUT_FILE="$2"
      shift 2
      ;;
    *)
      shift
      ;;
  esac
done

if [ -z "$GRAPH_FILE" ]; then
  echo "Usage: ./tools/partition/run.sh outputs/graph.json --ranks 2 --out outputs/part.json"
  exit 1
fi

python3 - <<PY
import json

graph_file = "$GRAPH_FILE"
out_file = "$OUT_FILE"
ranks = int("$RANKS")

with open(graph_file, "r") as f:
    data = json.load(f)

nodes = data["nodes"]
node_count = len(nodes)

owner_map = {}
for i, node in enumerate(nodes):
    owner = (i * ranks) // node_count
    owner_map[str(node)] = owner

result = {
    "ranks": ranks,
    "owner_map": owner_map
}

with open(out_file, "w") as f:
    json.dump(result, f, indent=2)

print(f"Wrote partition to {out_file}")
PY