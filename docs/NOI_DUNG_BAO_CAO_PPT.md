# 📊 NỘI DUNG BÁO CÁO POWERPOINT (10 SLIDES)
## Đề tài: Hệ Thống Lập Lịch Thông Minh cho 5G Network Slicing — Parallel GA

---

## SLIDE 1: TRANG BÌA

```
HỆ THỐNG LẬP LỊCH THÔNG MINH CHO 5G NETWORK SLICING
TRÊN KUBERNETES SỬ DỤNG THUẬT TOÁN TIẾN HÓA SONG SONG

NHÓM: [Số nhóm]
THÀNH VIÊN: [5 người + vai trò]
GVHD: [Tên]
```

---

## SLIDE 2: BÀI TOÁN

**5G Network Slicing:** Chia 1 hạ tầng vật lý → nhiều mạng ảo (slice)

```
  ┌──────────┐  ┌─────────────┐  ┌─────────────┐
  │  eMBB    │  │   URLLC     │  │   mMTC      │
  │ Phim 4K  │  │ Xe tự hành  │  │ IoT sensors │
  │ BW cao   │  │ Delay <5ms  │  │ Nhiều TB    │
  └──────────┘  └─────────────┘  └─────────────┘
        ↓               ↓               ↓
  Mỗi slice gồm các Network Functions (AMF, SMF, UPF...)
  chạy dưới dạng Pod trên Kubernetes
```

**Bài toán NF Placement:**
- Input: N Network Functions + M Worker Nodes + yêu cầu QoS
- Output: NF_i → Node_j sao cho tối ưu QoS + Energy + LoadBalance
- Là bài toán **NP-Hard**: 20 NFs × 5 Nodes = 5²⁰ = 95 nghìn tỷ tổ hợp
- K8s Default Scheduler: tuần tự, quy tắc đơn giản → không tối ưu cho 5G

---

## SLIDE 3: GIẢI PHÁP — PARALLEL GENETIC ALGORITHM

**Áp dụng kỹ thuật Lập trình song song:**

- **Shared-Memory Model & Threads (OpenMP):** Song song hóa quá trình đánh giá Fitness trên nhiều CPU cores.
- **Confronting Race Conditions:** Đảm bảo an toàn luồng khi cập nhật quần thể bằng cách tính toán độc lập (`#pragma omp parallel for`), không chia sẻ biến ghi chung.
- **Domain Decompositions (Phân rã miền):** Chia nhỏ không gian tìm kiếm thành các đảo (Island Model - MPI) chạy phân tán trên nhiều máy.

```cpp
// Song song hóa fitness evaluation (tránh Race Conditions)
#pragma omp parallel for schedule(dynamic)
for (int i = 0; i < population.size(); i++)
    evaluate(population[i]); // Các cá thể được đánh giá hoàn toàn độc lập
```

---

## SLIDE 4: KIẾN TRÚC HỆ THỐNG

```
┌──────────────────────────────────────────────────┐
│              DASHBOARD (React + D3.js)           │
└───────────────────────┬──────────────────────────┘
                        │
┌───────────────────────▼──────────────────────────┐
│         CUSTOM SCHEDULER (Go)                     │
│    Data Collector ──▶ Scheduler Extender          │
└───────────────────────┬──────────────────────────┘
                        │ gRPC
┌───────────────────────▼──────────────────────────┐
│         PGA ENGINE (C++17)                        │
│  Sequential GA │ Parallel GA (OMP) │ MPI Islands  │
└───────────────────────┬──────────────────────────┘
                        │
┌───────────────────────▼──────────────────────────┐
│      KUBERNETES + Free5GC + Prometheus            │
│   [Node 1]  [Node 2]  [Node 3]  [Node 4]         │
└──────────────────────────────────────────────────┘

Luồng: Slice request → Scheduler lấy metrics
     → PGA tìm node tối ưu → Deploy Pod
```

---

## SLIDE 5: NHỮNG GÌ ĐÃ LÀM ĐƯỢC

```
📂 ~40 files source code  |  ~2500 dòng C++

✅ PGA Engine (C++17 + OpenMP)  — Build, Test, Benchmark THÀNH CÔNG
✅ MPI Island Model             — Code hoàn chỉnh (communicator,
                                  migration, island_model)
✅ Infrastructure configs       — K8s setup scripts + Free5GC helm
                                  + 3 network slice definitions
✅ Benchmark & Simulation       — Workload generator + benchmark tool
✅ Dashboard visualization      — Trang web hiển thị kết quả
⬜ Custom Scheduler (Go)        — Đang phát triển
```

---

## SLIDE 6: KẾT QUẢ GA — TÌM ĐƯỢC GIẢI PHÁP TỐT

**Bài toán: 20 NFs, 5 Nodes, Pop=200, Gen=100**

