#pragma once

#include "chromosome.hpp"
#include "config.hpp"
#include <vector>
#include <random>
#include <utility>

namespace pga {

/**
 * GeneticOperators: Selection, Crossover, Mutation cho NF Placement GA
 */
class GeneticOperators {
public:
    explicit GeneticOperators(const GAConfig& config, unsigned int seed = 0);

    // Selection
    size_t tournamentSelection(const std::vector<Chromosome>& population);
    size_t rouletteWheelSelection(const std::vector<Chromosome>& population);

    // Crossover
    std::pair<Chromosome, Chromosome> twoPointCrossover(
        const Chromosome& parent1, const Chromosome& parent2);
    std::pair<Chromosome, Chromosome> uniformCrossover(
        const Chromosome& parent1, const Chromosome& parent2);

    // Mutation
    void uniformMutation(Chromosome& chrom);
    void swapMutation(Chromosome& chrom);
    void adaptiveMutation(Chromosome& chrom, double diversity);

    // Diversity
    double calculateDiversity(const std::vector<Chromosome>& population) const;

    // Utils
    std::mt19937& getRng() { return rng_; }
    std::mt19937 createThreadRng(int thread_id);

private:
    GAConfig config_;
    std::mt19937 rng_;
    std::uniform_real_distribution<double> uniform_dist_{0.0, 1.0};
};

} // namespace pga
