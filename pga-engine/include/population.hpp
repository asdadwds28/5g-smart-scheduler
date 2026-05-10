#pragma once

#include "chromosome.hpp"
#include "fitness.hpp"
#include "genetic_operators.hpp"
#include "config.hpp"
#include <vector>
#include <functional>

namespace pga {

/**
 * Kết quả chạy GA
 */
struct GAResult {
    Chromosome best_solution;
    double best_fitness;
    size_t generations_run;
    double elapsed_time_ms;
    std::vector<double> fitness_history;  // Best fitness mỗi thế hệ
    std::vector<double> diversity_history;
};

/**
 * Population: Quản lý quần thể và vòng lặp GA chính
 */
class Population {
public:
    Population(const GAConfig& config,
               const std::vector<NetworkFunction>& nfs,
               const std::vector<NodeInfo>& nodes);

    /**
     * Chạy GA tuần tự (baseline)
     */
    GAResult runSequential();

    /**
     * Chạy GA song song với OpenMP
     */
    GAResult runParallel();

    /**
     * Lấy quần thể hiện tại
     */
    const std::vector<Chromosome>& getIndividuals() const { return individuals_; }
    std::vector<Chromosome>& getIndividuals() { return individuals_; }

    /**
     * Lấy cá thể tốt nhất
     */
    const Chromosome& getBest() const;

    /**
     * Import cá thể từ bên ngoài (dùng cho MPI migration)
     */
    void importIndividuals(const std::vector<Chromosome>& immigrants);

    /**
     * Export top-k cá thể (dùng cho MPI migration)
     */
    std::vector<Chromosome> exportTopK(size_t k) const;

private:
    void initializePopulation();
    void evolveOneGeneration(bool parallel);
    
    GAConfig config_;
    std::vector<Chromosome> individuals_;
    FitnessEvaluator evaluator_;
    GeneticOperators operators_;
    
    Chromosome best_ever_;
    size_t stagnation_count_ = 0;
};

} // namespace pga
