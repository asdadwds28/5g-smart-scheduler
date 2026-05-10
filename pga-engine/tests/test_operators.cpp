/**
 * test_operators.cpp - Unit tests cho GeneticOperators
 */
#include "genetic_operators.hpp"
#include "config.hpp"
#include <iostream>
#include <cassert>
#include <set>

using namespace pga;

void test_tournament_selection() {
    std::cout << "Test: Tournament selection... ";
    
    GAConfig config;
    config.tournament_size = 3;
    GeneticOperators ops(config, 42);
    
    std::vector<Chromosome> pop;
    for (int i = 0; i < 10; i++) {
        Chromosome c(5, 3);
        c.setFitness(static_cast<double>(i));  // 0 worst, 9 best
        pop.push_back(c);
    }
    
    // Run selection many times, best individuals should be selected more
    std::vector<int> counts(10, 0);
    for (int t = 0; t < 1000; t++) {
        size_t idx = ops.tournamentSelection(pop);
        counts[idx]++;
    }
    
    // Higher fitness should be selected more often
    assert(counts[9] > counts[0]);
    assert(counts[8] > counts[1]);
    
    std::cout << "PASSED\n";
}

void test_two_point_crossover() {
    std::cout << "Test: Two-point crossover... ";
    
    GAConfig config;
    config.crossover_rate = 1.0;  // Always crossover
    GeneticOperators ops(config, 42);
    
    Chromosome p1(6, 3);
    Chromosome p2(6, 3);
    p1.getGenes() = {0, 0, 0, 0, 0, 0};
    p2.getGenes() = {2, 2, 2, 2, 2, 2};
    
    auto [c1, c2] = ops.twoPointCrossover(p1, p2);
    
    // Children should have genes from both parents
    bool has_p1_gene = false, has_p2_gene = false;
    for (int g : c1.getGenes()) {
        if (g == 0) has_p1_gene = true;
        if (g == 2) has_p2_gene = true;
    }
    assert(has_p1_gene || has_p2_gene);
    assert(c1.size() == 6);
    assert(c2.size() == 6);
    
    std::cout << "PASSED\n";
}

void test_uniform_mutation() {
    std::cout << "Test: Uniform mutation... ";
    
    GAConfig config;
    config.mutation_rate = 1.0;  // Always mutate
    GeneticOperators ops(config, 42);
    
    Chromosome chrom(10, 5);
    chrom.getGenes() = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
    
    ops.uniformMutation(chrom);
    
    // At least some genes should have changed
    bool changed = false;
    for (int g : chrom.getGenes()) {
        if (g != 0) { changed = true; break; }
    }
    assert(changed);
    
    // All genes should be valid node IDs
    for (int g : chrom.getGenes()) {
        assert(g >= 0 && g < 5);
    }
    
    std::cout << "PASSED\n";
}

void test_diversity() {
    std::cout << "Test: Diversity calculation... ";
    
    GAConfig config;
    GeneticOperators ops(config);
    
    // All same → diversity should be 0
    std::vector<Chromosome> identical_pop;
    for (int i = 0; i < 10; i++) {
        Chromosome c(5, 3);
        c.getGenes() = {0, 1, 2, 0, 1};
        identical_pop.push_back(c);
    }
    double div = ops.calculateDiversity(identical_pop);
    assert(div < 0.01);
    
    // All different → diversity should be high
    std::mt19937 rng(42);
    std::vector<Chromosome> diverse_pop;
    for (int i = 0; i < 10; i++) {
        Chromosome c(5, 3);
        c.randomize(rng);
        diverse_pop.push_back(c);
    }
    double div2 = ops.calculateDiversity(diverse_pop);
    assert(div2 > div);
    
    std::cout << "PASSED (identical=" << div << ", diverse=" << div2 << ")\n";
}

int main() {
    std::cout << "╔══════════════════════════════════════════════╗\n";
    std::cout << "║       Genetic Operators Unit Tests          ║\n";
    std::cout << "╚══════════════════════════════════════════════╝\n\n";
    
    test_tournament_selection();
    test_two_point_crossover();
    test_uniform_mutation();
    test_diversity();
    
    std::cout << "\n✅ All tests passed!\n";
    return 0;
}
