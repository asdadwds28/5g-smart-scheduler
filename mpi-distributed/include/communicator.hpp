#pragma once

#include <vector>
#include <mpi.h>

namespace pga {
namespace mpi {

/**
 * MPI Communicator wrapper cho việc trao đổi Chromosomes giữa Islands.
 * Đơn giản hóa các MPI calls phức tạp.
 */
class Communicator {
public:
    Communicator();
    ~Communicator();
    
    // Không cho phép copy
    Communicator(const Communicator&) = delete;
    Communicator& operator=(const Communicator&) = delete;
    
    /**
     * Khởi tạo MPI (gọi MPI_Init)
     */
    static void init(int& argc, char**& argv);
    
    /**
     * Kết thúc MPI (gọi MPI_Finalize)
     */
    static void finalize();
    
    /**
     * Lấy rank (ID) của process hiện tại
     */
    int getRank() const { return rank_; }
    
    /**
     * Lấy tổng số processes
     */
    int getSize() const { return size_; }
    
    /**
     * Kiểm tra có phải master process không
     */
    bool isMaster() const { return rank_ == 0; }
    
    /**
     * Gửi dữ liệu chromosome (serialized) tới process dest
     */
    void sendChromosomeData(const std::vector<int>& data, int dest, int tag = 0);
    
    /**
     * Nhận dữ liệu chromosome từ process source
     */
    std::vector<int> recvChromosomeData(int source, int tag = 0);
    
    /**
     * Non-blocking send
     */
    MPI_Request asyncSendChromosomeData(const std::vector<int>& data, int dest, int tag = 0);
    
    /**
     * Barrier - đồng bộ tất cả processes
     */
    void barrier();
    
    /**
     * Broadcast fitness value từ master
     */
    double broadcastBestFitness(double local_best);
    
    /**
     * Gather best fitness từ tất cả processes
     */
    std::vector<double> gatherFitness(double local_fitness);

private:
    int rank_;
    int size_;
    MPI_Comm comm_;
};

} // namespace mpi
} // namespace pga
