#!/bin/bash
# ================================================================
# run_benchmark.sh - Chạy benchmark Sequential vs Parallel GA
#
# Usage: ./run_benchmark.sh
# ================================================================

set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_DIR="$(dirname "$SCRIPT_DIR")"
PGA_BUILD="${PROJECT_DIR}/pga-engine/build"
MPI_BUILD="${PROJECT_DIR}/mpi-distributed/build"
RESULTS_DIR="${SCRIPT_DIR}/results"

mkdir -p "$RESULTS_DIR"

echo "╔══════════════════════════════════════════════════════════╗"
echo "║   5G Smart Scheduler - Full Benchmark Suite             ║"
echo "╚══════════════════════════════════════════════════════════╝"
echo ""

# ========================================
# Step 1: Build PGA Engine
# ========================================
echo "Step 1: Building PGA Engine..."
mkdir -p "$PGA_BUILD"
cd "$PGA_BUILD"
cmake .. -DCMAKE_BUILD_TYPE=Release
make -j$(nproc)
echo "✅ PGA Engine built!"

# ========================================
# Step 2: Run Unit Tests
# ========================================
echo ""
echo "Step 2: Running unit tests..."
cd "$PGA_BUILD"
ctest --output-on-failure
echo "✅ All tests passed!"

# ========================================
# Step 3: Run Benchmark
# ========================================
echo ""
echo "Step 3: Running Sequential vs Parallel benchmark..."
"${PGA_BUILD}/benchmark" | tee "${RESULTS_DIR}/benchmark_results.txt"
echo "✅ Benchmark complete!"

# ========================================
# Step 4: Generate workload data
# ========================================
echo ""
echo "Step 4: Generating workload data..."
cd "$SCRIPT_DIR"
python3 generate_workload.py --slices 10 --nodes 5 --output workload_small.json
python3 generate_workload.py --slices 50 --nodes 10 --output workload_medium.json
python3 generate_workload.py --slices 200 --nodes 20 --output workload_large.json
echo "✅ Workload data generated!"

# ========================================
# Step 5: Run with different problem sizes
# ========================================
echo ""
echo "Step 5: Running scalability tests..."

for nfs in 10 20 50 100; do
    for nodes in 3 5 10; do
        echo "  Testing NFs=$nfs, Nodes=$nodes..."
        "${PGA_BUILD}/pga_sequential" $nfs $nodes 200 100 >> "${RESULTS_DIR}/sequential_results.txt" 2>&1
        "${PGA_BUILD}/pga_parallel" $nfs $nodes 200 100 >> "${RESULTS_DIR}/parallel_results.txt" 2>&1
    done
done
echo "✅ Scalability tests complete!"

# ========================================
# Step 6: Build MPI (if available)
# ========================================
if command -v mpirun &> /dev/null; then
    echo ""
    echo "Step 6: Building and running MPI Island Model..."
    mkdir -p "$MPI_BUILD"
    cd "$MPI_BUILD"
    cmake .. -DCMAKE_BUILD_TYPE=Release
    make -j$(nproc)
    
    for np in 2 4; do
        echo "  Running with $np MPI processes..."
        mpirun -np $np "${MPI_BUILD}/island_model_main" 50 10 >> "${RESULTS_DIR}/mpi_results.txt" 2>&1
    done
    echo "✅ MPI benchmark complete!"
else
    echo ""
    echo "⚠️ MPI not found, skipping distributed benchmark"
fi

echo ""
echo "╔══════════════════════════════════════════════════════════╗"
echo "║   ✅ All benchmarks complete!                           ║"
echo "║   Results saved to: simulation/results/                 ║"
echo "╚══════════════════════════════════════════════════════════╝"
