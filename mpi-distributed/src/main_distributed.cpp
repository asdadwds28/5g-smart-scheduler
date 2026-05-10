/**
 * main_distributed.cpp - Entry point cho MPI Island Model
 * 
 * Chạy: mpirun -np 4 ./island_model_main [num_nfs] [num_nodes]
 */
#include "island_model.hpp"
#include "../pga-engine/include/config.hpp"
#include <iostream>
#include <cstdlib>

using namespace pga;
using namespace pga::mpi;

// Sample data generators (same as pga-engine)
std::vector<NetworkFunction> createNFs(size_t count) {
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
        auto& t = templates[i % templates.size()];
        NetworkFunction nf;
        nf.name = std::get<0>(t) + "_" + std::to_string(i);
        nf.slice_type = std::get<1>(t);
        nf.cpu_request = std::get<2>(t);
        nf.memory_request = std::get<3>(t);
        nf.bandwidth_request = std::get<4>(t);
        nf.max_latency_ms = std::get<5>(t);
        nf.min_throughput_mbps = std::get<6>(t);
        nf.priority = std::get<7>(t);
        nfs.push_back(nf);
    }
    return nfs;
}

std::vector<NodeInfo> createNodes(size_t count) {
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

int main(int argc, char* argv[]) {
    Communicator::init(argc, argv);
    
    size_t num_nfs = (argc > 1) ? std::atoi(argv[1]) : 50;
    size_t num_nodes = (argc > 2) ? std::atoi(argv[2]) : 10;
    
    auto nfs = createNFs(num_nfs);
    auto nodes = createNodes(num_nodes);
    
    // GA Config
    GAConfig ga_config;
    ga_config.population_size = 400;  // Total across all islands
    ga_config.num_generations = 200;
    ga_config.num_network_functions = nfs.size();
    ga_config.num_nodes = nodes.size();
    ga_config.verbose = true;
    ga_config.log_interval = 20;
    
    // Island Config
    IslandConfig island_config;
    island_config.migration_interval = 15;
    island_config.migration_size = 5;
    island_config.topology = "ring";
    
    // Run Island Model
    IslandModel model(ga_config, island_config, nfs, nodes);
    IslandResult result = model.run();
    
    // Master prints final results
    Communicator comm;
    if (comm.isMaster()) {
        std::cout << "\nFinal Best Placement:\n";
        result.global_best.print();
    }
    
    Communicator::finalize();
    return 0;
}
