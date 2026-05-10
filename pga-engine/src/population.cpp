#include "population.hpp"
#include <algorithm>
#include <chrono>
#include <iostream>
#include <iomanip>
#include <omp.h>

namespace pga {

Population::Population(const GAConfig& config,
                       const std::vector<NetworkFunction>& nfs,
                       const std::vector<NodeInfo>& nodes)
    : config_(config),
      evaluator_(nfs, nodes, config),
      operators_(config) {
    
    // Cập nhật config nếu chưa set
    if (config_.num_network_functions == 0) {
        config_.num_network_functions = nfs.size();
    }
    if (config_.num_nodes == 0) {
        config_.num_nodes = nodes.size();
    }
    
    initializePopulation();
}

void Population::initializePopulation() {
    individuals_.resize(config_.population_size);
    
    for (auto& ind : individuals_) {
        ind = Chromosome(config_.num_network_functions, config_.num_nodes);
        ind.randomize(operators_.getRng());
    }
}

GAResult Population::runSequential() {
    auto start = std::chrono::high_resolution_clock::now();
    
    GAResult result;
    result.fitness_history.reserve(config_.num_generations);
    result.diversity_history.reserve(config_.num_generations);
    
    // Evaluate initial population
    for (auto& ind : individuals_) {
        evaluator_.evaluate(ind);
    }
    
    // Sort and track best
    std::sort(individuals_.begin(), individuals_.end(), std::greater<Chromosome>());
    best_ever_ = individuals_[0];
    
    if (config_.verbose) {
        std::cout << "=== Sequential GA Starting ===\n";
        std::cout << "Population: " << config_.population_size 
                  << ", NFs: " << config_.num_network_functions
                  << ", Nodes: " << config_.num_nodes << "\n";
    }
    
    for (size_t gen = 0; gen < config_.num_generations; gen++) {
        evolveOneGeneration(false);
        
        // Track best
        if (individuals_[0].getFitness() > best_ever_.getFitness()) {
            best_ever_ = individuals_[0];
            stagnation_count_ = 0;
        } else {
            stagnation_count_++;
        }
        
        result.fitness_history.push_back(best_ever_.getFitness());
        
        double diversity = operators_.calculateDiversity(individuals_);
        result.diversity_history.push_back(diversity);
        
        // Logging
        if (config_.verbose && (gen % config_.log_interval == 0)) {
            std::cout << "Gen " << std::setw(4) << gen 
                      << " | Best: " << std::fixed << std::setprecision(4) 
                      << best_ever_.getFitness()
                      << " | Diversity: " << diversity
                      << " | Stagnation: " << stagnation_count_ << "\n";
        }
        
        // Early stopping
        if (stagnation_count_ >= config_.stagnation_limit) {
            if (config_.verbose) {
                std::cout << "Early stopping at generation " << gen 
                          << " (stagnation limit reached)\n";
            }
            result.generations_run = gen + 1;
            break;
        }
        
        result.generations_run = gen + 1;
    }
    
    auto end = std::chrono::high_resolution_clock::now();
    result.elapsed_time_ms = std::chrono::duration<double, std::milli>(end - start).count();
    result.best_solution = best_ever_;
    result.best_fitness = best_ever_.getFitness();
    
    return result;
}

GAResult Population::runParallel() {
    auto start = std::chrono::high_resolution_clock::now();
    
    if (config_.num_threads > 0) {
        omp_set_num_threads(config_.num_threads);
    }
    
    GAResult result;
    result.fitness_history.reserve(config_.num_generations);
    result.diversity_history.reserve(config_.num_generations);
    
    // Parallel fitness evaluation
    evaluator_.evaluateParallel(individuals_, config_.num_threads);
    
    std::sort(individuals_.begin(), individuals_.end(), std::greater<Chromosome>());
    best_ever_ = individuals_[0];
    
    if (config_.verbose) {
        int actual_threads = 0;
        #pragma omp parallel
        {
            #pragma omp single
            actual_threads = omp_get_num_threads();
        }
        std::cout << "=== Parallel GA Starting ===\n";
        std::cout << "Population: " << config_.population_size
                  << ", Threads: " << actual_threads << "\n";
    }
    
    for (size_t gen = 0; gen < config_.num_generations; gen++) {
        evolveOneGeneration(true);
        
        if (individuals_[0].getFitness() > best_ever_.getFitness()) {
            best_ever_ = individuals_[0];
            stagnation_count_ = 0;
        } else {
            stagnation_count_++;
        }
        
        result.fitness_history.push_back(best_ever_.getFitness());
        
        double diversity = operators_.calculateDiversity(individuals_);
        result.diversity_history.push_back(diversity);
        
        if (config_.verbose && (gen % config_.log_interval == 0)) {
            std::cout << "Gen " << std::setw(4) << gen 
                      << " | Best: " << std::fixed << std::setprecision(4) 
                      << best_ever_.getFitness()
                      << " | Diversity: " << diversity << "\n";
        }
        
        if (stagnation_count_ >= config_.stagnation_limit) {
            result.generations_run = gen + 1;
            break;
        }
        result.generations_run = gen + 1;
    }
    
    auto end = std::chrono::high_resolution_clock::now();
    result.elapsed_time_ms = std::chrono::duration<double, std::milli>(end - start).count();
    result.best_solution = best_ever_;
    result.best_fitness = best_ever_.getFitness();
    
    return result;
}

void Population::evolveOneGeneration(bool parallel) {
    size_t pop_size = individuals_.size();
    std::vector<Chromosome> new_population;
    new_population.reserve(pop_size);
    
    // Elitism: giữ lại top-k cá thể
    std::sort(individuals_.begin(), individuals_.end(), std::greater<Chromosome>());
    for (size_t i = 0; i < config_.elitism_count && i < pop_size; i++) {
        new_population.push_back(individuals_[i]);
    }
    
    double diversity = operators_.calculateDiversity(individuals_);
    
    // Generate offspring
    while (new_population.size() < pop_size) {
        // Selection
        size_t p1_idx = operators_.tournamentSelection(individuals_);
        size_t p2_idx = operators_.tournamentSelection(individuals_);
        
        // Crossover
        auto [child1, child2] = operators_.twoPointCrossover(
            individuals_[p1_idx], individuals_[p2_idx]);
        
        // Mutation
        if (config_.adaptive_mutation) {
            operators_.adaptiveMutation(child1, diversity);
            operators_.adaptiveMutation(child2, diversity);
        } else {
            operators_.uniformMutation(child1);
            operators_.uniformMutation(child2);
        }
        
        new_population.push_back(std::move(child1));
        if (new_population.size() < pop_size) {
            new_population.push_back(std::move(child2));
        }
    }
    
    individuals_ = std::move(new_population);
    
    // Evaluate fitness
    if (parallel) {
        evaluator_.evaluateParallel(individuals_, config_.num_threads);
    } else {
        for (auto& ind : individuals_) {
            evaluator_.evaluate(ind);
        }
    }
    
    // Sort by fitness (descending)
    std::sort(individuals_.begin(), individuals_.end(), std::greater<Chromosome>());
}

const Chromosome& Population::getBest() const {
    return best_ever_;
}

void Population::importIndividuals(const std::vector<Chromosome>& immigrants) {
    // Replace worst individuals with immigrants
    std::sort(individuals_.begin(), individuals_.end(), std::greater<Chromosome>());
    
    size_t replace_start = individuals_.size() - immigrants.size();
    for (size_t i = 0; i < immigrants.size(); i++) {
        individuals_[replace_start + i] = immigrants[i];
    }
}

std::vector<Chromosome> Population::exportTopK(size_t k) const {
    std::vector<Chromosome> top_k;
    size_t count = std::min(k, individuals_.size());
    
    // individuals_ should already be sorted
    for (size_t i = 0; i < count; i++) {
        top_k.push_back(individuals_[i]);
    }
    
    return top_k;
}

} // namespace pga
