#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>  
#include <unistd.h>    
#include <string.h>
#include <signal.h>
#include <sys/wait.h>

#define DELAY 10000 /* CHANGED: 10 ms per unit of distance */

int fd[2]; /* the pipe */

/* runs in the first parent when a path is found */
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
    struct node;
    /* CHANGED: a neighbor is a node and the distance to it */
    struct edge {
        struct node *node;
        int distance;
    };
    struct node {
        char name;
        struct edge neighbors[10]; /* CHANGED */
    };
    // create nodes from A to E so that I can have pointers to them
    struct node *node_A = calloc(1, sizeof(struct node));
    struct node *node_B = calloc(1, sizeof(struct node));
    struct node *node_C = calloc(1, sizeof(struct node));
    struct node *node_D = calloc(1, sizeof(struct node));
    struct node *node_E = calloc(1, sizeof(struct node));

    // initialize the nodes with their names and neighbors both and for the neighbors set it to some of the other pointer nodes
    /* CHANGED: each neighbor now has a distance */
    node_A->name = 'A';
    node_A->neighbors[0] = (struct edge){node_B, 5};
    node_A->neighbors[1] = (struct edge){node_C, 1};
    
    node_B->name = 'B';
    node_B->neighbors[0] = (struct edge){node_A, 5};
    node_B->neighbors[1] = (struct edge){node_D, 1};
    node_B->neighbors[2] = (struct edge){node_C, 1};
    node_B->neighbors[3] = (struct edge){node_D, 1};
    node_B->neighbors[4] = (struct edge){node_E, 2};

    node_C->name = 'C';
    node_C->neighbors[0] = (struct edge){node_A, 1};
    node_C->neighbors[1] = (struct edge){node_B, 1};
    node_C->neighbors[2] = (struct edge){node_E, 2};

    node_D->name = 'D';
    node_D->neighbors[0] = (struct edge){node_B, 1};
    node_D->neighbors[1] = (struct edge){node_E, 1};

    node_E->name = 'E';

    // current position will be the name property of the node we are currently at
    struct node *current_position = node_A;
  
    // destination position will be the name of the node we want to reach
    struct node *destination_position = node_D;

    // array of past positions' names
    char past_positions[10] = {0};

    // set past position's index 0 to the current position's name
    past_positions[0] = current_position->name;

    /* set up the pipe and signal before any fork */
    int depth = 0;
    int distance = 0; /* CHANGED: length of the last step */
    pid_t root = getpid();

    setpgid(0, 0);
    signal(SIGUSR1, stop_search);
    if (pipe(fd) == -1)
        return 1;

    while (1) {
        usleep(distance * DELAY); /* CHANGED: travel time */

        // check if we have reached the destination
        if (current_position->name == destination_position->name) {
            /* send the path and signal the first parent */
            if (write(fd[1], past_positions, 10) == 10)
                kill(root, SIGUSR1);
            exit(0);
        }
        // if number of neighbors is 0, we have reached a dead end
        if (current_position->neighbors[0].node == NULL) {
            printf("Dead end reached at: %c\n", current_position->name);
            break;
        }

        pid_t pid = 1;

        // iterate through the neighbors of the current position and create a process on each iteration
        for (int i = 0; i < 10 && current_position->neighbors[i].node != NULL; i++) {
            /* skip nodes already on this path */
            if (strchr(past_positions, current_position->neighbors[i].node->name))
                continue;
            // create a new process for each iteration of the loop
            pid = fork();
            /* only the child moves to the neighbor */
            if (pid == 0) {
                /* CHANGED: remember how far this step is */
                distance = current_position->neighbors[i].distance;
                // set the current position to the neighbor at index i
                current_position = current_position->neighbors[i].node;
                // update the past positions array with the current position's name
                past_positions[++depth] = current_position->name;
                break;
            }
        }
        if (pid != 0) /* parents are done forking */
            break;
    }
    while (wait(NULL) > 0) /* wait for children */
        ;
    return 0;
}