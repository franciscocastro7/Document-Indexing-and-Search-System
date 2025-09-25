#ifndef COMMUNICATION_H
#define COMMUNICATION_H


#include "message.h"
#include "document.h"

#define SERVER_FIFO_PATH "tmp/fifos/server_fifo"
#define MAX_RESPONSE_SIZE 256

/**
 * @brief Prints client usage instructions to STDOUT.
 *
 * This function uses the low-level `write()` system call to display
 * a list of valid command-line options supported by the client.
 */

void print_usage();

/**
 * @brief Writes a debug message to STDOUT using the write() system call.
 *
 * This function is intended for logging internal server operations.
 *
 * @param msg Null-terminated string to write to standard output.
 */

void write_debug(const char *msg);

/**
 * @brief Writes an error message to STDERR using the write() system call.
 *
 * This function is used to report errors encountered during execution.
 *
 * @param msg Null-terminated error message string to write to standard error.
 */

void write_error(const char *msg);

/**
 * @brief Sends a client request to the server and waits for a response.
 *
 * This function:
 *  - Creates a client-specific FIFO named "client_<pid>"
 *  - Sends the request to the server's FIFO
 *  - Reads the response from its own FIFO
 *  - Prints the response to STDOUT
 *  - Cleans up by removing the FIFO
 *
 * @param req Pointer to the populated RequestMessage structure.
 */

void send_request_and_receive_response(RequestMessage *req);

/**
 * @brief Sends a response message to a specific client via its FIFO.
 *
 * Constructs the FIFO path based on the client's PID, opens it for writing,
 * sends the message, and closes the FIFO.
 *
 * @param client_pid Process ID of the target client.
 * @param message Null-terminated string to send as a response.
 */

void send_response_to_client(pid_t client_pid, char *message);

#endif