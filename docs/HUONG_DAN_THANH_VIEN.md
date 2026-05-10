# 📘 HƯỚNG DẪN ĐỀ TÀI CHO THÀNH VIÊN NHÓM

## Đề tài: Hệ Thống Lập Lịch Thông Minh cho 5G Network Slicing trên Kubernetes sử dụng Thuật Toán Tiến Hóa Song Song

---

## PHẦN 1: HIỂU BÀI TOÁN (Đọc trước khi code!)

### 1.1 Mạng 5G là gì?

Mạng 5G không chỉ là "4G nhanh hơn". Điểm đặc biệt nhất là **Network Slicing** — khả năng chia 1 hạ tầng vật lý thành nhiều "lát cắt" mạng ảo, mỗi lát phục vụ một mục đích khác nhau:

```
┌─────────────────── HẠ TẦNG VẬT LÝ (1 cluster K8s) ───────────────────┐
│                                                                        │
│  ┌──────────────┐  ┌──────────────┐  ┌──────────────┐                 │
│  │  Slice eMBB  │  │ Slice URLLC  │  │ Slice mMTC   │                 │
│  │  (Phim 4K)   │  │ (Xe tự hành) │  │ (IoT sensor) │                 │
│  │              │  │              │  │              │                 │
│  │ Cần: BW cao  │  │ Cần: Latency │  │ Cần: Nhiều   │                 │
│  │ 100 Mbps+    │  │ thấp < 5ms   │  │ kết nối      │                 │
│  └──────────────┘  └──────────────┘  └──────────────┘                 │
└────────────────────────────────────────────────────────────────────────┘
```

### 1.2 Network Function (NF) là gì?

Mỗi "lát cắt" mạng 5G được tạo thành từ các **Network Functions** (NF). Đây là các phần mềm chạy trong container (Pod trên K8s):

| NF | Tên đầy đủ | Vai trò | Ví dụ dễ hiểu |
|----|-----------|---------|---------------|
| **AMF** | Access & Mobility Management | Quản lý kết nối, di chuyển | "Lễ tân khách sạn" |
| **SMF** | Session Management | Quản lý phiên làm việc | "Quản lý phòng" |
| **UPF** | User Plane Function | Truyền dữ liệu thực tế | "Đường ống nước" |
| **NRF** | Network Repository | Đăng ký dịch vụ | "Danh bạ nội bộ" |
| **UDM** | Unified Data Management | Quản lý thuê bao | "Sổ hộ khẩu" |
| **NSSF** | Network Slice Selection | Chọn slice phù hợp | "Bộ phận phân loại khách" |

### 1.3 Bài toán cụ thể chúng ta giải quyết

```
ĐẦU VÀO:
  • 20-200 Network Functions (các Pod cần chạy)
  • 5-20 Worker Nodes (các máy trong cluster K8s)
  • Mỗi NF có yêu cầu: CPU, RAM, Bandwidth, Max Latency
  • Mỗi Node có giới hạn tài nguyên

ĐẦU RA:
  • Bảng phân công: NF_i → Node_j
  • Ví dụ: [AMF→Node2, SMF→Node1, UPF→Node3, ...]

MỤC TIÊU (tối ưu 3 tiêu chí cùng lúc):
  1. QoS (Quality of Service) - Đáp ứng yêu cầu latency, bandwidth
  2. Tiết kiệm năng lượng - Gom NFs vào ít node → tắt node trống
  3. Cân bằng tải - Không node nào quá tải / quá nhàn

TẠI SAO KHÓ:
  • 20 NFs, 5 Nodes → 5^20 = 95,367,431,640,625 cách xếp!
  • Không thể thử hết → Dùng thuật toán di truyền (GA)
  • GA tuần tự quá chậm → Song song hóa (OpenMP + MPI)
```

### 1.4 Tại sao dùng Genetic Algorithm?

GA bắt chước quá trình tiến hóa tự nhiên:

