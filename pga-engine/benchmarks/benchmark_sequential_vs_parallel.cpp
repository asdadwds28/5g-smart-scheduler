/**
 * benchmark_sequential_vs_parallel.cpp
 * 
 * So sánh hiệu năng giữa GA tuần tự và song song (OpenMP).
 * Đây là phần QUAN TRỌNG nhất cho báo cáo khoa học.
 * 
 * Output: Bảng so sánh thời gian, speedup, fitness quality
 * cho các kích thước bài toán khác nhau.
 */
#include "population.hpp"
#include "config.hpp"
#include <iostream>
#include <iomanip>
#include <vector>
#include <omp.h>

using namespace pga;

// Forward declarations
std::vector<NetworkFunction> createBenchNFs(size_t count);
std::vector<NodeInfo> createBenchNodes(size_t count);

std::vector<NetworkFunction> createBenchNFs(size_t count) {
    std::vector<NetworkFunction> nfs;
    std::vector<std::tuple<std::string, std::string, double, double, double, double, double, int>> templates = {
        {"AMF",  "URLLC", 2.0, 2048, 100,  5.0,  500, 3},
        {"SMF",  "URLLC", 1.5, 1024, 50,   10.0, 200, 3},
        {"UPF",  "eMBB",  4.0, 4096, 1000, 20.0, 1000, 2},
        {"NRF",  "mMTC",  0.5, 512,  10,   100.0, 50,  1},
        {"UDM",  "mMTC",  1.0, 1024, 20,   50.0,  100, 1},
        {"PCF",  "eMBB",  1.0, 1024, 30,   30.0,  150, 2},
        {"NSSF", "URLLC", 0.5, 512,  10,   5.0,   50,  3},
        {"AUSF", "mMTC",  0.5, 512,  10,   50.0,  50,  1},
    };
    for (size_t i = 0; i < count; i++) {
        auto& tmpl = templates[i % templates.size()];
        NetworkFunction nf;
        nf.name = std::get<0>(tmpl) + "_" + std::to_string(i);
        nf.slice_type = std::get<1>(tmpl);
        nf.cpu_request = std::get<2>(tmpl);
        nf.memory_request = std::get<3>(tmpl);
        nf.bandwidth_request = std::get<4>(tmpl);
        nf.max_latency_ms = std::get<5>(tmpl);
        nf.min_throughput_mbps = std::get<6>(tmpl);
        nf.priority = std::get<7>(tmpl);
        nfs.push_back(nf);
    }
    return nfs;
}

std::vector<NodeInfo> createBenchNodes(size_t count) {
    std::vector<NodeInfo> nodes;
    for (size_t i = 0; i < count; i++) {
        NodeInfo node;
        node.name = "worker-" + std::to_string(i + 1);
        node.cpu_capacity = 16.0;
        node.memory_capacity = 32768.0;
        node.bandwidth_capacity = 10000.0;
        node.cpu_used = 1.0 + (i % 3) * 0.5;
        node.memory_used = 2048.0 + (i % 3) * 512;
        node.bandwidth_used = 500.0 + (i % 3) * 200;
        node.base_latency_ms = 1.0 + (i % 5) * 0.5;
        node.power_consumption_w = 200.0 + i * 10;
        nodes.push_back(node);
    }
    return nodes;
}

struct BenchmarkResult {
    size_t num_nfs;
    size_t num_nodes;
    size_t pop_size;
    int threads;
    double seq_time_ms;
    double par_time_ms;
    double speedup;
    double seq_fitness;
    double par_fitness;
};

