#pragma once

#include "chromosome.hpp"
#include "config.hpp"
#include <vector>

namespace pga {

/**
 * FitnessEvaluator đánh giá chất lượng của một giải pháp placement.
 * 
 * Hàm fitness đa mục tiêu:
 *   F(x) = w1 * QoS(x) + w2 * Energy(x) + w3 * LoadBalance(x)
 * 
 * Trong đó:
 *   - QoS(x): Mức độ đáp ứng yêu cầu QoS (latency, throughput) 
 *   - Energy(x): Hiệu quả năng lượng (consolidate NFs → ít node active)
 *   - LoadBalance(x): Độ cân bằng tải giữa các nodes
 * 
 * Constraint handling:
 *   - Nếu vi phạm resource constraint → fitness bị phạt nặng
 *   - penalty = base_penalty * (1 + violation_degree)
 */
class FitnessEvaluator {
public:
    /**
     * Constructor
     * @param nfs Danh sách các Network Functions cần đặt
     * @param nodes Danh sách các Worker Nodes khả dụng
     * @param config Cấu hình GA (chứa weights)
     */
    FitnessEvaluator(const std::vector<NetworkFunction>& nfs,
                     const std::vector<NodeInfo>& nodes,
                     const GAConfig& config);

    /**
     * Đánh giá fitness của một chromosome
     * @param chrom Chromosome cần đánh giá
     * @return Fitness score (cao hơn = tốt hơn)
     */
    double evaluate(Chromosome& chrom) const;

    /**
     * Đánh giá fitness song song cho một batch chromosomes (OpenMP)
     * @param population Vector các chromosomes
     * @param num_threads Số threads OpenMP (0 = auto)
     */
    void evaluateParallel(std::vector<Chromosome>& population, int num_threads = 0) const;

    /**
     * Cập nhật thông tin nodes (khi có metrics mới từ Prometheus)
     */
    void updateNodeInfo(const std::vector<NodeInfo>& new_nodes);

private:
    /**
     * Tính QoS score: đánh giá mức độ đáp ứng latency và throughput
     * Score = 1.0 nếu tất cả NFs đều đạt yêu cầu QoS
     * Score giảm dần theo mức vi phạm
     */
    double calculateQoS(const Chromosome& chrom) const;

    /**
     * Tính Energy score: đánh giá hiệu quả sử dụng năng lượng
     * Ưu tiên consolidation (gom NFs vào ít nodes)
     * Score = 1 - (active_nodes / total_nodes)
     */
    double calculateEnergy(const Chromosome& chrom) const;

    /**
     * Tính Load Balance score: đánh giá độ cân bằng tải
     * Sử dụng coefficient of variation (CV) của CPU utilization
     * Score = 1 - CV(cpu_utilization)
     */
    double calculateLoadBalance(const Chromosome& chrom) const;

    /**
     * Kiểm tra constraint violations
     * @return Tổng mức vi phạm (0 = không vi phạm)
     */
    double checkConstraints(const Chromosome& chrom) const;

    /**
     * Tính resource usage trên mỗi node cho một placement
     */
    struct NodeUsage {
        double cpu_total = 0.0;
        double memory_total = 0.0;
        double bandwidth_total = 0.0;
    };
    std::vector<NodeUsage> computeNodeUsage(const Chromosome& chrom) const;

    std::vector<NetworkFunction> nfs_;
    std::vector<NodeInfo> nodes_;
    GAConfig config_;
    
    static constexpr double PENALTY_BASE = 1000.0;
};

} // namespace pga
