#include "island_model.hpp"
#include <chrono>
#include <iostream>
#include <iomanip>
#include <algorithm>
#include <omp.h>

namespace pga {
namespace mpi {

IslandModel::IslandModel(
    const GAConfig& ga_config,
    const IslandConfig& island_config,
    const std::vector<NetworkFunction>& nfs,
    const std::vector<NodeInfo>& nodes)
    : ga_config_(ga_config), island_config_(island_config),
      nfs_(nfs), nodes_(nodes) {
    
    // Setup migration
    MigrationPolicy policy;
    policy.migration_size = island_config.migration_size;
    policy.migration_interval = island_config.migration_interval;
    if (island_config.topology == "ring") policy.topology = MigrationTopology::RING;
    else if (island_config.topology == "full") policy.topology = MigrationTopology::FULL;
    
    migration_ = std::make_unique<Migration>(comm_, policy);
    
    // Each island gets a portion of the total population
    GAConfig local_config = ga_config_;
    local_config.population_size = ga_config.population_size / comm_.getSize();
    if (local_config.population_size < 20) local_config.population_size = 20;
    
    local_population_ = std::make_unique<Population>(local_config, nfs, nodes);
}

IslandModel::~IslandModel() = default;

IslandResult IslandModel::run() {
    auto start = std::chrono::high_resolution_clock::now();
    
    IslandResult result;
    result.convergence_history.reserve(ga_config_.num_generations);
    
    int rank = comm_.getRank();
    int size = comm_.getSize();
    
    if (comm_.isMaster()) {
        std::cout << "╔══════════════════════════════════════════════════╗\n";
        std::cout << "║   Island Model GA (MPI + OpenMP) Starting...   ║\n";
        std::cout << "╠══════════════════════════════════════════════════╣\n";
        std::cout << "║  Islands: " << size << std::setw(39) << "║\n";
        std::cout << "║  Pop/Island: " << local_population_->getIndividuals().size() 
                  << std::setw(35) << "║\n";
        std::cout << "║  OpenMP threads: " << omp_get_max_threads() 
                  << std::setw(31) << "║\n";
        std::cout << "╚══════════════════════════════════════════════════╝\n";
    }
    
    // Initial fitness evaluation (parallel with OpenMP)
    auto& individuals = local_population_->getIndividuals();
    FitnessEvaluator evaluator(nfs_, nodes_, ga_config_);
    evaluator.evaluateParallel(individuals, ga_config_.num_threads);
    std::sort(individuals.begin(), individuals.end(), std::greater<Chromosome>());
    
    GeneticOperators operators(ga_config_, rank * 1000);
    
    for (size_t gen = 0; gen < ga_config_.num_generations; gen++) {
        // Evolve local population (OpenMP parallel)
        // Manual evolution step for MPI integration
        size_t pop_size = individuals.size();
        std::vector<Chromosome> new_pop;
        new_pop.reserve(pop_size);
        
        // Elitism
        for (size_t i = 0; i < ga_config_.elitism_count && i < pop_size; i++) {
            new_pop.push_back(individuals[i]);
        }
        
        double diversity = operators.calculateDiversity(individuals);
        
        // Generate offspring
        while (new_pop.size() < pop_size) {
            size_t p1 = operators.tournamentSelection(individuals);
            size_t p2 = operators.tournamentSelection(individuals);
            auto [c1, c2] = operators.twoPointCrossover(individuals[p1], individuals[p2]);
            operators.adaptiveMutation(c1, diversity);
            operators.adaptiveMutation(c2, diversity);
            new_pop.push_back(std::move(c1));
            if (new_pop.size() < pop_size) new_pop.push_back(std::move(c2));
        }
        
        individuals = std::move(new_pop);
        evaluator.evaluateParallel(individuals, ga_config_.num_threads);
        std::sort(individuals.begin(), individuals.end(), std::greater<Chromosome>());
        
        // Migration
        if (migration_->shouldMigrate(gen)) {
            migration_->performMigration(individuals, nodes_.size());
            // Re-evaluate after migration
            evaluator.evaluateParallel(individuals, ga_config_.num_threads);
            std::sort(individuals.begin(), individuals.end(), std::greater<Chromosome>());
        }
        
        // Gather global best fitness
        double local_best = individuals[0].getFitness();
        double global_best = comm_.broadcastBestFitness(local_best);
        result.convergence_history.push_back(global_best);
        
        // Logging (master only)
        if (comm_.isMaster() && (gen % ga_config_.log_interval == 0)) {
            std::cout << "Gen " << std::setw(4) << gen
                      << " | GlobalBest: " << std::fixed << std::setprecision(4) << global_best
                      << " | LocalBest[0]: " << local_best
                      << " | Diversity: " << std::setprecision(3) << diversity << "\n";
        }
    }
    
    // Gather final results
    result.global_best = gatherGlobalBest();
    result.global_best_fitness = result.global_best.getFitness();
    result.total_generations = ga_config_.num_generations;
    
    auto end = std::chrono::high_resolution_clock::now();
    result.total_time_ms = std::chrono::duration<double, std::milli>(end - start).count();
    
    // Determine winner island
    auto all_fitness = comm_.gatherFitness(individuals[0].getFitness());
    result.winner_island = static_cast<int>(
        std::max_element(all_fitness.begin(), all_fitness.end()) - all_fitness.begin());
    
    if (comm_.isMaster()) {
        std::cout << "\n══════════════════════════════════════════════════\n";
        std::cout << "Island Model COMPLETE\n";
        std::cout << "  Global Best Fitness: " << result.global_best_fitness << "\n";
        std::cout << "  Winner Island: " << result.winner_island << "\n";
        std::cout << "  Total Time: " << std::fixed << std::setprecision(2) 
                  << result.total_time_ms << " ms\n";
        std::cout << "  Migrations: " << migration_->getMigrationCount() << "\n";
        std::cout << "══════════════════════════════════════════════════\n";
    }
    
    return result;
}

Chromosome IslandModel::gatherGlobalBest() {
    auto& individuals = local_population_->getIndividuals();
    double local_best_fitness = individuals[0].getFitness();
    
    // Find which process has the global best
    auto all_fitness = comm_.gatherFitness(local_best_fitness);
    int best_rank = static_cast<int>(
        std::max_element(all_fitness.begin(), all_fitness.end()) - all_fitness.begin());
    
    // Broadcast best chromosome from winner
    auto serialized = individuals[0].serialize();
    int data_size = static_cast<int>(serialized.size());
    
    // Broadcast size first
    MPI_Bcast(&data_size, 1, MPI_INT, best_rank, MPI_COMM_WORLD);
    
    if (comm_.getRank() != best_rank) {
        serialized.resize(data_size);
    }
    
    MPI_Bcast(serialized.data(), data_size, MPI_INT, best_rank, MPI_COMM_WORLD);
    
    return Chromosome::deserialize(serialized, nodes_.size());
}

} // namespace mpi
} // namespace pga