int main() {
    std::cout << "╔══════════════════════════════════════════════════════════╗\n";
    std::cout << "║   BENCHMARK: Sequential GA vs Parallel GA (OpenMP)     ║\n";
    std::cout << "╚══════════════════════════════════════════════════════════╝\n\n";
    
    int max_threads = omp_get_max_threads();
    std::cout << "Available OpenMP threads: " << max_threads << "\n\n";
    
    // Test configurations: {num_nfs, num_nodes, pop_size}
    std::vector<std::tuple<size_t, size_t, size_t>> test_cases = {
        {10,  3,  100},
        {20,  5,  200},
        {50,  10, 500},
        {100, 15, 500},
        {200, 20, 1000},
    };
    
    size_t num_generations = 100;
    std::vector<BenchmarkResult> results;
    
    for (auto& [nfs_count, nodes_count, pop_size] : test_cases) {
        std::cout << "Testing: NFs=" << nfs_count << ", Nodes=" << nodes_count 
                  << ", Pop=" << pop_size << "...\n";
        
        auto nfs = createBenchNFs(nfs_count);
        auto nodes = createBenchNodes(nodes_count);
        
        GAConfig config;
        config.population_size = pop_size;
        config.num_generations = num_generations;
        config.num_network_functions = nfs.size();
        config.num_nodes = nodes.size();
        config.verbose = false;
        
        // Sequential run
        config.num_threads = 1;
        Population seq_pop(config, nfs, nodes);
        GAResult seq_result = seq_pop.runSequential();
        
        // Parallel run (all available threads)
        config.num_threads = max_threads;
        Population par_pop(config, nfs, nodes);
        GAResult par_result = par_pop.runParallel();
        
        BenchmarkResult br;
        br.num_nfs = nfs_count;
        br.num_nodes = nodes_count;
        br.pop_size = pop_size;
        br.threads = max_threads;
        br.seq_time_ms = seq_result.elapsed_time_ms;
        br.par_time_ms = par_result.elapsed_time_ms;
        br.speedup = seq_result.elapsed_time_ms / par_result.elapsed_time_ms;
        br.seq_fitness = seq_result.best_fitness;
        br.par_fitness = par_result.best_fitness;
        results.push_back(br);
        
        std::cout << "  Sequential: " << std::fixed << std::setprecision(1) 
                  << seq_result.elapsed_time_ms << " ms"
                  << " | Parallel: " << par_result.elapsed_time_ms << " ms"
                  << " | Speedup: " << std::setprecision(2) << br.speedup << "x\n";
    }
    
    // Print summary table
    std::cout << "\n══════════════════════════════════════════════════════════\n";
    std::cout << "BENCHMARK SUMMARY (Threads: " << max_threads << ")\n";
    std::cout << "──────────────────────────────────────────────────────────\n";
    std::cout << std::setw(6) << "NFs" 
              << std::setw(7) << "Nodes"
              << std::setw(7) << "Pop"
              << std::setw(12) << "Seq(ms)"
              << std::setw(12) << "Par(ms)"
              << std::setw(10) << "Speedup"
              << std::setw(12) << "SeqFit"
              << std::setw(12) << "ParFit" << "\n";
    std::cout << "──────────────────────────────────────────────────────────\n";
    
    for (auto& r : results) {
        std::cout << std::setw(6) << r.num_nfs
                  << std::setw(7) << r.num_nodes
                  << std::setw(7) << r.pop_size
                  << std::setw(12) << std::fixed << std::setprecision(1) << r.seq_time_ms
                  << std::setw(12) << r.par_time_ms
                  << std::setw(9) << std::setprecision(2) << r.speedup << "x"
                  << std::setw(12) << std::setprecision(4) << r.seq_fitness
                  << std::setw(12) << r.par_fitness << "\n";
    }
    std::cout << "══════════════════════════════════════════════════════════\n";
    
    // Thread scaling test
    std::cout << "\nTHREAD SCALING TEST (NFs=50, Nodes=10, Pop=500)\n";
    std::cout << "──────────────────────────────────────────────────────────\n";
    
    auto nfs = createBenchNFs(50);
    auto nodes = createBenchNodes(10);
    GAConfig scale_config;
    scale_config.population_size = 500;
    scale_config.num_generations = num_generations;
    scale_config.num_network_functions = 50;
    scale_config.num_nodes = 10;
    scale_config.verbose = false;
    
    // Baseline sequential
    scale_config.num_threads = 1;
    Population base_pop(scale_config, nfs, nodes);
    GAResult base_result = base_pop.runSequential();
    double base_time = base_result.elapsed_time_ms;
    
    std::cout << std::setw(10) << "Threads" << std::setw(12) << "Time(ms)" 
              << std::setw(10) << "Speedup" << std::setw(12) << "Efficiency" << "\n";
    std::cout << "──────────────────────────────────────────────────────────\n";
    std::cout << std::setw(10) << 1 << std::setw(12) << std::fixed 
              << std::setprecision(1) << base_time
              << std::setw(10) << "1.00x" << std::setw(11) 
              << "100.0%" << "\n";
    
    for (int t = 2; t <= max_threads; t *= 2) {
        scale_config.num_threads = t;
        Population t_pop(scale_config, nfs, nodes);
        GAResult t_result = t_pop.runParallel();
        double speedup = base_time / t_result.elapsed_time_ms;
        double efficiency = speedup / t * 100.0;
        
        std::cout << std::setw(10) << t 
                  << std::setw(12) << std::fixed << std::setprecision(1) << t_result.elapsed_time_ms
                  << std::setw(9) << std::setprecision(2) << speedup << "x"
                  << std::setw(10) << std::setprecision(1) << efficiency << "%" << "\n";
    }
    
    if (max_threads > 1 && (max_threads & (max_threads - 1)) != 0) {
        // max_threads is not a power of 2, test it too
        scale_config.num_threads = max_threads;
        Population t_pop(scale_config, nfs, nodes);
        GAResult t_result = t_pop.runParallel();
        double speedup = base_time / t_result.elapsed_time_ms;
        double efficiency = speedup / max_threads * 100.0;
        
        std::cout << std::setw(10) << max_threads
                  << std::setw(12) << std::fixed << std::setprecision(1) << t_result.elapsed_time_ms
                  << std::setw(9) << std::setprecision(2) << speedup << "x"
                  << std::setw(10) << std::setprecision(1) << efficiency << "%" << "\n";
    }
    
    std::cout << "══════════════════════════════════════════════════════════\n";
    
    return 0;
}
