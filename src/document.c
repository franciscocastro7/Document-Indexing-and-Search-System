#include "../include/document.h"
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <stdio.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <glib.h>


static GHashTable *document_table = NULL;
static GQueue *cache_fifo = NULL;
static int current_cache_size = 0;
static int max_cache_size = 0;


// Initializes the document table in memory.
void document_table_init() {
    if (document_table == NULL) {
        document_table = g_hash_table_new(g_int_hash, g_int_equal);
    }
}

// Frees memory from the document table and cache
void document_table_cleanup() {
    if (document_table != NULL) {
        g_hash_table_destroy(document_table);
        document_table = NULL;
    }
    if (cache_fifo != NULL) {
        g_queue_free_full(cache_fifo, free);
        cache_fifo = NULL;
    }
}

// Generates a new unique document ID
int generate_document_id() {
    static int next_id = 1;
    return next_id++;
}


// Indexes a new document into memory and updates the cache (-a)
void index_document(RequestMessage *req) {
    document_table_init();

    // Remove oldest document from cache if full
    if (current_cache_size >= max_cache_size) {
        int *oldest_id = g_queue_pop_head(cache_fifo); // tira o mais antigo
        g_hash_table_remove(document_table, oldest_id);
        free(oldest_id);
        current_cache_size--;
    }

    // Create and populate new document
    Document *doc = malloc(sizeof(Document));
    doc->id = generate_document_id();
    strcpy(doc->title, req->title);
    strcpy(doc->authors, req->authors);
    doc->year = req->year;
    strcpy(doc->path, req->path);

    // Insert into table
    int *key = malloc(sizeof(int));
    *key = doc->id;
    g_hash_table_insert(document_table, key, doc);

    // Insert ID into cache queue
    int *cache_key = malloc(sizeof(int));
    *cache_key = doc->id;
    g_queue_push_tail(cache_fifo, cache_key);
    current_cache_size++;

    save_metadata_to_file();

    // Respond to client
    char response[MAX_RESPONSE_SIZE];
    snprintf(response, sizeof(response), "Document added successfully with ID %d", doc->id);
    send_response_to_client(req->client_pid, response);
}

// Handles consult of a document by ID
void handle_consult_request(RequestMessage *req) {
    document_table_init();

    int id = req->id;
    Document *doc = g_hash_table_lookup(document_table, &id);

    char response[MAX_RESPONSE_SIZE];
    if (doc == NULL) {
        snprintf(response, sizeof(response), "Document with ID %d not found.", id);
    } else {
        snprintf(response, sizeof(response), "Title: %s\nAuthors: %s\nYear: %d\nPath: %s",
                 doc->title, doc->authors, doc->year, doc->path);
    }

    send_response_to_client(req->client_pid, response);
}


// Handles removal of a document by ID and updates cache
void handle_delete_request(RequestMessage *req) {
    int id = req->id;

    gboolean removed = g_hash_table_remove(document_table, &id);
    

    char response[MAX_RESPONSE_SIZE];
    if (removed) {
        // Remove ID from cache FIFO
        for (GList *node = g_queue_peek_head_link(cache_fifo); node != NULL; node = node->next) {
            int *cached_id = (int *)node->data;
            if (*cached_id == req->id) {
                g_queue_delete_link(cache_fifo, node);
                free(cached_id);
                current_cache_size--;
                break;
            }
        }

        save_metadata_to_file();

        snprintf(response, sizeof(response), "Document ID %d removed successfully.", id);
    } else {
        snprintf(response, sizeof(response), "Error: Document ID %d not found.", id);
    }

    send_response_to_client(req->client_pid, response);
}


// Handles the count of lines that have a specific word
void handle_linecount_request(RequestMessage *req) {
    Document *doc = g_hash_table_lookup(document_table, &req->id);
    char response[256];

    if (!doc) {
        snprintf(response, sizeof(response), "Document ID %d not found.", req->id);
        send_response_to_client(req->client_pid, response);
        return;
    }

    int fd = open(doc->path, O_RDONLY);
    if (fd == -1) {
        snprintf(response, sizeof(response), "Could not open file at path %s.", doc->path);
        send_response_to_client(req->client_pid, response);
        return;
    }

    char buffer[BUFFER_SIZE + 1]; // +1 para o '\0'
    ssize_t bytes_read;
    int count = 0;

    while ((bytes_read = read(fd, buffer, BUFFER_SIZE)) > 0) {
        buffer[bytes_read] = '\0';  // garantir terminação da string

        // Dividir o buffer em linhas
        char *line = strtok(buffer, "\n");
        while (line != NULL) {
            if (strstr(line, req->keyword) != NULL) {
                count++;
            }
            line = strtok(NULL, "\n");
        }
    }

    close(fd);

    snprintf(response, sizeof(response),
             "Found keyword '%s' in %d line(s) of document ID %d.",
             req->keyword, count, req->id);

    send_response_to_client(req->client_pid, response);
}

