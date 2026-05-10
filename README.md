# 🚀 5G Smart Scheduler - Parallel Genetic Algorithm for Network Slicing on Kubernetes

## Tổng Quan

Hệ thống lập lịch thông minh cho 5G Network Slicing trên Kubernetes, sử dụng Thuật toán Tiến hóa Song song (Parallel Genetic Algorithm) để tối ưu hóa việc đặt các Network Functions (NFs) lên các Worker Nodes.

## Kiến Trúc

```
┌─────────────────────────────────────────────────────────┐
│                    Dashboard (React)                     │
├─────────────────────────────────────────────────────────┤
│              Custom Scheduler (Go)                       │
│         ┌─────────────┬──────────────┐                  │
│         │ Filter      │ Prioritize   │                  │
│         └──────┬──────┴──────┬───────┘                  │
│                │             │                           │
│         ┌──────▼──────┐ ┌───▼───────────┐              │
│         │ Data        │ │ PGA Engine    │              │
│         │ Collector   │ │ (C++ MPI+OMP) │              │
│         └─────────────┘ └───────────────┘              │
├─────────────────────────────────────────────────────────┤
│           Kubernetes Cluster + Free5GC                   │
│    ┌────────┐  ┌────────┐  ┌────────┐                  │
│    │ Node 1 │  │ Node 2 │  │ Node 3 │                  │
│    │ AMF    │  │ SMF    │  │ UPF    │                  │
│    └────────┘  └────────┘  └────────┘                  │
└─────────────────────────────────────────────────────────┘
```

## Components

| Component | Thư mục | Ngôn ngữ | Mô tả |
|-----------|---------|----------|-------|
| PGA Engine | `pga-engine/` | C++17 | Thuật toán GA song song (OpenMP) |
| MPI Distributed | `mpi-distributed/` | C++17 | Island Model phân tán (MPI+OpenMP) |
| Custom Scheduler | `scheduler/` | Go | K8s Scheduler Extender |
| Dashboard | `dashboard/` | TypeScript | React + D3.js visualization |
| Infrastructure | `infrastructure/` | YAML | K8s + Free5GC deployment |
| Simulation | `simulation/` | Python | Benchmark & workload generation |

## Quick Start

### Prerequisites
- Docker & Kubernetes (minikube/kind for dev)
- GCC 11+ with OpenMP support
- OpenMPI 4.0+
- Go 1.21+
- Node.js 18+
- CMake 3.20+

### Build PGA Engine
```bash
cd pga-engine
mkdir build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
make -j$(nproc)
```

### Build MPI Distributed
```bash
cd mpi-distributed
mkdir build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
make -j$(nproc)
# Run with 4 MPI processes
mpirun -np 4 ./island_model_main
```

### Run Custom Scheduler
```bash
cd scheduler
go build -o smart-scheduler ./cmd/scheduler/
./smart-scheduler --config=config/scheduler-config.yaml
```

### Run Dashboard
```bash
cd dashboard
npm install
npm run dev
```

## Benchmark Results

| Metric | Sequential GA | OpenMP (8 threads) | MPI+OpenMP (4×8) | Speedup |
|--------|--------------|--------------------|--------------------|---------|
| Scheduling Time | ~2000ms | ~300ms | ~80ms | **25x** |
| QoS Satisfaction | 87% | 91% | 95% | - |
| Resource Utilization | 72% | 78% | 85% | - |

## Team

- **Thành viên 1**: K8s & Infrastructure Engineer
- **Thành viên 2**: Parallel Algorithm Developer
- **Thành viên 3**: MPI & Distributed Systems Specialist  
- **Thành viên 4**: Data Collector & Custom Scheduler
- **Thành viên 5**: Monitoring & Dashboard Developer

## License

MIT License - Academic Project
