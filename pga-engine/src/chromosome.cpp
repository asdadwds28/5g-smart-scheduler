#include "chromosome.hpp"
#include <algorithm>
#include <stdexcept>
#include <iomanip>

namespace pga {

Chromosome::Chromosome(size_t num_nfs, size_t num_nodes)
    : genes_(num_nfs, 0), num_nodes_(num_nodes) {
    if (num_nodes == 0) {
        throw std::invalid_argument("Number of nodes must be > 0");
    }
}

void Chromosome::randomize(std::mt19937& rng) {
    std::uniform_int_distribution<int> dist(0, static_cast<int>(num_nodes_) - 1);
    for (auto& gene : genes_) {
        gene = dist(rng);
    }
}

int Chromosome::getGene(size_t index) const {
    if (index >= genes_.size()) {
        throw std::out_of_range("Gene index out of range");
    }
    return genes_[index];
}

void Chromosome::setGene(size_t index, int node_id) {
    if (index >= genes_.size()) {
        throw std::out_of_range("Gene index out of range");
    }
    if (node_id < 0 || static_cast<size_t>(node_id) >= num_nodes_) {
        throw std::invalid_argument("Invalid node_id");
    }
    genes_[index] = node_id;
}

std::vector<int> Chromosome::serialize() const {
    // Format: [num_nodes, num_genes, gene0, gene1, ..., fitness*1000]
    std::vector<int> data;
    data.reserve(genes_.size() + 3);
    data.push_back(static_cast<int>(num_nodes_));
    data.push_back(static_cast<int>(genes_.size()));
    for (int g : genes_) {
        data.push_back(g);
    }
    // Encode fitness as integer (multiply by 1000 for precision)
    data.push_back(static_cast<int>(fitness_ * 1000));
    return data;
}

Chromosome Chromosome::deserialize(const std::vector<int>& data, size_t num_nodes) {
    if (data.size() < 3) {
        throw std::invalid_argument("Invalid serialized chromosome data");
    }
    size_t stored_num_nodes = static_cast<size_t>(data[0]);
    size_t num_genes = static_cast<size_t>(data[1]);
    
    Chromosome chrom(num_genes, stored_num_nodes);
    for (size_t i = 0; i < num_genes; i++) {
        chrom.genes_[i] = data[2 + i];
    }
    chrom.fitness_ = static_cast<double>(data[2 + num_genes]) / 1000.0;
    return chrom;
}

void Chromosome::print(std::ostream& os) const {
    os << "Chromosome[";
    for (size_t i = 0; i < genes_.size(); i++) {
        if (i > 0) os << ", ";
        os << "NF" << i << "→N" << genes_[i];
    }
    os << "] fitness=" << std::fixed << std::setprecision(4) << fitness_;
    if (!feasible_) os << " (INFEASIBLE)";
    os << "\n";
    os << "  QoS=" << qos_score_ << " Energy=" << energy_score_ 
       << " LB=" << lb_score_ << "\n";
}

} // namespace pga
