#!/bin/bash
# Run all MANET video streaming simulation combinations
# Usage: bash scratch/run-all.sh

set -e

PYTHON="python3.11"
SUMMARY_FILE="manet-video-streaming-summary.csv"

rm -f "$SUMMARY_FILE"

echo "============================================"
echo " MANET Video Streaming - Full Simulation Run"
echo "============================================"
echo ""

PROTOCOLS=("AODV" "OLSR")
MOBILITIES=("GaussMarkov" "RandomWaypoint")

for proto in "${PROTOCOLS[@]}"; do
    for mob in "${MOBILITIES[@]}"; do
        CSV_FILE="manet-vs-${proto}-${mob}.csv"
        echo ">>> Running: ${proto} + ${mob}"
        echo "    CSV: ${CSV_FILE}"
        $PYTHON ns3 run "scratch/manet-video-streaming \
            --protocol=${proto} \
            --mobility=${mob} \
            --csv=${CSV_FILE} \
            --summary=${SUMMARY_FILE}"
        echo "    Done."
        echo ""
    done
done

echo "============================================"
echo " All simulations completed."
echo " Summary: ${SUMMARY_FILE}"
echo "============================================"
echo ""

if [ -f "$SUMMARY_FILE" ]; then
    echo "Results:"
    column -t -s',' "$SUMMARY_FILE"
fi
