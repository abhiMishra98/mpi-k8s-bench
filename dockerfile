FROM mpioperator/openmpi:latest

# Copy source and compile
COPY pingpong.c /pingpong.c
RUN apt-get update \
 && apt-get install -y --no-install-recommends gcc libopenmpi-dev openssh-server \
 && ssh-keygen -A \
 && rm -rf /var/lib/apt/lists/*
RUN mpicc -o /usr/local/bin/pingpong /pingpong.c

# sshd (the worker entrypoint) must stay root to read the host keys generated
# above; the base image's sshd_config drops to mpiuser for the MPI ranks it launches.
WORKDIR /home/mpiuser