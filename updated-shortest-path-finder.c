#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>  
#include <unistd.h>    
#include <string.h>   /* CHANGED */
#include <signal.h>   /* CHANGED */
#include <sys/wait.h> /* CHANGED */

int fd[2]; /* CHANGED: the pipe */

/* CHANGED: runs in the first parent when a path is found */
void stop_search(int sig) {
    char path[10];

    (void)sig;
    if (read(fd[0], path, 10) == 10) {
        printf("Reached destination: %c\n", path[strlen(path) - 1]);
        printf("Past positions: ");
        for (int j = 0; path[j] != '\0'; j++) {
            printf("%c ", path[j]);
        }
        printf("\n");
        fflush(stdout);
    }
    signal(SIGTERM, SIG_IGN);
    kill(0, SIGTERM); /* stop all the searching processes */
    exit(0);
}

int main(void) {
    struct node {
        char name;
        struct node *neighbors[10];
    };
    // create nodes from A to E so that I can have pointers to them
    /* CHANGED: calloc sets unused neighbors to NULL */
    struct node *node_A = calloc(1, sizeof(struct node));
    struct node *node_B = calloc(1, sizeof(struct node));
    struct node *node_C = calloc(1, sizeof(struct node));
    struct node *node_D = calloc(1, sizeof(struct node));
    struct node *node_E = calloc(1, sizeof(struct node));

    // initialize the nodes with their names and neighbors both and for the neighbors set it to some of the other pointer nodes
    node_A->name = 'A';
    node_A->neighbors[0] = node_B;
    node_A->neighbors[1] = node_C;
    
    node_B->name = 'B';
    node_B->neighbors[0] = node_A;
    node_B->neighbors[1] = node_D;
    node_B->neighbors[2] = node_C;
    node_B->neighbors[3] = node_D;
    node_B->neighbors[4] = node_E;

    node_C->name = 'C';
    node_C->neighbors[0] = node_A;
    node_C->neighbors[1] = node_B;
    node_C->neighbors[2] = node_E;

    node_D->name = 'D';
    node_D->neighbors[0] = node_B;
    node_D->neighbors[1] = node_E;

    node_E->name = 'E'; /* CHANGED: E had no name */

    // current position will be the name property of the node we are currently at
    struct node *current_position = node_A;
  
    // destination position will be the name of the node we want to reach
    struct node *destination_position = node_D;

    // array of past positions' names
    char past_positions[10] = {0}; /* CHANGED: start empty */

    // set past position's index 0 to the current position's name
    past_positions[0] = current_position->name;

    /* CHANGED: set up the pipe and signal before any fork */
    int depth = 0;
    pid_t root = getpid();

    setpgid(0, 0);
    signal(SIGUSR1, stop_search);
    if (pipe(fd) == -1)
        return 1;

    while (1) {
        // check if we have reached the destination
        if (current_position->name == destination_position->name) {
            /* CHANGED: send the path and signal the first parent */
            if (write(fd[1], past_positions, 10) == 10)
                kill(root, SIGUSR1);
            exit(0);
        }
        // if number of neighbors is 0, we have reached a dead end
        if (current_position->neighbors[0] == NULL) {
            break;
        }

        pid_t pid = 1; /* CHANGED */

        // iterate through the neighbors of the current position and create a process on each iteration
        /* CHANGED: stop at the first NULL neighbor */
        for (int i = 0; i < 10 && current_position->neighbors[i] != NULL; i++) {
            /* CHANGED: skip nodes already on this path */
            if (strchr(past_positions, current_position->neighbors[i]->name))
                continue;
            // create a new process for each iteration of the loop
            pid = fork();
            /* CHANGED: only the child moves to the neighbor */
            if (pid == 0) {
                // set the current position to the neighbor at index i
                current_position = current_position->neighbors[i];
                // update the past positions array with the current position's name
                past_positions[++depth] = current_position->name;
                break;
            }
        }
        if (pid != 0) /* CHANGED: parents are done forking */
            break;
    }
    while (wait(NULL) > 0) /* CHANGED: wait for children */
        ;
    return 0;
}