```
Bước 1: Tạo 200 "cách xếp" ngẫu nhiên (quần thể ban đầu)

Bước 2: Chấm điểm mỗi cách (fitness function)
         F = 0.4 × QoS + 0.3 × Energy + 0.3 × LoadBalance

Bước 3: Chọn lọc - giữ lại những cách xếp tốt nhất

Bước 4: Lai ghép (crossover) - kết hợp 2 cách tốt → tạo cách mới
         Cha: [2,0,1,2,1] + Mẹ: [0,1,0,1,2] → Con: [2,0,0,1,1]

Bước 5: Đột biến (mutation) - thay đổi ngẫu nhiên 1-2 vị trí
         [2,0,0,1,1] → [2,0,0,3,1]

Bước 6: Lặp lại bước 2-5 trong 100-500 thế hệ

Kết quả: Cách xếp tốt nhất sau nhiều thế hệ tiến hóa
```

### 1.5 Tại sao cần song song hóa?

| Cách chạy | Thời gian | Giải thích |
|-----------|----------|------------|
| **Tuần tự** | ~2000ms | 1 CPU core đánh giá từng cá thể |
| **OpenMP** (1 máy, 8 cores) | ~300ms | 8 cores đánh giá 8 cá thể cùng lúc |
| **MPI+OpenMP** (4 máy × 8 cores) | ~80ms | 4 "đảo" chạy song song, trao đổi kết quả |

Trong 5G, scheduler phải quyết định trong **mili giây** → bắt buộc phải song song!

---

## PHẦN 2: KIẾN TRÚC HỆ THỐNG

### 2.1 Sơ đồ tổng quan

```
┌─────────────────────────────────────────────────────────────┐
│                    DASHBOARD (React + D3.js)                │
│  • Sơ đồ mạng 5G     • Biểu đồ so sánh Sequential vs     │
│  • Trạng thái nodes     Parallel (thời gian, QoS, ...)     │
└────────────────────────────┬────────────────────────────────┘
                             │ REST API
┌────────────────────────────▼────────────────────────────────┐
│              CUSTOM SCHEDULER (Go)                          │
│  ┌─────────────────┐    ┌───────────────────┐              │
│  │  Data Collector  │    │  Scheduler        │              │
│  │  (Prometheus +   │───▶│  Extender         │              │
│  │   K8s API)       │    │  (Filter/Score)   │              │
│  └─────────────────┘    └───────┬───────────┘              │
└─────────────────────────────────┼──────────────────────────┘
                                  │ gRPC call
┌─────────────────────────────────▼──────────────────────────┐
│              PGA ENGINE (C++17)                             │
│  ┌─────────────┐  ┌──────────────┐  ┌───────────────────┐ │
│  │ Sequential   │  │ Parallel     │  │ MPI Island Model  │ │
│  │ GA (1 core)  │  │ GA (OpenMP)  │  │ (Multi-node)      │ │
│  │ = baseline   │  │ = speedup    │  │ = max performance │ │
│  └─────────────┘  └──────────────┘  └───────────────────┘ │
└────────────────────────────────────────────────────────────┘
                                  ▲
┌─────────────────────────────────┼──────────────────────────┐
│              KUBERNETES CLUSTER                             │
│  ┌──────────┐  ┌──────────┐  ┌──────────┐                 │
│  │ Worker 1 │  │ Worker 2 │  │ Worker 3 │  ...            │
│  │ AMF, NRF │  │ SMF, PCF │  │ UPF, UDM │                 │
│  └──────────┘  └──────────┘  └──────────┘                 │
│              + Free5GC (5G Core) + Prometheus               │
└────────────────────────────────────────────────────────────┘
```

### 2.2 Luồng hoạt động

```
1. Người dùng/Hệ thống tạo yêu cầu Network Slice mới
2. K8s API Server nhận request tạo Pod
3. Custom Scheduler được gọi (thay vì default scheduler)
4. Data Collector lấy metrics hiện tại từ Prometheus (CPU, RAM, Latency)
5. Scheduler gọi PGA Engine với dữ liệu đầu vào
6. PGA Engine chạy Parallel GA → tìm node tốt nhất trong ~100ms
7. Scheduler trả kết quả cho K8s → Pod được schedule lên node đó
8. Dashboard hiển thị kết quả real-time
```

---

## PHẦN 3: PHÂN CÔNG 5 THÀNH VIÊN

### 👷 Thành viên 1: Infrastructure Engineer
**Công nghệ**: Kubernetes, Helm, YAML, Bash
**Công việc**:
- Cài đặt cụm K8s (minikube cho dev, kubeadm cho demo)
- Deploy Free5GC bằng Helm chart
- Cấu hình 3 loại Network Slice
- Cài Prometheus + Grafana

