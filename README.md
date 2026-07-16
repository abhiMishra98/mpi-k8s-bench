# mpi-k8s-bench

Benchmarking MPI workloads on Kubernetes — from a trivial ping-pong job up to
a multi-node application run with real speedup analysis.

## Status

A 2-rank MPI ping-pong job (`pingpong.c`) runs successfully via the
[mpi-operator](https://github.com/kubeflow/mpi-operator)'s `MPIJob` CRD:
one launcher pod runs `mpirun`, which SSHes into two worker pods to spawn
the ranks.

- `dockerfile` builds the image (`lucimintu/mpi-pingpong`) from
  `mpioperator/openmpi`, compiling `pingpong.c` and setting up `sshd`.
  The container runs as root — required because both `sshd` (worker) and
  the operator's SSH-key mount (`/root/.ssh`) expect it.
- `pingpong-mpijob.yaml` defines the launcher (`mpirun --allow-run-as-root
  -n 2 pingpong`) and 2 workers.

**Current setup is entirely local**: the "cluster" is [kind](https://kind.sigs.k8s.io/)
running inside Docker Desktop on a single WSL2 machine. Every node
(`desktop-control-plane`, `desktop-worker`, `desktop-worker2`) is just a
Docker container on the same host, sharing the same kernel — so the
worker pods are not on separate machines, and any timing numbers today
say nothing about real network latency between nodes.

**Planned next step**: move the workers onto actual separate
machines — cloud VMs or containers scheduled across a real multi-node
cluster — so ping-pong/benchmark results reflect genuine inter-node MPI
communication instead of same-host loopback.

## Prerequisites

One-time setup, before any of the commands below will work:

1. **Docker Desktop with Kubernetes enabled** (Settings → Kubernetes →
   Enable Kubernetes), or any other local [kind](https://kind.sigs.k8s.io/)
   cluster. This gives you the `desktop-control-plane` /
   `desktop-worker` / `desktop-worker2` node containers referenced below.
2. **`kubectl`**, pointed at that cluster:
   ```sh
   kubectl config current-context   # should show docker-desktop (or your kind context)
   ```
3. **mpi-operator installed** — the `MPIJob` CRD and its controller are
   *not* built into Kubernetes; they must be installed once per cluster:
   ```sh
   kubectl apply -f https://raw.githubusercontent.com/kubeflow/mpi-operator/master/deploy/v2beta1/mpi-operator.yaml
   ```
   Verify it's running:
   ```sh
   kubectl get pods -n mpi-operator
   kubectl get crd mpijobs.kubeflow.org
   ```
4. *(Optional but recommended)* the **`kind` CLI**, so you can use
   `kind load docker-image` instead of the manual `ctr import` workaround
   in the "Load the image into the cluster" step below.

## Commands

### Build the image

```sh
docker build -t lucimintu/mpi-pingpong:1.0 -f dockerfile .
```

### Load the image into the cluster

The local cluster is [kind](https://kind.sigs.k8s.io/) (via Docker Desktop).
Each kind node runs its own `containerd` with its own image cache — it does
**not** see images from your local `docker build` automatically. Load the
image into every node after each rebuild:

```sh
# if the `kind` CLI is installed:
kind load docker-image lucimintu/mpi-pingpong:1.0 --name desktop

# otherwise, do it manually (this machine has no `kind` CLI installed):
docker save lucimintu/mpi-pingpong:1.0 -o /tmp/mpi-pingpong.tar
for node in desktop-control-plane desktop-worker desktop-worker2; do
  docker exec -i "$node" ctr --namespace=k8s.io images import - < /tmp/mpi-pingpong.tar
done
```

(`docker cp` will not work for this in a sandboxed shell — pipe through
`docker exec -i <node> ... < file` instead, as above.)

### Run the job

```sh
kubectl apply -f pingpong-mpijob.yaml
```

### Check status

```sh
kubectl get mpijob pingpong-job                                          # Created / Running / Succeeded
kubectl get pods -l training.kubeflow.org/job-name=pingpong-job          # launcher + worker pods
kubectl describe mpijob pingpong-job                                     # full spec/status/events
```

### View output

```sh
kubectl logs <launcher-pod-name>          # e.g. pingpong-job-launcher-xxxxx — get the name from `kubectl get pods` above
```

### Re-run after a code change

Rebuild, reload into the cluster, then recreate the job (MPIJob is a
run-once resource — `apply` on an existing, already-finished job won't
restart it):

```sh
docker build -t lucimintu/mpi-pingpong:1.0 -f dockerfile .
# reload into cluster (see above)
kubectl delete mpijob pingpong-job
kubectl apply -f pingpong-mpijob.yaml
```

### Clean up

```sh
kubectl delete mpijob pingpong-job
```
