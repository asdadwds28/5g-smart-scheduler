#include "genetic_operators.hpp"
#include <algorithm>
#include <numeric>
#include <cmath>
#include <set>

namespace pga {

GeneticOperators::GeneticOperators(const GAConfig& config, unsigned int seed)
    : config_(config) {
    if (seed == 0) {
        std::random_device rd;
        rng_.seed(rd());
    } else {
        rng_.seed(seed);
    }
}

// ========================================
// Selection
// ========================================

size_t GeneticOperators::tournamentSelection(
    const std::vector<Chromosome>& population) {
    
    std::uniform_int_distribution<size_t> dist(0, population.size() - 1);
    
    size_t best_idx = dist(rng_);
    double best_fitness = population[best_idx].getFitness();
    
    for (size_t t = 1; t < config_.tournament_size; t++) {
        size_t idx = dist(rng_);
        if (population[idx].getFitness() > best_fitness) {
            best_idx = idx;
            best_fitness = population[idx].getFitness();
        }
    }
    
    return best_idx;
}

size_t GeneticOperators::rouletteWheelSelection(
    const std::vector<Chromosome>& population) {
    
    // Shift fitness to positive values
    double min_fitness = population[0].getFitness();
    for (const auto& ind : population) {
        min_fitness = std::min(min_fitness, ind.getFitness());
    }
    
    double offset = (min_fitness < 0) ? -min_fitness + 1.0 : 0.0;
    double total_fitness = 0.0;
    for (const auto& ind : population) {
        total_fitness += ind.getFitness() + offset;
    }
    
    if (total_fitness <= 0.0) {
        return std::uniform_int_distribution<size_t>(0, population.size() - 1)(rng_);
    }
    
    double spin = uniform_dist_(rng_) * total_fitness;
    double running_sum = 0.0;
    
    for (size_t i = 0; i < population.size(); i++) {
        running_sum += population[i].getFitness() + offset;
        if (running_sum >= spin) {
            return i;
        }
    }
    
    return population.size() - 1;
}

// ========================================
// Crossover
// ========================================

std::pair<Chromosome, Chromosome> GeneticOperators::twoPointCrossover(
    const Chromosome& parent1, const Chromosome& parent2) {
    
    size_t n = parent1.size();
    Chromosome child1(n, parent1.getNumNodes());
    Chromosome child2(n, parent2.getNumNodes());
    
    // Check crossover rate
    if (uniform_dist_(rng_) > config_.crossover_rate) {
        child1.getGenes() = parent1.getGenes();
        child2.getGenes() = parent2.getGenes();
        return {child1, child2};
    }
    
    // Choose two random crossover points
    std::uniform_int_distribution<size_t> dist(0, n - 1);
    size_t point1 = dist(rng_);
    size_t point2 = dist(rng_);
    if (point1 > point2) std::swap(point1, point2);
    
    // Crossover
    for (size_t i = 0; i < n; i++) {
        if (i >= point1 && i <= point2) {
            child1.getGenes()[i] = parent2.getGenes()[i];
            child2.getGenes()[i] = parent1.getGenes()[i];
        } else {
            child1.getGenes()[i] = parent1.getGenes()[i];
            child2.getGenes()[i] = parent2.getGenes()[i];
        }
    }
    
    return {child1, child2};
}

std::pair<Chromosome, Chromosome> GeneticOperators::uniformCrossover(
    const Chromosome& parent1, const Chromosome& parent2) {
    
    size_t n = parent1.size();
    Chromosome child1(n, parent1.getNumNodes());
    Chromosome child2(n, parent2.getNumNodes());
    
    if (uniform_dist_(rng_) > config_.crossover_rate) {
        child1.getGenes() = parent1.getGenes();
        child2.getGenes() = parent2.getGenes();
        return {child1, child2};
    }
    
    for (size_t i = 0; i < n; i++) {
        if (uniform_dist_(rng_) < 0.5) {
            child1.getGenes()[i] = parent1.getGenes()[i];
            child2.getGenes()[i] = parent2.getGenes()[i];
        } else {
            child1.getGenes()[i] = parent2.getGenes()[i];
            child2.getGenes()[i] = parent1.getGenes()[i];
        }
    }
    
    return {child1, child2};
}

// ========================================
// Mutation
// ========================================

void GeneticOperators::uniformMutation(Chromosome& chrom) {
    std::uniform_int_distribution<int> node_dist(0, 
        static_cast<int>(chrom.getNumNodes()) - 1);
    
    for (size_t i = 0; i < chrom.size(); i++) {
        if (uniform_dist_(rng_) < config_.mutation_rate) {
            chrom.getGenes()[i] = node_dist(rng_);
        }
    }
}

void GeneticOperators::swapMutation(Chromosome& chrom) {
    if (chrom.size() < 2) return;
    
    if (uniform_dist_(rng_) < config_.mutation_rate) {
        std::uniform_int_distribution<size_t> dist(0, chrom.size() - 1);
        size_t i = dist(rng_);
        size_t j = dist(rng_);
        while (j == i) j = dist(rng_);
        std::swap(chrom.getGenes()[i], chrom.getGenes()[j]);
    }
}

void GeneticOperators::adaptiveMutation(Chromosome& chrom, double diversity) {
    // Khi diversity thấp → tăng mutation rate để tránh hội tụ sớm
    double adaptive_rate = config_.mutation_rate;
    if (diversity < 0.3) {
        adaptive_rate = std::min(0.3, config_.mutation_rate * (1.0 + (0.3 - diversity) * 5.0));
    }
    
    std::uniform_int_distribution<int> node_dist(0, 
        static_cast<int>(chrom.getNumNodes()) - 1);
    
    for (size_t i = 0; i < chrom.size(); i++) {
        if (uniform_dist_(rng_) < adaptive_rate) {
            chrom.getGenes()[i] = node_dist(rng_);
        }
    }
}

// ========================================
// Diversity
// ========================================

double GeneticOperators::calculateDiversity(
    const std::vector<Chromosome>& population) const {
    
    if (population.size() < 2 || population[0].size() == 0) return 0.0;
    
    size_t n = population.size();
    size_t genes_len = population[0].size();
    
    // Sample-based diversity calculation for large populations
    size_t sample_size = std::min(n, static_cast<size_t>(50));
    double total_distance = 0.0;
    size_t comparisons = 0;
    
    for (size_t i = 0; i < sample_size; i++) {
        for (size_t j = i + 1; j < sample_size; j++) {
            // Hamming distance
            size_t diff = 0;
            for (size_t k = 0; k < genes_len; k++) {
                if (population[i].getGenes()[k] != population[j].getGenes()[k]) {
                    diff++;
                }
            }
            total_distance += static_cast<double>(diff) / genes_len;
            comparisons++;
        }
    }
    
    return (comparisons > 0) ? (total_distance / comparisons) : 0.0;
}

std::mt19937 GeneticOperators::createThreadRng(int thread_id) {
    return std::mt19937(rng_() + thread_id * 12345);
}

} // namespace pga
