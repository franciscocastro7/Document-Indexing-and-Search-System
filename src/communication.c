#include "../include/communication.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>

// Writes a debug/info message to standard output
void write_debug(const char *msg) {
    write(1, msg, strlen(msg));
}

// Writes an error message to standard error
void write_error(const char *msg) {
    write(2, msg, strlen(msg));
}

// Prints usage instructions to the user using write()
void print_usage() {
    const char *msg =
        "Usage:\n"
        "  -a <title> <authors> <year> <path>\n"
        "  -c <id>\n"
        "  -d <id>\n"
        "  -l <id> <keyword>\n"
        "  -s <keyword> [nr_processes]\n"
        "  -f\n";
    write(1, msg, strlen(msg));
}

// Sends a request to the server and waits for the response using the client FIFO
void send_request_and_receive_response(RequestMessage *req) {
    char client_fifo_path[64];
    snprintf(client_fifo_path, sizeof(client_fifo_path), "tmp/fifos/client_%d", req->client_pid);

    // Create client FIFO
    if (mkfifo(client_fifo_path, 0666) == -1) {
        write_error("Error creating client FIFO");
        exit(EXIT_FAILURE);
    }

    // Open server FIFO and send request
    int server_fd = open(SERVER_FIFO_PATH, O_WRONLY);
    if (server_fd == -1) {
        write_error("Error opening server FIFO\n");
        unlink(client_fifo_path);
        exit(EXIT_FAILURE);
    }

    if (write(server_fd, req, sizeof(RequestMessage)) == -1) {
        write_error("Error writing to server FIFO\n");
        close(server_fd);
        unlink(client_fifo_path);
        exit(EXIT_FAILURE);
    }

    close(server_fd);

    // Open client FIFO to read response
    int client_fd = open(client_fifo_path, O_RDONLY);
    if (client_fd == -1) {
        write_error("Error opening client FIFO for reading\n");
        unlink(client_fifo_path);
        exit(EXIT_FAILURE);
    }

    char response[256];
    ssize_t nbytes = read(client_fd, response, sizeof(response) - 1);
    if (nbytes > 0) {
        response[nbytes] = '\0';
        printf("%s\n", response);
    }

    close(client_fd);
    unlink(client_fifo_path);
}


// Sends a response message to the client using its FIFO
void send_response_to_client(pid_t client_pid, char *message) {
    char client_fifo_path[64];
    snprintf(client_fifo_path, sizeof(client_fifo_path), "tmp/fifos/client_%d", client_pid);

    int client_fd = open(client_fifo_path, O_WRONLY);
    if (client_fd == -1) {
        write_error("Error opening client FIFO to send response\n");
        return;
    }

    write(client_fd, message, strlen(message));
    close(client_fd);
}