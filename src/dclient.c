#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include "../include/document.h"
#include "../include/message.h"
#include "../include/communication.h"



int main(int argc, char *argv[]) {

    pid_t pid = getpid();
    RequestMessage req;
    memset(&req, 0, sizeof(RequestMessage));
    
    if (argc < 2) {
        print_usage();
        return 1;
    }

    if (strcmp(argv[1], "-a") == 0) {
        if (argc != 6) {
            print_usage();
            return 1;
        }

        char *title = argv[2];
        char *authors = argv[3];
        int year = atoi(argv[4]);
        char *path = argv[5];

        req.operation = 'a';
        req.year = year;
        strncpy(req.title, title, MAX_TITLE_LEN - 1);
        strncpy(req.authors, authors, MAX_AUTHORS_LEN - 1);
        strncpy(req.path, path, MAX_PATH_LEN - 1);
        req.client_pid = pid;


        send_request_and_receive_response(&req);
    }

    else if (strcmp(argv[1], "-c") == 0) {
        if (argc != 3) {
            print_usage();
            return 1;
        }
    
        int id = atoi(argv[2]);

        req.operation = 'c';
        req.id = id;
        req.client_pid = pid;
        
        send_request_and_receive_response(&req);
    }
    
    
    else if (strcmp(argv[1], "-d") == 0) {
        if (argc != 3) {
            print_usage();
            return 1;
        }
    
        int id = atoi(argv[2]);

        req.operation = 'd';
        req.id = id;
        req.client_pid = pid;
    
        send_request_and_receive_response(&req);
    }
    

    else if (strcmp(argv[1], "-l") == 0) {

        if (argc != 4) {
            print_usage();
            return 1;
        }
        int id = atoi(argv[2]);
        char *keyword = argv[3];
        
        req.operation = 'l';
        req.id = id;
        req.client_pid = pid;
        strncpy(req.keyword, keyword, sizeof(keyword) -1);

        send_request_and_receive_response(&req);
    }

    else if (strcmp(argv[1], "-s") == 0) {

        if (argc != 3 && argc != 4) {
            print_usage();
            return 1;
        }

        req.operation = 's';
        strncpy(req.keyword, argv[2], sizeof(req.keyword) - 1);
        if (argc == 3) {
            req.nr_processes = 1;
        } else if (argc == 4) {
            req.nr_processes = atoi(argv[3]);
        }
        req.client_pid = pid;

        send_request_and_receive_response(&req);

    }

    else if (strcmp(argv[1], "-f") == 0) {
        
        if (argc != 2) {
            print_usage();
            return 1;
        }

        req.operation = 'f';
        req.client_pid = pid;

        send_request_and_receive_response(&req);
    }

    else {
        print_usage();
        return 1;
    }

    return 0;
}
