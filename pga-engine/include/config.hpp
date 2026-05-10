#pragma once

#include <cstddef>
#include <string>

namespace pga {

/**
 * Cấu hình cho thuật toán Parallel Genetic Algorithm
 * 
 * Các tham số được thiết kế cho bài toán 5G Network Function Placement:
 * - Quần thể đủ lớn để đảm bảo đa dạng di truyền
 * - Tỷ lệ mutation thấp để duy trì convergence
 * - Elitism giữ lại cá thể tốt nhất qua các thế hệ
 */
struct GAConfig {
    // === Population Parameters ===
    size_t population_size = 200;       // Kích thước quần thể
    size_t num_generations = 500;       // Số thế hệ tối đa
    size_t elitism_count = 5;           // Số cá thể elite giữ lại
    
    // === Genetic Operator Rates ===
    double crossover_rate = 0.85;       // Tỷ lệ crossover
    double mutation_rate = 0.05;        // Tỷ lệ mutation
    double adaptive_mutation = true;    // Tự điều chỉnh mutation rate
    
    // === Selection Parameters ===
    size_t tournament_size = 5;         // Kích thước tournament selection
    
    // === Convergence Criteria ===
    double convergence_threshold = 1e-6;  // Ngưỡng hội tụ
    size_t stagnation_limit = 50;         // Số thế hệ không cải thiện → dừng
    
    // === Parallelism (OpenMP) ===
    int num_threads = 0;                // 0 = auto-detect số cores
    
    // === Problem-Specific ===
    size_t num_network_functions = 0;   // Số NFs cần đặt (AMF, SMF, UPF, ...)
    size_t num_nodes = 0;               // Số worker nodes trong cluster
    
    // === Fitness Weights (Multi-objective) ===
    double weight_qos = 0.4;            // Trọng số Quality of Service
    double weight_energy = 0.3;         // Trọng số tiết kiệm năng lượng
    double weight_load_balance = 0.3;   // Trọng số cân bằng tải
    
    // === Logging ===
    bool verbose = false;
    size_t log_interval = 10;           // Log mỗi N thế hệ
};

/**
 * Thông tin về một Network Function (NF) trong 5G Core
 */
struct NetworkFunction {
    std::string name;           // Tên NF: "AMF", "SMF", "UPF", etc.
    std::string slice_type;     // Loại slice: "eMBB", "URLLC", "mMTC"
    
    // Resource requirements
    double cpu_request;         // CPU cores yêu cầu
    double memory_request;      // Memory (MB) yêu cầu
    double bandwidth_request;   // Bandwidth (Mbps) yêu cầu
    
    // QoS requirements
    double max_latency_ms;      // Latency tối đa cho phép (ms)
    double min_throughput_mbps; // Throughput tối thiểu (Mbps)
    
    // Priority (higher = more important)
    int priority = 1;
};

/**
 * Thông tin về một Worker Node trong Kubernetes cluster
 */
struct NodeInfo {
    std::string name;           // Tên node: "worker-1", "worker-2", etc.
    
    // Resource capacity
    double cpu_capacity;        // Tổng CPU cores
    double memory_capacity;     // Tổng Memory (MB)
    double bandwidth_capacity;  // Tổng Bandwidth (Mbps)
    
    // Current utilization (real-time from Prometheus)
    double cpu_used;            // CPU đang sử dụng
    double memory_used;         // Memory đang sử dụng
    double bandwidth_used;      // Bandwidth đang sử dụng
    
    // Network characteristics
    double base_latency_ms;     // Latency cơ bản của node (ms)
    double power_consumption_w; // Công suất tiêu thụ (Watts)
    
    // Computed available resources
    double cpu_available() const { return cpu_capacity - cpu_used; }
    double memory_available() const { return memory_capacity - memory_used; }
    double bandwidth_available() const { return bandwidth_capacity - bandwidth_used; }
};

/**
 * Cấu hình cho Island Model (MPI)
 */
struct IslandConfig {
    size_t num_islands = 4;              // Số đảo (= số MPI processes)
    size_t migration_interval = 10;      // Migrate mỗi N thế hệ
    size_t migration_size = 5;           // Số cá thể migrate
    std::string topology = "ring";       // "ring", "full", "random"
    bool async_migration = false;        // Migration bất đồng bộ
};

} // namespace pga
