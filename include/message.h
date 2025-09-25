#ifndef MESSAGE_H
#define MESSAGE_H

#include <unistd.h>


#define MAX_TITLE_LEN 200
#define MAX_AUTHORS_LEN 200
#define MAX_PATH_LEN 64
#define MAX_KEYWORD_LEN 100

/**
 * Structure representing a request sent by the client to the server.
 */
typedef struct {
    char operation;                     /**< Operation code: 'a', 'c', 'd', 'l', 's', 'f' */
    int id;                             /**< Document ID (used in operations 'c', 'd', 'l') */
    int year;                           /**< Publication year (used in operation 'a') */
    char title[MAX_TITLE_LEN];          /**< Document title */
    char authors[MAX_AUTHORS_LEN];      /**< Document authors */
    char path[MAX_PATH_LEN];            /**< Path to the document file */
    char keyword[MAX_KEYWORD_LEN];      /**< Keyword for search operations */
    int nr_processes;                   /**< Number of processes to use in search (operation 's') */
    pid_t client_pid;                   /**< PID of the client process */
} RequestMessage;


#endif