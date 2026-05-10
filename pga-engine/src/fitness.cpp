#include "fitness.hpp"
#include <cmath>
#include <algorithm>
#include <numeric>
#include <omp.h>

namespace pga {

FitnessEvaluator::FitnessEvaluator(
    const std::vector<NetworkFunction>& nfs,
    const std::vector<NodeInfo>& nodes,
    const GAConfig& config)
    : nfs_(nfs), nodes_(nodes), config_(config) {}

double FitnessEvaluator::evaluate(Chromosome& chrom) const {
    // Kiểm tra constraints trước
    double violation = checkConstraints(chrom);
    
    if (violation > 0.0) {
        chrom.setFeasible(false);
        double penalty = -PENALTY_BASE * (1.0 + violation);
        chrom.setFitness(penalty);
        return penalty;
    }
    
    chrom.setFeasible(true);
    
    // Tính các sub-scores
    double qos = calculateQoS(chrom);
    double energy = calculateEnergy(chrom);
    double lb = calculateLoadBalance(chrom);
    
    chrom.setQosScore(qos);
    chrom.setEnergyScore(energy);
    chrom.setLoadBalanceScore(lb);
    
    // Weighted sum
    double fitness = config_.weight_qos * qos 
                   + config_.weight_energy * energy 
                   + config_.weight_load_balance * lb;
    
    chrom.setFitness(fitness);
    return fitness;
}

void FitnessEvaluator::evaluateParallel(
    std::vector<Chromosome>& population, int num_threads) const {
    
    if (num_threads > 0) {
        omp_set_num_threads(num_threads);
    }
    
    #pragma omp parallel for schedule(dynamic)
    for (size_t i = 0; i < population.size(); i++) {
        evaluate(population[i]);
    }
}

double FitnessEvaluator::calculateQoS(const Chromosome& chrom) const {
    double total_score = 0.0;
    double total_weight = 0.0;
    
    for (size_t i = 0; i < nfs_.size(); i++) {
        const auto& nf = nfs_[i];
        int node_id = chrom.getGene(i);
        const auto& node = nodes_[node_id];
        
        double weight = static_cast<double>(nf.priority);
        total_weight += weight;
        
        // Latency score: 1.0 nếu node latency < max_latency
        double latency_ratio = node.base_latency_ms / nf.max_latency_ms;
        double latency_score = (latency_ratio <= 1.0) ? 
            (1.0 - 0.5 * latency_ratio) :  // Trong giới hạn
            std::max(0.0, 1.0 - latency_ratio); // Vi phạm (giảm mạnh)
        
        // Bandwidth score
        double bw_available = node.bandwidth_available();
        double bw_ratio = nf.bandwidth_request / std::max(bw_available, 1.0);
        double bw_score = (bw_ratio <= 1.0) ? 
            (1.0 - 0.3 * bw_ratio) : 
            std::max(0.0, 1.0 - bw_ratio);
        
        total_score += weight * (0.6 * latency_score + 0.4 * bw_score);
    }
    
    return (total_weight > 0) ? (total_score / total_weight) : 0.0;
}

double FitnessEvaluator::calculateEnergy(const Chromosome& chrom) const {
    // Đếm số nodes đang active (có ít nhất 1 NF)
    std::vector<bool> active(nodes_.size(), false);
    for (size_t i = 0; i < chrom.size(); i++) {
        active[chrom.getGene(i)] = true;
    }
    
    size_t active_count = std::count(active.begin(), active.end(), true);
    
    // Tính tổng power consumption của các active nodes
    double total_power = 0.0;
    double max_power = 0.0;
    for (size_t i = 0; i < nodes_.size(); i++) {
        max_power += nodes_[i].power_consumption_w;
        if (active[i]) {
            total_power += nodes_[i].power_consumption_w;
        }
    }
    
    // Score: ít power tiêu thụ hơn = tốt hơn
    double power_ratio = (max_power > 0) ? (total_power / max_power) : 1.0;
    
    // Bonus cho consolidation (ít node active)
    double consolidation_bonus = 1.0 - (static_cast<double>(active_count) / nodes_.size());
    
    return 0.6 * (1.0 - power_ratio) + 0.4 * consolidation_bonus;
}

double FitnessEvaluator::calculateLoadBalance(const Chromosome& chrom) const {
    auto usage = computeNodeUsage(chrom);
    
    // Tính CPU utilization trên mỗi node
    std::vector<double> cpu_utils;
    for (size_t i = 0; i < nodes_.size(); i++) {
        double total_cpu = nodes_[i].cpu_used + usage[i].cpu_total;
        double util = total_cpu / std::max(nodes_[i].cpu_capacity, 1.0);
        cpu_utils.push_back(util);
    }
    
    // Tính Coefficient of Variation (CV) = std_dev / mean
    double mean = std::accumulate(cpu_utils.begin(), cpu_utils.end(), 0.0) / cpu_utils.size();
    
    if (mean < 1e-10) return 1.0; // Không có tải → cân bằng hoàn hảo
    
    double sq_sum = 0.0;
    for (double u : cpu_utils) {
        sq_sum += (u - mean) * (u - mean);
    }
    double std_dev = std::sqrt(sq_sum / cpu_utils.size());
    double cv = std_dev / mean;
    
    // Score: CV thấp = cân bằng tốt
    return std::max(0.0, 1.0 - cv);
}

double FitnessEvaluator::checkConstraints(const Chromosome& chrom) const {
    auto usage = computeNodeUsage(chrom);
    double total_violation = 0.0;
    
    for (size_t i = 0; i < nodes_.size(); i++) {
        const auto& node = nodes_[i];
        
        // CPU constraint
        double cpu_total = node.cpu_used + usage[i].cpu_total;
        if (cpu_total > node.cpu_capacity) {
            total_violation += (cpu_total - node.cpu_capacity) / node.cpu_capacity;
        }
        
        // Memory constraint
        double mem_total = node.memory_used + usage[i].memory_total;
        if (mem_total > node.memory_capacity) {
            total_violation += (mem_total - node.memory_capacity) / node.memory_capacity;
        }
        
        // Bandwidth constraint
        double bw_total = node.bandwidth_used + usage[i].bandwidth_total;
        if (bw_total > node.bandwidth_capacity) {
            total_violation += (bw_total - node.bandwidth_capacity) / node.bandwidth_capacity;
        }
    }
    
    return total_violation;
}

std::vector<FitnessEvaluator::NodeUsage> 
FitnessEvaluator::computeNodeUsage(const Chromosome& chrom) const {
    std::vector<NodeUsage> usage(nodes_.size());
    
    for (size_t i = 0; i < chrom.size(); i++) {
        int node_id = chrom.getGene(i);
        usage[node_id].cpu_total += nfs_[i].cpu_request;
        usage[node_id].memory_total += nfs_[i].memory_request;
        usage[node_id].bandwidth_total += nfs_[i].bandwidth_request;
    }
    
    return usage;
}

void FitnessEvaluator::updateNodeInfo(const std::vector<NodeInfo>& new_nodes) {
    nodes_ = new_nodes;
}

} // namespace pga
