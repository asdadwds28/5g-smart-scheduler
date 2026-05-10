#!/bin/bash
# ================================================================
# setup.sh - Thiết lập cụm Kubernetes cho 5G Smart Scheduler
# 
# Hỗ trợ 2 mode:
#   - minikube: Cho development (1 máy)
#   - kubeadm:  Cho production (multi-node)
# 
# Usage: ./setup.sh [minikube|kubeadm]
# ================================================================

set -euo pipefail

MODE="${1:-minikube}"
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"

echo "╔══════════════════════════════════════════════════╗"
echo "║   5G Smart Scheduler - K8s Cluster Setup        ║"
echo "║   Mode: $MODE                                   ║"
echo "╚══════════════════════════════════════════════════╝"

# ========================================
# Minikube Setup (Development)
# ========================================
setup_minikube() {
    echo "Setting up Minikube cluster..."
    
    # Check if minikube is installed
    if ! command -v minikube &> /dev/null; then
        echo "Installing minikube..."
        curl -LO https://storage.googleapis.com/minikube/releases/latest/minikube-linux-amd64
        sudo install minikube-linux-amd64 /usr/local/bin/minikube
        rm minikube-linux-amd64
    fi
    
    # Start minikube with enough resources
    minikube start \
        --cpus=4 \
        --memory=8192 \
        --disk-size=50g \
        --driver=docker \
        --kubernetes-version=v1.28.0 \
        --nodes=3 \
        --addons=metrics-server
    
    # Enable addons
    minikube addons enable ingress
    minikube addons enable dashboard
    
    echo "✅ Minikube cluster ready!"
    echo "   Nodes: $(kubectl get nodes --no-headers | wc -l)"
    kubectl get nodes
}

# ========================================
# Install Monitoring Stack
# ========================================
install_monitoring() {
    echo ""
    echo "Installing Prometheus + Grafana..."
    
    # Add Helm repos
    helm repo add prometheus-community https://prometheus-community.github.io/helm-charts
    helm repo add grafana https://grafana.github.io/helm-charts
    helm repo update
    
    # Install Prometheus
    kubectl create namespace monitoring --dry-run=client -o yaml | kubectl apply -f -
    
    helm upgrade --install prometheus prometheus-community/kube-prometheus-stack \
        --namespace monitoring \
        --set prometheus.prometheusSpec.retention=7d \
        --set grafana.adminPassword=admin \
        --wait
    
    echo "✅ Monitoring stack installed!"
    echo "   Grafana: kubectl port-forward -n monitoring svc/prometheus-grafana 3000:80"
    echo "   Prometheus: kubectl port-forward -n monitoring svc/prometheus-kube-prometheus-prometheus 9090:9090"
}

# ========================================
# Install Free5GC
# ========================================
install_free5gc() {
    echo ""
    echo "Installing Free5GC on Kubernetes..."
    
    kubectl create namespace free5gc --dry-run=client -o yaml | kubectl apply -f -
    
    # Add Free5GC Helm chart
    helm repo add towards5gs https://raw.githubusercontent.com/Orange-OpenSource/towards5gs-helm/main/repo/
    helm repo update
    
    # Install Free5GC
    helm upgrade --install free5gc towards5gs/free5gc \
        --namespace free5gc \
        -f "${SCRIPT_DIR}/../free5gc/helm-values.yaml" \
        --wait --timeout=600s
    
    echo "✅ Free5GC installed!"
    kubectl get pods -n free5gc
}

# ========================================
# Install MPI Operator
# ========================================
install_mpi_operator() {
    echo ""
    echo "Installing MPI Operator..."
    
    kubectl apply -f https://raw.githubusercontent.com/kubeflow/mpi-operator/master/deploy/v2beta1/mpi-operator.yaml
    
    echo "✅ MPI Operator installed!"
}

# ========================================
# Main
# ========================================
case "$MODE" in
    minikube)
        setup_minikube
        ;;
    kubeadm)
        echo "kubeadm setup requires manual configuration."
        echo "See docs/architecture.md for instructions."
        exit 0
        ;;
    *)
        echo "Usage: $0 [minikube|kubeadm]"
        exit 1
        ;;
esac

# Common installations
install_monitoring
install_free5gc
install_mpi_operator

echo ""
echo "╔══════════════════════════════════════════════════╗"
echo "║   ✅ Setup Complete!                            ║"
echo "╚══════════════════════════════════════════════════╝"
echo ""
echo "Next steps:"
echo "  1. Apply network slices: kubectl apply -f infrastructure/free5gc/network-slices/"
echo "  2. Deploy custom scheduler: kubectl apply -f scheduler/deploy/"
echo "  3. Start dashboard: cd dashboard && npm run dev"
