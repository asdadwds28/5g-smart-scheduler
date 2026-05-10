#pragma once

#include "../pga-engine/include/chromosome.hpp"
#include "communicator.hpp"
#include <vector>
#include <string>

namespace pga {
namespace mpi {

/**
 * Migration policies cho Island Model.
 * Quyết định CHO AI và LẤY TỪ AI khi migrate.
 */
enum class MigrationTopology {
    RING,       // Mỗi island gửi cho island kế tiếp (ring)
    FULL,       // Mỗi island gửi cho tất cả islands khác
    RANDOM      // Chọn ngẫu nhiên island đích
};

/**
 * Migration policy configuration
 */
struct MigrationPolicy {
    MigrationTopology topology = MigrationTopology::RING;
    size_t migration_size = 5;          // Số cá thể gửi đi mỗi lần
    size_t migration_interval = 10;     // Migrate mỗi N thế hệ
    bool select_best = true;            // true = gửi best, false = random
    bool replace_worst = true;          // true = thay thế worst, false = random
};

/**
 * Migration: thực hiện trao đổi cá thể giữa các islands
 */
class Migration {
public:
    Migration(Communicator& comm, const MigrationPolicy& policy);
    
    /**
     * Thực hiện migration (đồng bộ)
     * @param local_population Quần thể local của island hiện tại
     * @param num_nodes Số nodes trong bài toán (cho deserialization)
     */
    void performMigration(std::vector<Chromosome>& local_population, size_t num_nodes);
    
    /**
     * Kiểm tra có cần migrate ở thế hệ này không
     */
    bool shouldMigrate(size_t generation) const;
    
    /**
     * Lấy thống kê migration
     */
    size_t getMigrationCount() const { return migration_count_; }

private:
    /**
     * Ring topology: gửi cho island (rank+1) % size
     */
    void ringMigration(std::vector<Chromosome>& pop, size_t num_nodes);
    
    /**
     * Chọn cá thể để gửi
     */
    std::vector<Chromosome> selectEmigrants(const std::vector<Chromosome>& pop) const;
    
    /**
     * Tích hợp immigrants vào quần thể
     */
    void integrateImmigrants(std::vector<Chromosome>& pop, 
                             const std::vector<Chromosome>& immigrants);

    Communicator& comm_;
    MigrationPolicy policy_;
    size_t migration_count_ = 0;
};

} // namespace mpi
} // namespace pga
