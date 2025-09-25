#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <glib.h>
#include "../include/document.h"
#include "../include/message.h"
#include "../include/communication.h"


int main(int argc, char *argv[]) {

    load_metadata_from_file();

    

    if (argc != 3) {
        write_error("Usage: ./dserver <document_folder> <cache_size>\n");
        exit(EXIT_FAILURE);
    }

    int cache_size = atoi(argv[2]);

    document_table_init();
    cache_init(cache_size);

    write_debug("[DEBUG] Server starting ...\n");
    write_debug("[DEBUG] Initializing Document table and cache ...\n");

    // Criar FIFO principal
    int server_FIFO = mkfifo(SERVER_FIFO_PATH, 0666);
    if (server_FIFO == -1) {
        write_error("Error creating server FIFO (maybe it already exists)\n");
    }

    int server_fd = open(SERVER_FIFO_PATH, O_RDONLY);
    if (server_fd == -1) {
        write_error("Error opening server FIFO for reading\n");
        exit(EXIT_FAILURE);
    }


    while (1) {
        RequestMessage req;
        ssize_t bytes_read = read(server_fd, &req, sizeof(RequestMessage));
        if (bytes_read > 0) {

            if (req.operation == 'a') {
                index_document(&req);
                save_metadata_to_file();
            }
            else if (req.operation == 'c') {
                handle_consult_request(&req);
            }
            else if (req.operation == 'd') {
                handle_delete_request(&req);
                save_metadata_to_file();
            }
            else if (req.operation == 'l') {
                handle_linecount_request(&req);
            }
            else if (req.operation == 's') {
                handle_search_request(&req);
            }
            else if (req.operation == 'f') {
                write_debug("[DEBUG] Shutdown command received. Exiting server ...\n");
                char response[] = "Server is Shutting Down";
                send_response_to_client(req.client_pid, response);
                break;
            }

            else {
                write_debug("[DEBUG] Unkown operation received!\n");
            }
        }
    }

    close(server_fd);
    unlink(SERVER_FIFO_PATH);
    document_table_cleanup();


    write_debug("[DEBUG] Server shutdown completed.\n");
    return 0;
}