// Auxiliar Function
gint int_pointer_compare(gconstpointer a, gconstpointer b) {
    int int_a = *((int *)a);
    int int_b = *((int *)b);
    return (int_a > int_b) - (int_a < int_b);
}

// Handles the parallel search for a keyword across all cached documents
void handle_search_request(RequestMessage *req) {
    if (g_queue_is_empty(cache_fifo)) {
        send_response_to_client(req->client_pid, "[]");
        return;
    }

    int total_docs = g_queue_get_length(cache_fifo);
    int num_processes = req->nr_processes > 0 ? req->nr_processes : 1;
    int docs_per_proc = (total_docs + num_processes - 1) / num_processes;

    int pipe_fd[2];
    if (pipe(pipe_fd) == -1) {
        write_error("pipe");
        send_response_to_client(req->client_pid, "Error pipe.");
        return;
    }

    for (int i = 0; i < num_processes; i++) {
        int start = i * docs_per_proc;
        int end = start + docs_per_proc;
        if (start >= total_docs) break;
        if (end > total_docs) end = total_docs;

        pid_t pid = fork();
        if (pid == 0) {
            close(pipe_fd[0]); // filho escreve

            for (int idx = start; idx < end; idx++) {
                int *doc_id_ptr = (int *) g_queue_peek_nth(cache_fifo, idx);
                if (!doc_id_ptr) continue;

                Document *doc = g_hash_table_lookup(document_table, doc_id_ptr);
                if (!doc) continue;

                int grep_pipe[2];
                if (pipe(grep_pipe) == -1) _exit(1);

                pid_t grep_pid = fork();
                if (grep_pid == 0) {
                    close(grep_pipe[0]);
                    dup2(grep_pipe[1], STDOUT_FILENO);
                    close(grep_pipe[1]);
                    execlp("grep", "grep", "-q", req->keyword, doc->path, NULL);
                    _exit(1);
                } else {
                    close(grep_pipe[1]);
                    int status;
                    waitpid(grep_pid, &status, 0);
                    close(grep_pipe[0]);

                    if (WIFEXITED(status) && WEXITSTATUS(status) == 0) {
                        write(pipe_fd[1], doc_id_ptr, sizeof(int));
                    }
                }
            }

            close(pipe_fd[1]);
            _exit(0);
        }
    }

    // Processo pai: leitura dos resultados
    close(pipe_fd[1]);
    int found_id;
    GHashTable *unique_ids = g_hash_table_new(g_int_hash, g_int_equal);

    while (read(pipe_fd[0], &found_id, sizeof(int)) > 0) {
        int *key = malloc(sizeof(int));
        *key = found_id;
        if (!g_hash_table_contains(unique_ids, key)) {
            g_hash_table_insert(unique_ids, key, NULL);
        } else {
            free(key); // já existe
        }
    }

    close(pipe_fd[0]);
    for (int i = 0; i < num_processes; i++) wait(NULL);

    // Construir resposta
    GList *keys = g_hash_table_get_keys(unique_ids);
    keys = g_list_sort(keys, (GCompareFunc)(int_pointer_compare));
    char response[MAX_RESPONSE_SIZE];
    strcpy(response, "[");

    for (GList *l = keys; l != NULL; l = l->next) {
        char buf[16];
        sprintf(buf, "%d", *((int *)l->data));
        strcat(response, buf);
        if (l->next != NULL) strcat(response, ", ");
    }
    strcat(response, "]");

    send_response_to_client(req->client_pid, response);

    // Libertar memória
    g_list_free_full(keys, free);
    g_hash_table_destroy(unique_ids);
}





// Saves the current document table to disk
void save_metadata_to_file() {
    int fd = open(META_FILE_PATH, O_CREAT | O_WRONLY | O_TRUNC, 0666);
    if (fd == -1) return;

    GList *keys = g_hash_table_get_keys(document_table);
    for (GList *node = keys; node != NULL; node = node->next) {
        int *id = (int *)node->data;
        Document *doc = g_hash_table_lookup(document_table, id);
        if (doc) {
            write(fd, doc, sizeof(Document));
        }
    }
    g_list_free(keys);
    close(fd);
}

// Loads previously saved documents from disk into memory
void load_metadata_from_file() {
    int fd = open(META_FILE_PATH, O_RDONLY);
    if (fd == -1) return;

    document_table_init();

    Document temp;
    while (read(fd, &temp, sizeof(Document)) == sizeof(Document)) {
        Document *doc = malloc(sizeof(Document));
        *doc = temp;

        int *key = malloc(sizeof(int));
        *key = doc->id;
        g_hash_table_insert(document_table, key, doc);
    }
    close(fd);
}

// Initializes the cache FIFO with a given size
void cache_init (int max) {
    if (cache_fifo == NULL) {
        cache_fifo = g_queue_new();
        max_cache_size = max;
    }
}

