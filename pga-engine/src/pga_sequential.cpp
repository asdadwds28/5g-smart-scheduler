/**
 * pga_sequential.cpp - Baseline Sequential Genetic Algorithm
 * 
 * Chạy thuật toán GA tuần tự để làm baseline so sánh
 * với phiên bản song song (OpenMP) và phân tán (MPI).
 * 
 * Usage: ./pga_sequential [num_nfs] [num_nodes] [population_size] [generations]
 */
#include "population.hpp"
#include "config.hpp"
#include <iostream>
#include <iomanip>
#include <cstdlib>
#include <vector>

using namespace pga;

/**
 * Tạo dữ liệu mô phỏng cho các Network Functions
 */
std::vector<NetworkFunction> createSampleNFs(size_t count) {
    std::vector<NetworkFunction> nfs;
    
    // 5G Core NFs với các yêu cầu khác nhau
    std::vector<std::tuple<std::string, std::string, double, double, double, double, double, int>> templates = {
        // name, slice_type, cpu, mem, bw, max_latency, min_throughput, priority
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

/**
 * Tạo dữ liệu mô phỏng cho các Worker Nodes
 */
std::vector<NodeInfo> createSampleNodes(size_t count) {
    std::vector<NodeInfo> nodes;
    
    for (size_t i = 0; i < count; i++) {
        NodeInfo node;
        node.name = "worker-" + std::to_string(i + 1);
        node.cpu_capacity = 16.0;          // 16 CPU cores
        node.memory_capacity = 32768.0;     // 32 GB
        node.bandwidth_capacity = 10000.0;  // 10 Gbps
        node.cpu_used = 1.0 + (i % 3) * 0.5;  // Existing load
        node.memory_used = 2048.0 + (i % 3) * 512;
        node.bandwidth_used = 500.0 + (i % 3) * 200;
        node.base_latency_ms = 1.0 + (i % 5) * 0.5;  // 1-3.5 ms
        node.power_consumption_w = 200.0 + i * 10;
        nodes.push_back(node);
    }
    
    return nodes;
}

int main(int argc, char* argv[]) {
    // Parse command line arguments
    size_t num_nfs = (argc > 1) ? std::atoi(argv[1]) : 20;
    size_t num_nodes = (argc > 2) ? std::atoi(argv[2]) : 5;
    size_t pop_size = (argc > 3) ? std::atoi(argv[3]) : 200;
    size_t num_gen = (argc > 4) ? std::atoi(argv[4]) : 300;
    
    std::cout << "╔══════════════════════════════════════════════════╗\n";
    std::cout << "║    5G Network Slicing - Sequential GA Engine    ║\n";
    std::cout << "╚══════════════════════════════════════════════════╝\n\n";
    
    // Create problem instance
    auto nfs = createSampleNFs(num_nfs);
    auto nodes = createSampleNodes(num_nodes);
    
    std::cout << "Problem Configuration:\n";
    std::cout << "  Network Functions: " << nfs.size() << "\n";
    std::cout << "  Worker Nodes:      " << nodes.size() << "\n";
    std::cout << "  Population Size:   " << pop_size << "\n";
    std::cout << "  Max Generations:   " << num_gen << "\n\n";
    
    // Configure GA
    GAConfig config;
    config.population_size = pop_size;
    config.num_generations = num_gen;
    config.num_network_functions = nfs.size();
    config.num_nodes = nodes.size();
    config.verbose = true;
    config.log_interval = 20;
    
    // Run Sequential GA
    std::cout << "Running Sequential GA...\n";
    std::cout << "──────────────────────────────────────────────────\n";
    
    Population pop(config, nfs, nodes);
    GAResult result = pop.runSequential();
    
    // Print results
    std::cout << "\n══════════════════════════════════════════════════\n";
    std::cout << "RESULTS:\n";
    std::cout << "  Best Fitness:      " << std::fixed << std::setprecision(4) 
              << result.best_fitness << "\n";
    std::cout << "  Generations Run:   " << result.generations_run << "\n";
    std::cout << "  Elapsed Time:      " << std::fixed << std::setprecision(2) 
              << result.elapsed_time_ms << " ms\n";
    std::cout << "  QoS Score:         " << result.best_solution.getQosScore() << "\n";
    std::cout << "  Energy Score:      " << result.best_solution.getEnergyScore() << "\n";
    std::cout << "  Load Balance:      " << result.best_solution.getLoadBalanceScore() << "\n";
    std::cout << "\nBest Placement:\n";
    result.best_solution.print();
    
    return 0;
}
