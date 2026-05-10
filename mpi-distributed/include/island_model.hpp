#pragma once

#include "../pga-engine/include/population.hpp"
#include "../pga-engine/include/config.hpp"
#include "communicator.hpp"
#include "migration.hpp"
#include <vector>

namespace pga {
namespace mpi {

/**
 * IslandModel: Mô hình đảo cho GA phân tán.
 * 
 * Mỗi MPI process chạy một "đảo" GA độc lập với OpenMP.
 * Định kỳ, các đảo trao đổi cá thể tốt nhất (migration).
 * 
 * Kiến trúc:
 *   [MPI Process 0] ──migration──> [MPI Process 1] ──> ... ──> [MPI Process N-1]
 *        ↑               OpenMP          OpenMP                      │
 *        │               threads         threads                     │
 *        └───────────────────────────── migration ───────────────────┘
 */
struct IslandResult {
    Chromosome global_best;
    double global_best_fitness;
    double total_time_ms;
    size_t total_generations;
    std::vector<double> convergence_history;  // Best fitness mỗi thế hệ
    int winner_island;                        // Island nào tìm được best
};

class IslandModel {
public:
    /**
     * Constructor
     * @param ga_config Cấu hình GA cho mỗi island
     * @param island_config Cấu hình Island Model
     * @param nfs Network Functions cần đặt
     * @param nodes Worker Nodes khả dụng
     */
    IslandModel(const GAConfig& ga_config,
                const IslandConfig& island_config,
                const std::vector<NetworkFunction>& nfs,
                const std::vector<NodeInfo>& nodes);
    
    ~IslandModel();
    
    /**
     * Chạy Island Model GA phân tán
     * @return Kết quả tốt nhất từ tất cả các islands
     */
    IslandResult run();

private:
    /**
     * Thu thập kết quả tốt nhất từ tất cả islands
     */
    Chromosome gatherGlobalBest();
    
    GAConfig ga_config_;
    IslandConfig island_config_;
    std::vector<NetworkFunction> nfs_;
    std::vector<NodeInfo> nodes_;
    
    Communicator comm_;
    std::unique_ptr<Migration> migration_;
    std::unique_ptr<Population> local_population_;
};

} // namespace mpi
} // namespace pga