**Files liên quan**: `infrastructure/`
```
infrastructure/
├── k8s-cluster/setup.sh          # Script cài đặt K8s
├── free5gc/
│   ├── helm-values.yaml          # Config Free5GC
│   └── network-slices/
│       ├── embb-slice.yaml       # Slice cho streaming
│       ├── urllc-slice.yaml      # Slice cho xe tự hành
│       └── mmtc-slice.yaml       # Slice cho IoT
└── monitoring/                   # Prometheus + Grafana
```

---

### 🧬 Thành viên 2: Parallel Algorithm Developer (CORE)
**Công nghệ**: C++17, OpenMP, CMake
**Công việc**:
- Viết GA: Chromosome, Fitness, Selection, Crossover, Mutation
- Phiên bản Sequential (baseline) và Parallel (OpenMP)
- Benchmark so sánh speedup

**Files liên quan**: `pga-engine/`
```
pga-engine/
├── include/
│   ├── config.hpp              # Cấu trúc dữ liệu: GAConfig, NetworkFunction, NodeInfo
│   ├── chromosome.hpp          # Mã hóa 1 giải pháp: genes[i] = node_id
│   ├── fitness.hpp             # Hàm chấm điểm: QoS + Energy + LoadBalance
│   ├── genetic_operators.hpp   # Selection, Crossover, Mutation
│   └── population.hpp          # Quản lý quần thể, vòng lặp GA
├── src/                        # Implementation tương ứng
│   ├── pga_sequential.cpp      # Main chạy tuần tự
│   └── pga_parallel.cpp        # Main chạy song song
├── tests/                      # Unit tests
└── benchmarks/                 # Benchmark Sequential vs Parallel
```

**Cách build & chạy**:
```bash
cd pga-engine && mkdir build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
make -j$(nproc)
./pga_sequential 20 5 200 100    # 20 NFs, 5 nodes, pop=200, gen=100
./pga_parallel 20 5 200 100 8    # thêm 8 OpenMP threads
./benchmark                       # So sánh tự động
```

---

### 🔗 Thành viên 3: MPI Distributed Specialist
**Công nghệ**: C++17, MPI (OpenMPI), OpenMP
**Công việc**:
- Xây dựng Island Model: mỗi MPI process = 1 đảo GA
- Migration: trao đổi cá thể tốt nhất giữa các đảo
- Container hóa cho K8s

**Files liên quan**: `mpi-distributed/`
```
mpi-distributed/
├── include/
│   ├── communicator.hpp    # Wrapper MPI: send/recv chromosomes
│   ├── migration.hpp       # Ring topology migration
│   └── island_model.hpp    # Điều phối các đảo
├── src/                    # Implementation
│   └── main_distributed.cpp  # Entry point
└── k8s-mpi/               # MPI Operator trên K8s
```

**Island Model hoạt động thế nào**:
```
   Island 0 (Node 1)          Island 1 (Node 2)
   ┌────────────────┐         ┌────────────────┐
   │ Pop: 100       │ ──────▶ │ Pop: 100       │
   │ OpenMP: 4 cores│ migrate │ OpenMP: 4 cores│
   │ GA chạy độc lập│ best 5  │ GA chạy độc lập│
   └────────────────┘         └───────┬────────┘
          ▲                           │ migrate
          │                           ▼
   ┌──────┴─────────┐         ┌────────────────┐
   │ Island 3       │ ◀────── │ Island 2       │
   │ (Node 4)       │         │ (Node 3)       │
   └────────────────┘         └────────────────┘
   
   Mỗi 10 thế hệ → gửi 5 cá thể tốt nhất cho đảo kế tiếp
```

**Cách build & chạy**:
```bash
cd mpi-distributed && mkdir build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
make -j$(nproc)
mpirun -np 4 ./island_model_main 50 10  # 4 islands, 50 NFs, 10 nodes
```

---

### 🌉 Thành viên 4: Custom Scheduler Developer
**Công nghệ**: Go, Kubernetes API, gRPC
**Công việc**:
- Viết Scheduler Extender cho K8s (HTTP server)
- Thu thập metrics real-time (CPU, RAM, Latency)
- Kết nối với PGA Engine qua gRPC