```
Hội tụ:
  Gen   0: fitness = 0.6424  (ngẫu nhiên)
  Gen  20: fitness = 0.6697  (cải thiện nhanh)
  Gen 100: fitness = 0.6712  (hội tụ)

Kết quả cuối:
  ┌─────────────────────────────────────────┐
  │  QoS Score:     0.95 (95% NFs đạt)     │
  │  Load Balance:  0.97 (phân bố rất đều) │
  │  Thời gian:     10 ms                   │
  └─────────────────────────────────────────┘

Placement: 20 NFs phân đều trên 5 nodes
  Node 0: SMF_1, NSSF_6, AMF_10, PCF_14    (CPU 45%)
  Node 1: AMF_0, AUSF_7, NSSF_16, UDM_17   (CPU 52%)
  Node 2: PCF_5, UPF_8, NRF_9, UDM_15      (CPU 55%)
  Node 3: NRF_3, UDM_4, SMF_13, UPF_18     (CPU 48%)
  Node 4: UPF_2, PCF_11, AMF_12            (CPU 42%)
```

Unit Tests: **7/7 PASSED** ✅

---

## SLIDE 7: ĐÁNH GIÁ HIỆU NĂNG SONG SONG (PERFORMANCE ANALYSIS)

**Kết quả Benchmark thực tế:** 16 CPU cores, GCC 15.2, OpenMP 4.5

```
╔══════╦═══════╦═══════╦══════════╦══════════╦═══════════╗
║  NFs ║ Nodes ║  Pop  ║ Seq (ms) ║ Par (ms) ║  Speedup  ║
╠══════╬═══════╬═══════╬══════════╬══════════╬═══════════╣
║   10 ║     3 ║   100 ║      2.6 ║    125.4 ║   0.02x   ║
║   20 ║     5 ║   200 ║      6.7 ║     10.6 ║   0.63x   ║
║   50 ║    10 ║   500 ║     46.6 ║     44.1 ║   1.06x   ║
║  100 ║    15 ║   500 ║     71.2 ║     52.2 ║   1.36x ✅║
╚══════╩═══════╩═══════╩══════════╩══════════╩═══════════╝

Thread Scaling (NFs=50) & Hiệu suất (Efficiency):
  1 thread:  40.1ms  (Speedup = 1.00x, Efficiency = 100%)
  2 threads: 37.0ms  (Speedup = 1.08x, Efficiency = 54%)
  4 threads: 30.2ms  (Speedup = 1.33x, Efficiency = 33%) ← Tối ưu nhất
  8 threads: 31.1ms  (Speedup = 1.29x, Efficiency = 16%)
```

**Đánh giá theo Định luật Amdahl (Amdahl's Law):**
- **Bài toán nhỏ (10-20 NFs):** Overhead tạo thread vượt quá lợi ích tính toán → Speedup < 1.
- **Bài toán lớn (100 NFs):** Thời gian tính fitness tăng → tỷ lệ code song song tăng → đạt Speedup = 1.36x.
- **Thực tế 5G (1000+ NFs):** Overhead tạo thread sẽ rất nhỏ so với khối lượng tính toán → kỳ vọng đạt hiệu suất song song rất cao.

---

## SLIDE 8: MPI ISLAND MODEL (ĐÃ CODE)

```
Kiến trúc: Mỗi MPI process = 1 đảo GA + OpenMP bên trong

  ┌──────────────┐       ┌──────────────┐
  │   Island 0   │──5──▶ │   Island 1   │
  │  OMP 4 cores │ best  │  OMP 4 cores │
  └──────┬───────┘       └──────┬───────┘
         ▲                      │
  ┌──────┴───────┐       ┌──────▼───────┐
  │   Island 3   │◀──5── │   Island 2   │
  │  OMP 4 cores │ best  │  OMP 4 cores │
  └──────────────┘       └──────────────┘

Đã implement:
  • communicator.cpp — MPI_Sendrecv, Allreduce, Bcast
  • migration.cpp — Ring topology, top-5 best migration
  • island_model.cpp — Hybrid MPI+OpenMP evolution loop
  • Chromosome serialize/deserialize cho MPI transfer

Chạy: mpirun -np 4 ./island_model_main 50 10
```

---

## SLIDE 9: DEMO

```
1. Build project:
   cd pga-engine/build && cmake .. && make

2. Chạy Unit Tests:
   ./test_fitness && ./test_operators

3. Chạy Sequential GA:
   ./pga_sequential 20 5 200 100

4. Chạy Benchmark Seq vs Parallel:
   ./benchmark

5. Dashboard web:
   Mở dashboard/index.html trên trình duyệt
```

---

## SLIDE 10: KẾT LUẬN & BƯỚC TIẾP THEO

**Đã đạt được:**
- ✅ GA tìm được placement với QoS=95%, LoadBalance=97%
- ✅ Song song OpenMP hoạt động, speedup 1.36x (100 NFs)
- ✅ Island Model MPI code hoàn chỉnh
- ✅ Infrastructure configs cho K8s + Free5GC + 3 slices

**Bước tiếp theo:**
- Cài OpenMPI → build & test Island Model
- Tối ưu fitness function → tăng speedup
- Viết Custom K8s Scheduler (Go)
- Deploy cluster thực + Free5GC
- Hoàn thiện Dashboard
