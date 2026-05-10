#!/usr/bin/env python3
"""
generate_workload.py - Tạo workload giả lập cho 5G Network Slicing

Sinh ra các yêu cầu Network Slice với các đặc tính khác nhau:
  - eMBB: Băng thông cao, latency vừa phải
  - URLLC: Latency cực thấp, bandwidth vừa
  - mMTC: Nhiều kết nối, bandwidth thấp

Output: JSON file chứa danh sách NFs và Nodes
"""

import json
import random
import argparse
import os
from typing import List, Dict

# Slice templates
SLICE_TEMPLATES = {
    "eMBB": {
        "nfs": [
            {"name": "UPF", "cpu": 4.0, "memory": 4096, "bandwidth": 1000, "max_latency": 20, "priority": 2},
            {"name": "SMF", "cpu": 1.0, "memory": 1024, "bandwidth": 30, "max_latency": 30, "priority": 2},
            {"name": "AMF", "cpu": 0.5, "memory": 512, "bandwidth": 10, "max_latency": 50, "priority": 1},
        ]
    },
    "URLLC": {
        "nfs": [
            {"name": "UPF", "cpu": 2.0, "memory": 2048, "bandwidth": 100, "max_latency": 5, "priority": 3},
            {"name": "SMF", "cpu": 1.5, "memory": 1024, "bandwidth": 50, "max_latency": 10, "priority": 3},
            {"name": "AMF", "cpu": 2.0, "memory": 2048, "bandwidth": 100, "max_latency": 5, "priority": 3},
        ]
    },
    "mMTC": {
        "nfs": [
            {"name": "UPF", "cpu": 0.5, "memory": 512, "bandwidth": 10, "max_latency": 100, "priority": 1},
            {"name": "SMF", "cpu": 0.5, "memory": 512, "bandwidth": 10, "max_latency": 100, "priority": 1},
            {"name": "AMF", "cpu": 0.5, "memory": 512, "bandwidth": 10, "max_latency": 100, "priority": 1},
        ]
    }
}


def generate_nfs(num_slices: int, slice_distribution: Dict[str, float] = None) -> List[Dict]:
    """Generate Network Functions for given number of slices"""
    if slice_distribution is None:
        slice_distribution = {"eMBB": 0.5, "URLLC": 0.3, "mMTC": 0.2}
    
    nfs = []
    nf_id = 0
    
    for _ in range(num_slices):
        # Choose slice type based on distribution
        r = random.random()
        cumulative = 0
        slice_type = "eMBB"
        for stype, prob in slice_distribution.items():
            cumulative += prob
            if r <= cumulative:
                slice_type = stype
                break
        
        template = SLICE_TEMPLATES[slice_type]
        for nf_template in template["nfs"]:
            nf = {
                "id": nf_id,
                "name": f"{nf_template['name']}_{nf_id}",
                "slice_type": slice_type,
                "cpu_request": nf_template["cpu"] * (0.8 + random.random() * 0.4),
                "memory_request": nf_template["memory"] * (0.8 + random.random() * 0.4),
                "bandwidth_request": nf_template["bandwidth"] * (0.8 + random.random() * 0.4),
                "max_latency_ms": nf_template["max_latency"],
                "min_throughput_mbps": nf_template["bandwidth"] * 0.5,
                "priority": nf_template["priority"],
            }
            nfs.append(nf)
            nf_id += 1
    
    return nfs


def generate_nodes(num_nodes: int, heterogeneous: bool = True) -> List[Dict]:
    """Generate Worker Node configurations"""
    nodes = []
    
    for i in range(num_nodes):
        if heterogeneous:
            # Different node types
            node_types = [
                {"cpu": 8, "memory": 16384, "bandwidth": 10000, "power": 150},
                {"cpu": 16, "memory": 32768, "bandwidth": 25000, "power": 250},
                {"cpu": 32, "memory": 65536, "bandwidth": 40000, "power": 400},
            ]
            ntype = node_types[i % len(node_types)]
        else:
            ntype = {"cpu": 16, "memory": 32768, "bandwidth": 10000, "power": 200}
        
        node = {
            "id": i,
            "name": f"worker-{i+1}",
            "cpu_capacity": float(ntype["cpu"]),
            "memory_capacity": float(ntype["memory"]),
            "bandwidth_capacity": float(ntype["bandwidth"]),
            "cpu_used": random.uniform(0.5, ntype["cpu"] * 0.3),
            "memory_used": random.uniform(512, ntype["memory"] * 0.2),
            "bandwidth_used": random.uniform(100, ntype["bandwidth"] * 0.1),
            "base_latency_ms": random.uniform(0.5, 3.0),
            "power_consumption_w": float(ntype["power"]),
        }
        nodes.append(node)
    
    return nodes


def main():
    parser = argparse.ArgumentParser(description="Generate 5G workload for benchmarking")
    parser.add_argument("--slices", type=int, default=10, help="Number of network slices")
    parser.add_argument("--nodes", type=int, default=5, help="Number of worker nodes")
    parser.add_argument("--output", type=str, default="workload.json", help="Output file")
    parser.add_argument("--seed", type=int, default=42, help="Random seed")
    args = parser.parse_args()
    
    random.seed(args.seed)
    
    nfs = generate_nfs(args.slices)
    nodes = generate_nodes(args.nodes)
    
    workload = {
        "metadata": {
            "num_slices": args.slices,
            "num_nfs": len(nfs),
            "num_nodes": args.nodes,
            "seed": args.seed,
        },
        "network_functions": nfs,
        "nodes": nodes,
    }
    
    output_path = os.path.join(os.path.dirname(__file__), args.output)
    with open(output_path, "w") as f:
        json.dump(workload, f, indent=2)
    
    print(f"Generated workload:")
    print(f"  Slices: {args.slices}")
    print(f"  NFs:    {len(nfs)}")
    print(f"  Nodes:  {args.nodes}")
    print(f"  Output: {output_path}")
    
    # Print slice distribution
    slice_counts = {}
    for nf in nfs:
        slice_counts[nf["slice_type"]] = slice_counts.get(nf["slice_type"], 0) + 1
    print(f"  Distribution: {slice_counts}")


if __name__ == "__main__":
    main()
