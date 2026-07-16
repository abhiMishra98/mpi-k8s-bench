#include <mpi.h>
#include <stdio.h>

int main(int argc, char** argv) {
    MPI_Init(&argc, &argv);

    int rank, size;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    if (size != 2) {
        if (rank == 0) fprintf(stderr, "Ping-pong requires exactly 2 processes\n");
        MPI_Finalize();
        return 1;
    }

    int PING_PONG_LIMIT = 10;
    int ping_pong_count = 0;
    int partner = (rank == 0) ? 1 : 0;

    while (ping_pong_count < PING_PONG_LIMIT) {
        if (rank == ping_pong_count % 2) {
            ping_pong_count++;
            MPI_Send(&ping_pong_count, 1, MPI_INT, partner, 0, MPI_COMM_WORLD);
            printf("Rank %d sent count %d to rank %d\n", rank, ping_pong_count, partner);
        } else {
            MPI_Recv(&ping_pong_count, 1, MPI_INT, partner, 0, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
            printf("Rank %d received count %d from rank %d\n", rank, ping_pong_count, partner);
        }
    }

    MPI_Finalize();
    return 0;
}