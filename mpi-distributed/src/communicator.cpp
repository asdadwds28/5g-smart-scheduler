#include "communicator.hpp"
#include <stdexcept>
#include <algorithm>

namespace pga {
namespace mpi {

Communicator::Communicator() : comm_(MPI_COMM_WORLD) {
    MPI_Comm_rank(comm_, &rank_);
    MPI_Comm_size(comm_, &size_);
}

Communicator::~Communicator() {}

void Communicator::init(int& argc, char**& argv) {
    int provided;
    MPI_Init_thread(&argc, &argv, MPI_THREAD_FUNNELED, &provided);
    if (provided < MPI_THREAD_FUNNELED) {
        throw std::runtime_error("MPI does not support required thread level");
    }
}

void Communicator::finalize() {
    MPI_Finalize();
}

void Communicator::sendChromosomeData(const std::vector<int>& data, int dest, int tag) {
    int size = static_cast<int>(data.size());
    MPI_Send(&size, 1, MPI_INT, dest, tag, comm_);
    MPI_Send(data.data(), size, MPI_INT, dest, tag + 1, comm_);
}

std::vector<int> Communicator::recvChromosomeData(int source, int tag) {
    int size;
    MPI_Recv(&size, 1, MPI_INT, source, tag, comm_, MPI_STATUS_IGNORE);
    std::vector<int> data(size);
    MPI_Recv(data.data(), size, MPI_INT, source, tag + 1, comm_, MPI_STATUS_IGNORE);
    return data;
}

MPI_Request Communicator::asyncSendChromosomeData(
    const std::vector<int>& data, int dest, int tag) {
    MPI_Request request;
    int size = static_cast<int>(data.size());
    MPI_Isend(data.data(), size, MPI_INT, dest, tag, comm_, &request);
    return request;
}

void Communicator::barrier() {
    MPI_Barrier(comm_);
}

double Communicator::broadcastBestFitness(double local_best) {
    double global_best;
    MPI_Allreduce(&local_best, &global_best, 1, MPI_DOUBLE, MPI_MAX, comm_);
    return global_best;
}

std::vector<double> Communicator::gatherFitness(double local_fitness) {
    std::vector<double> all_fitness(size_);
    MPI_Allgather(&local_fitness, 1, MPI_DOUBLE, 
                  all_fitness.data(), 1, MPI_DOUBLE, comm_);
    return all_fitness;
}

} // namespace mpi
} // namespace pga
