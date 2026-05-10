#include "migration.hpp"
#include <algorithm>
#include <iostream>

namespace pga {
namespace mpi {

Migration::Migration(Communicator& comm, const MigrationPolicy& policy)
    : comm_(comm), policy_(policy) {}

bool Migration::shouldMigrate(size_t generation) const {
    return generation > 0 && (generation % policy_.migration_interval == 0);
}

void Migration::performMigration(std::vector<Chromosome>& local_population, size_t num_nodes) {
    switch (policy_.topology) {
        case MigrationTopology::RING:
            ringMigration(local_population, num_nodes);
            break;
        case MigrationTopology::FULL:
        case MigrationTopology::RANDOM:
            // Fallback to ring for now
            ringMigration(local_population, num_nodes);
            break;
    }
    migration_count_++;
}

void Migration::ringMigration(std::vector<Chromosome>& pop, size_t num_nodes) {
    int rank = comm_.getRank();
    int size = comm_.getSize();
    
    // Ring: send to (rank+1) % size, receive from (rank-1+size) % size
    int dest = (rank + 1) % size;
    int source = (rank - 1 + size) % size;
    
    // Select emigrants
    auto emigrants = selectEmigrants(pop);
    
    // Serialize emigrants
    std::vector<std::vector<int>> send_data;
    for (const auto& em : emigrants) {
        send_data.push_back(em.serialize());
    }
    
    // Pack: [num_emigrants, size1, data1..., size2, data2..., ...]
    std::vector<int> packed;
    packed.push_back(static_cast<int>(send_data.size()));
    for (const auto& sd : send_data) {
        packed.push_back(static_cast<int>(sd.size()));
        packed.insert(packed.end(), sd.begin(), sd.end());
    }
    
    // Exchange using MPI_Sendrecv
    int send_size = static_cast<int>(packed.size());
    int recv_size;
    
    // First exchange sizes
    MPI_Sendrecv(&send_size, 1, MPI_INT, dest, 100,
                 &recv_size, 1, MPI_INT, source, 100,
                 MPI_COMM_WORLD, MPI_STATUS_IGNORE);
    
    // Then exchange data
    std::vector<int> recv_packed(recv_size);
    MPI_Sendrecv(packed.data(), send_size, MPI_INT, dest, 200,
                 recv_packed.data(), recv_size, MPI_INT, source, 200,
                 MPI_COMM_WORLD, MPI_STATUS_IGNORE);
    
    // Unpack immigrants
    std::vector<Chromosome> immigrants;
    size_t idx = 0;
    int num_immigrants = recv_packed[idx++];
    for (int i = 0; i < num_immigrants; i++) {
        int data_size = recv_packed[idx++];
        std::vector<int> chrom_data(recv_packed.begin() + idx, 
                                     recv_packed.begin() + idx + data_size);
        idx += data_size;
        immigrants.push_back(Chromosome::deserialize(chrom_data, num_nodes));
    }
    
    // Integrate immigrants
    integrateImmigrants(pop, immigrants);
}

std::vector<Chromosome> Migration::selectEmigrants(
    const std::vector<Chromosome>& pop) const {
    
    std::vector<Chromosome> emigrants;
    size_t count = std::min(policy_.migration_size, pop.size());
    
    if (policy_.select_best) {
        // Population should already be sorted (best first)
        for (size_t i = 0; i < count; i++) {
            emigrants.push_back(pop[i]);
        }
    }
    
    return emigrants;
}

void Migration::integrateImmigrants(
    std::vector<Chromosome>& pop, 
    const std::vector<Chromosome>& immigrants) {
    
    if (immigrants.empty() || pop.empty()) return;
    
    if (policy_.replace_worst) {
        // Sort descending, replace worst
        std::sort(pop.begin(), pop.end(), std::greater<Chromosome>());
        size_t replace_start = pop.size() - immigrants.size();
        for (size_t i = 0; i < immigrants.size() && (replace_start + i) < pop.size(); i++) {
            pop[replace_start + i] = immigrants[i];
        }
    }
}

} // namespace mpi
} // namespace pga