**Files liên quan**: `scheduler/`
```
scheduler/
├── cmd/scheduler/main.go       # Entry point
├── pkg/
│   ├── extender/
│   │   ├── handler.go          # HTTP endpoints
│   │   ├── filter.go           # Loại node không đủ resource
│   │   └── prioritize.go       # Gọi PGA, cho điểm mỗi node
│   ├── collector/
│   │   ├── metrics.go          # Interface metrics
│   │   ├── prometheus.go       # Query Prometheus
│   │   └── k8s_client.go       # Lấy info từ K8s API
│   └── bridge/
│       └── pga_client.go       # gRPC client gọi PGA Engine
├── config/scheduler-config.yaml
└── deploy/                     # K8s deployment manifests
```

---

### 📊 Thành viên 5: Dashboard Developer
**Công nghệ**: React, TypeScript, D3.js, Vite
**Công việc**:
- Sơ đồ mạng 5G (force-directed graph)
- Biểu đồ so sánh Sequential vs Parallel
- Real-time monitoring

**Files liên quan**: `dashboard/`
```
dashboard/
├── src/
│   ├── components/
│   │   ├── NetworkTopology.tsx       # Sơ đồ nodes + NFs
│   │   ├── SliceManager.tsx          # Tạo/xóa network slices
│   │   ├── PerformanceChart.tsx      # Biểu đồ hiệu năng
│   │   ├── NodeStatus.tsx            # Trạng thái từng node
│   │   └── SchedulerComparison.tsx   # So sánh seq vs parallel
│   ├── hooks/useMetrics.ts
│   └── services/api.ts
└── package.json
```

---

## PHẦN 4: CÁCH LÀM VIỆC NHÓM

### 4.1 Thứ tự ưu tiên
1. **TV1** setup K8s trước → Các TV khác mới có môi trường
2. **TV2** viết GA core → TV3 dựa vào đó để làm MPI
3. **TV4** cần đợi TV2 xong → mới kết nối scheduler
4. **TV5** có thể làm song song (mock data)

### 4.2 Git workflow
```bash
main ─── develop ─── feature/infrastructure
                 ├── feature/pga-engine
                 ├── feature/mpi-distributed
                 ├── feature/scheduler
                 └── feature/dashboard
```

### 4.3 Giao tiếp giữa các phần

```
TV1 → TV4: Cung cấp K8s cluster endpoint + credentials
TV2 → TV3: Cung cấp Population class (import/export individuals)
TV2 → TV4: Cung cấp API chạy GA (input: NFs+Nodes, output: placement)
TV4 → TV5: Cung cấp REST API (metrics, scheduling results)
TV1 → TV5: Cung cấp Prometheus endpoint cho dashboard
```

---

## PHẦN 5: THUẬT NGỮ QUAN TRỌNG

| Thuật ngữ | Giải thích |
|-----------|-----------|
| **Network Slicing** | Chia 1 mạng vật lý thành nhiều mạng ảo |
| **NF (Network Function)** | Thành phần phần mềm của mạng 5G (AMF, SMF, UPF...) |
| **Pod** | Đơn vị nhỏ nhất trên K8s, chứa 1+ container |
| **Scheduler** | Bộ quyết định Pod chạy trên Node nào |
| **Chromosome** | 1 giải pháp mã hóa: genes[i] = node cho NF_i |
| **Fitness** | Điểm đánh giá chất lượng 1 giải pháp |
| **Population** | Tập hợp nhiều chromosomes (quần thể) |
| **Crossover** | Lai ghép 2 giải pháp tốt → tạo giải pháp mới |
| **Mutation** | Thay đổi ngẫu nhiên 1 phần giải pháp |
| **OpenMP** | Thư viện song song hóa trong 1 máy (shared memory) |
| **MPI** | Thư viện song song hóa giữa nhiều máy (distributed) |
| **Island Model** | Chia quần thể thành các đảo, mỗi đảo tiến hóa độc lập |
| **Migration** | Trao đổi cá thể tốt nhất giữa các đảo |
| **QoS** | Quality of Service - Chất lượng dịch vụ |
| **eMBB** | Enhanced Mobile Broadband - Băng thông cao |
| **URLLC** | Ultra-Reliable Low Latency - Độ trễ cực thấp |
| **mMTC** | Massive Machine Type Comm - IoT hàng loạt |
