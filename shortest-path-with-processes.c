#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>  
#include <unistd.h>    

int main(void) {
    struct node {
        char name;
        struct node *neighbors[10];
    };
    // create nodes from A to E so that I can have pointers to them
    struct node *node_A = malloc(sizeof(struct node));
    struct node *node_B = malloc(sizeof(struct node));
    struct node *node_C = malloc(sizeof(struct node));
    struct node *node_D = malloc(sizeof(struct node));
    struct node *node_E = malloc(sizeof(struct node));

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

    // current position will be the name property of the node we are currently at
    struct node *current_position = node_A;
  
    // destination position will be the name of the node we want to reach
    struct node *destination_position = node_D;

    // array of past positions' names
    char past_positions[10];

    // set past position's index 0 to the current position's name
    past_positions[0] = current_position->name;

    // result variable which will hold the array of past positions' names
    char *result;

    // if a process exits with a 0 status then it means that the destination has been reached and we can stop other processes from searching and print the past positions array
    
    while (1) {
        // check if we have reached the destination
        if (current_position->name == destination_position->name) {
            printf("Reached destination: %c\n", current_position->name);
            break;
        }
        // if number of neighbors is 0, we have reached a dead end
        if (current_position->neighbors[0] == NULL) {
            printf("Dead end reached at: %c\n", current_position->name);
            break;
        }



        // iterate through the neighbors of the current position and create a process on each iteration
        for (int i = 0; i < 10; i++) {
            // create a new process for each iteration of the loop
            pid_t pid = fork();
            // set the current position to the neighbor at index i
            current_position = current_position->neighbors[i];
            // update the past positions array with the current position's name
            past_positions[i + 1] = current_position->name;
            // check if we have reached the destination
            if (current_position->name == destination_position->name) {
                
                printf("Reached destination: %c\n", current_position->name);
                // print the past positions array
                printf("Past positions: ");
                for (int j = 0; j < i + 2; j++) {
                    printf("%c ", past_positions[j]);
                }
                printf("\n");
                // exit the process
                exit(0);
            }
        }
    }
    return 0;
}