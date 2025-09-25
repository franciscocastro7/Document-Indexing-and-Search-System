#ifndef DOCUMENT_H
#define DOCUMENT_H

#include "message.h"
#include "communication.h"
#include <glib.h>


#define MAX_TITLE_LEN 200
#define MAX_AUTHORS_LEN 200
#define MAX_PATH_LEN 64

#define BUFFER_SIZE 1024
#define META_FILE_PATH "meta_index.dat"

/**
 * Structure representing a document stored in memory.
 */
typedef struct {
    int id;                             /** Unique document ID */
    int year;                           /** Publication year */
    char title[MAX_TITLE_LEN];          /** Document title */
    char authors[MAX_AUTHORS_LEN];      /** Document authors */
    char path[MAX_PATH_LEN];            /** Path to the document file */
} Document;

/**
 * @brief Initializes the global document table and associated hash structures.
 *
 * This function sets up the in-memory data structures used to store
 * document metadata, including the hash table and queue for caching.
 * Must be called before any document operations are performed.
 */
void document_table_init();

/**
 * @brief Frees all memory associated with the document table and the cache.
 *
 * This function clears and destroys the GLib hash table and FIFO queue,
 * releasing memory and preventing memory leaks before program termination.
 */

void document_table_cleanup();

/**
 * @brief Generates a unique identifier for a new document.
 *
 * @return An integer representing the next available document ID.
 */
int generate_document_id();

/**
 * @brief Adds a new document to the in-memory table and cache.
 *
 * This function creates a new Document object based on the request,
 * assigns it a unique ID, stores it in the hash table, and adds it to the cache.
 * If the cache is full, it evicts the oldest document using FIFO policy.
 *
 * @param req Pointer to the client request containing document metadata.
 */

void index_document(RequestMessage *req);

/**
 * @brief Handles a request to retrieve metadata of a document by ID.
 *
 * Looks up the document in the table. If found, sends its metadata to the client.
 *
 * @param req Pointer to the client request with the document ID.
 */

void handle_consult_request(RequestMessage *req);

/**
 * @brief Handles a request to delete a document from memory and cache.
 *
 * Removes the specified document from the hash table and FIFO queue.
 * Updates the persistent metadata file accordingly.
 *
 * @param req Pointer to the client request containing the document ID.
 */

void handle_delete_request(RequestMessage *req);

/**
 * @brief Handles a request to count the number of lines containing a keyword.
 *
 * Opens the document file, reads line by line, and counts how many lines
 * contain the specified keyword. Only documents currently in memory can be accessed.
 *
 * @param req Pointer to the client request containing the document ID and keyword.
 */

void handle_linecount_request(RequestMessage *req);

/**
 * @brief Comparison function for integer pointers.
 *
 * This function is used with `g_list_sort` to sort a list of integer pointers in ascending order.
 * It dereferences the input pointers and compares the integer values.
 *
 * @param a Constant pointer to the first integer.
 * @param b Constant pointer to the second integer.
 * @return gint Negative value if a < b, zero if a == b, positive value if a > b.
 */
gint int_pointer_compare(gconstpointer a, gconstpointer b);

/**
 * @brief Handles a concurrent keyword search request across all cached documents.
 *
 * Distributes document ranges to multiple child processes. Each process searches
 * for the keyword using `grep -q` and returns matching document IDs to the parent.
 * The results are deduplicated and sent to the client.
 *
 * @param req Pointer to the client request containing the keyword and number of processes.
 */
void handle_search_request(RequestMessage *req);

/**
 * @brief Saves the current document metadata to the persistence file.
 *
 * Writes all documents currently in the hash table to a binary file.
 * Used to preserve system state between executions.
 */

void save_metadata_to_file();

/**
 * @brief Loads document metadata from the persistence file into memory.
 *
 * Reads the metadata file and restores the document entries into the hash table.
 * This is typically called during server startup.
 */

void load_metadata_from_file();

/**
 * @brief Initializes the FIFO document cache with a specified capacity.
 *
 * This cache limits the number of active documents kept in memory at once.
 * If the limit is exceeded, older entries are removed in FIFO order.
 *
 * @param max Maximum number of documents allowed in cache.
 */

void cache_init(int max);


#endif