/**
 * test_fitness.cpp - Unit tests cho FitnessEvaluator
 */
#include "fitness.hpp"
#include "config.hpp"
#include <iostream>
#include <cassert>
#include <cmath>

using namespace pga;

void test_feasible_solution() {
    std::cout << "Test: Feasible solution... ";
    
    std::vector<NetworkFunction> nfs = {
        {"AMF", "URLLC", 2.0, 2048, 100, 5.0, 500, 3},
        {"SMF", "URLLC", 1.5, 1024, 50,  10.0, 200, 3},
    };
    
    std::vector<NodeInfo> nodes = {
        {"node1", 16.0, 32768.0, 10000.0, 1.0, 2048.0, 500.0, 1.0, 200.0},
        {"node2", 16.0, 32768.0, 10000.0, 2.0, 2048.0, 500.0, 2.0, 210.0},
    };
    
    GAConfig config;
    config.num_network_functions = 2;
    config.num_nodes = 2;
    
    FitnessEvaluator evaluator(nfs, nodes, config);
    
    Chromosome chrom(2, 2);
    chrom.getGenes()[0] = 0;  // AMF → node1
    chrom.getGenes()[1] = 1;  // SMF → node2
    
    double fitness = evaluator.evaluate(chrom);
    
    assert(chrom.isFeasible());
    assert(fitness > 0);
    assert(chrom.getQosScore() >= 0 && chrom.getQosScore() <= 1);
    assert(chrom.getEnergyScore() >= 0 && chrom.getEnergyScore() <= 1);
    assert(chrom.getLoadBalanceScore() >= 0 && chrom.getLoadBalanceScore() <= 1);
    
    std::cout << "PASSED (fitness=" << fitness << ")\n";
}

void test_infeasible_solution() {
    std::cout << "Test: Infeasible solution (overloaded)... ";
    
    // Create NFs that require more CPU than node has
    std::vector<NetworkFunction> nfs = {
        {"UPF1", "eMBB", 10.0, 2048, 100, 5.0, 500, 3},
        {"UPF2", "eMBB", 10.0, 2048, 100, 5.0, 500, 3},
    };
    
    std::vector<NodeInfo> nodes = {
        {"node1", 8.0, 32768.0, 10000.0, 5.0, 2048.0, 500.0, 1.0, 200.0},
    };
    
    GAConfig config;
    config.num_network_functions = 2;
    config.num_nodes = 1;
    
    FitnessEvaluator evaluator(nfs, nodes, config);
    
    Chromosome chrom(2, 1);
    chrom.getGenes()[0] = 0;  // Both on node1 (overloaded!)
    chrom.getGenes()[1] = 0;
    
    double fitness = evaluator.evaluate(chrom);
    
    assert(!chrom.isFeasible());
    assert(fitness < 0);  // Penalized
    
    std::cout << "PASSED (fitness=" << fitness << ")\n";
}

void test_parallel_evaluation() {
    std::cout << "Test: Parallel evaluation consistency... ";
    
    std::vector<NetworkFunction> nfs = {
        {"AMF", "URLLC", 2.0, 2048, 100, 5.0, 500, 3},
        {"SMF", "URLLC", 1.5, 1024, 50,  10.0, 200, 3},
        {"UPF", "eMBB",  4.0, 4096, 1000, 20.0, 1000, 2},
    };
    
    std::vector<NodeInfo> nodes = {
        {"node1", 16.0, 32768.0, 10000.0, 1.0, 2048.0, 500.0, 1.0, 200.0},
        {"node2", 16.0, 32768.0, 10000.0, 2.0, 2048.0, 500.0, 2.0, 210.0},
        {"node3", 16.0, 32768.0, 10000.0, 1.5, 3072.0, 700.0, 1.5, 220.0},
    };
    
    GAConfig config;
    config.num_network_functions = 3;
    config.num_nodes = 3;
    
    FitnessEvaluator evaluator(nfs, nodes, config);
    
    // Create population and evaluate sequentially
    std::mt19937 rng(42);
    std::vector<Chromosome> pop_seq, pop_par;
    for (int i = 0; i < 50; i++) {
        Chromosome c(3, 3);
        c.randomize(rng);
        pop_seq.push_back(c);
    }
    pop_par = pop_seq;  // Copy
    
    // Sequential evaluation
    for (auto& c : pop_seq) evaluator.evaluate(c);
    
    // Parallel evaluation
    evaluator.evaluateParallel(pop_par, 4);
    
    // Compare results
    for (size_t i = 0; i < pop_seq.size(); i++) {
        double diff = std::abs(pop_seq[i].getFitness() - pop_par[i].getFitness());
        assert(diff < 1e-10);
    }
    
    std::cout << "PASSED (50 individuals verified)\n";
}

int main() {
    std::cout << "╔══════════════════════════════════════════════╗\n";
    std::cout << "║       Fitness Evaluator Unit Tests          ║\n";
    std::cout << "╚══════════════════════════════════════════════╝\n\n";
    
    test_feasible_solution();
    test_infeasible_solution();
    test_parallel_evaluation();
    
    std::cout << "\n✅ All tests passed!\n";
    return 0;
}
