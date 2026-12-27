// check if we have reached the destination
        if (current_position->name == destination_position->name) {
            printf("Reached destination: %c\n", current_position->name);
            break;
        }
        // if number of neighbors is 0, we have reached a dead end
        if (current_position->neighbors[0] == NULL) {
            printf("Dead end reached at: %c\n", current_position->name);