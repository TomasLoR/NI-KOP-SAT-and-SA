#!/bin/bash

# check if dataset parameter is provided
if [ $# -eq 0 ]; then
    echo "Usage: $0 <dataset>"
    echo "Example: $0 uf20-91"
    echo "         $0 uf50-218"
    echo "         $0 uf75-325"
    exit 1
fi

DATASET=$1

# start timer
START_TIME=$(date +%s)

# conf
NUM_RUNS=1000
MAX_FLIPS=1000
MAX_TRIES=1 # looped 1000 times
CNF_DIR="data/$DATASET/$DATASET"
GSAT_PROB=0.4
PROBSAT_CM=0 # default 0 in probSAT.c, not used
PROBSAT_CB=2.3
NUM_JOBS=$(nproc)  # Use all available CPU cores

# check if dataset directory exists
if [ ! -d "$CNF_DIR" ]; then
    echo "Error: Dataset directory '$CNF_DIR' does not exist!"
    exit 1
fi

# output files
GSAT_OUTPUT="gsat2_${DATASET}_flips${MAX_FLIPS}.dat"
PROBSAT_OUTPUT="probSAT_${DATASET}_flips${MAX_FLIPS}.dat"

# temporary directories for parallel output
GSAT_TEMP_DIR="temp_gsat2_$$"
PROBSAT_TEMP_DIR="temp_probsat_$$"
mkdir -p "$GSAT_TEMP_DIR" "$PROBSAT_TEMP_DIR"

# count CNF files
NUM_FILES=$(ls $CNF_DIR/*.cnf 2>/dev/null | wc -l)

echo "Dataset: $DATASET"
echo "Processing $NUM_FILES CNF files with $NUM_RUNS runs each..."
echo "Using $NUM_JOBS parallel jobs"
echo ""

# running GSAT2
echo "Running GSAT2..."
export GSAT_PROB MAX_FLIPS NUM_RUNS GSAT_TEMP_DIR
parallel -j $NUM_JOBS '
    temp_file="$GSAT_TEMP_DIR/$(basename {}).out"
    for i in $(seq 1 '$NUM_RUNS'); do
        ./gsat2 -r time -p '$GSAT_PROB' -i '$MAX_FLIPS' {} 2>&1 | head -1 >> "$temp_file"
    done
' ::: $CNF_DIR/*.cnf 2>/dev/null
cat "$GSAT_TEMP_DIR"/*.out > "$GSAT_OUTPUT"
rm -rf "$GSAT_TEMP_DIR"
echo "GSAT2 completed -> $GSAT_OUTPUT"

# running probSAT and parsing output
echo "Running probSAT..."
export MAX_FLIPS PROBSAT_CM PROBSAT_CB NUM_RUNS PROBSAT_TEMP_DIR MAX_TRIES
parallel -j $NUM_JOBS '
    temp_file="$PROBSAT_TEMP_DIR/$(basename {}).out"
    for i in $(seq 1 '$NUM_RUNS'); do
        SEED=$(date +%s%N)
        output=$(./probSAT -m '$MAX_FLIPS' --cb '$PROBSAT_CB' --runs '$MAX_TRIES' {} $SEED 2>&1)
        numFlips=$(echo "$output" | grep "^c numFlips" | awk -F: "{print \$2}" | awk "{print \$1}")
        maxFlips=$(echo "$output" | grep "^c maxFlips" | awk -F: "{print \$2}" | awk "{print \$1}")
        totalClauses=$(echo "$output" | grep "^c number of clauses" | awk -F: "{print \$2}" | awk "{print \$1}")
        if echo "$output" | grep -q "s SATISFIABLE"; then
            satClauses=$totalClauses
        else
            unsat=$(echo "$output" | grep -o "best([^)]*)" | grep -o "[0-9]\+")
            satClauses=$(( totalClauses - unsat ))
        fi

        echo "$numFlips $maxFlips $satClauses $totalClauses" >> "$temp_file"
    done
' ::: $CNF_DIR/*.cnf 2>/dev/null
cat "$PROBSAT_TEMP_DIR"/*.out > "$PROBSAT_OUTPUT"
rm -rf "$PROBSAT_TEMP_DIR"
echo "probSAT completed -> $PROBSAT_OUTPUT"
echo ""

# calculate elapsed time
END_TIME=$(date +%s)
ELAPSED=$((END_TIME - START_TIME))
HOURS=$((ELAPSED / 3600))
MINUTES=$(((ELAPSED % 3600) / 60))
SECONDS=$((ELAPSED % 60))

echo "ALL Done"
printf "Total time: %02d:%02d:%02d\n" $HOURS $MINUTES $SECONDS
