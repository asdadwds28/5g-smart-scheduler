#pragma once

#include <vector>
#include <string>
#include <random>
#include <iostream>
#include "config.hpp"

namespace pga {

/**
 * Chromosome đại diện cho một giải pháp placement của Network Functions.
 * 
 * Encoding:
 *   genes[i] = node_id nơi NF thứ i được đặt
 *   
 * Ví dụ với 5 NFs và 3 Nodes:
 *   genes = [2, 0, 1, 2, 1]
 *   → NF0 → Node2, NF1 → Node0, NF2 → Node1, NF3 → Node2, NF4 → Node1
 */
class Chromosome {
public:
    /**
     * Constructor mặc định
     */
    Chromosome() = default;

    /**
     * Tạo chromosome với kích thước cố định (genes chưa khởi tạo)
     * @param num_nfs Số lượng Network Functions
     * @param num_nodes Số lượng Worker Nodes
     */
    Chromosome(size_t num_nfs, size_t num_nodes);

    /**
     * Khởi tạo ngẫu nhiên các genes
     * @param rng Random number generator
     */
    void randomize(std::mt19937& rng);

    /**
     * Lấy node assignment cho NF thứ i
     */
    int getGene(size_t index) const;

    /**
     * Đặt node assignment cho NF thứ i
     */
    void setGene(size_t index, int node_id);

    /**
     * Lấy toàn bộ genes
     */
    const std::vector<int>& getGenes() const { return genes_; }
    std::vector<int>& getGenes() { return genes_; }

    /**
     * Số lượng NFs (kích thước chromosome)
     */
    size_t size() const { return genes_.size(); }

    /**
     * Số nodes khả dụng
     */
    size_t getNumNodes() const { return num_nodes_; }

    // === Fitness ===
    double getFitness() const { return fitness_; }
    void setFitness(double f) { fitness_ = f; }
    
    bool isFeasible() const { return feasible_; }
    void setFeasible(bool f) { feasible_ = f; }

    // === Fitness sub-scores (for analysis) ===
    double getQosScore() const { return qos_score_; }
    void setQosScore(double s) { qos_score_ = s; }
    
    double getEnergyScore() const { return energy_score_; }
    void setEnergyScore(double s) { energy_score_ = s; }
    
    double getLoadBalanceScore() const { return lb_score_; }
    void setLoadBalanceScore(double s) { lb_score_ = s; }

    // === Comparison operators (for sorting) ===
    bool operator<(const Chromosome& other) const {
        return fitness_ < other.fitness_;
    }
    bool operator>(const Chromosome& other) const {
        return fitness_ > other.fitness_;
    }

    // === Serialization (for MPI transfer) ===
    std::vector<int> serialize() const;
    static Chromosome deserialize(const std::vector<int>& data, size_t num_nodes);

    // === Debug ===
    void print(std::ostream& os = std::cout) const;

private:
    std::vector<int> genes_;        // genes[i] = node_id for NF i
    size_t num_nodes_ = 0;         // Số nodes khả dụng
    
    double fitness_ = 0.0;         // Tổng fitness score
    bool feasible_ = true;         // Giải pháp có khả thi không
    
    // Sub-scores
    double qos_score_ = 0.0;
    double energy_score_ = 0.0;
    double lb_score_ = 0.0;
};

} // namespace pga
