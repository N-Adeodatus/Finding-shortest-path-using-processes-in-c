# Shortest Path Finder Using Processes in C

## 1. Project Overview

This project explores how to use **multiple processes in C to search for a path through a graph**. It demonstrates how Linux process management and inter-process communication (IPC) can be used to divide a search problem into smaller tasks.

The project consists of three implementations, each representing a different stage of development:

1. `shortest-path-with-processes.c` – The initial implementation, exploring a graph using multiple processes.
2. `updated-shortest-path-finder.c` – An improved implementation that addresses several problems in the initial version and introduces better process coordination.
3. `weighted-shortest-path-finder.c` – An extension of the improved implementation that introduces distances between nodes and simulates travel time.

The programs use a graph consisting of five nodes (A, B, C, D, and E). The objective is to find a path from **A (starting node) to D (destination node)**.

Rather than relying on a single process to explore the entire graph, the programs use `fork()` to create child processes that explore different branches of the graph.

The later implementations introduce pipes and signals to allow processes to communicate when a destination is found and to coordinate the termination of the remaining search processes.

## 2. Understanding the Graph

A graph consists of vertices (also called nodes) and edges (connections between nodes).

This project uses five nodes:

- A
- B
- C
- D
- E

The connections are represented using arrays of pointers to neighboring nodes.

The graph has the following connections:

| Node | Neighbors |
|---|---|
| A | B, C |
| B | A, D, C, D, E |
| C | A, B, E |
| D | B, E |
| E | None |

Notice that B has two entries pointing to D. This duplicate connection is present in all three implementations.

In the first two implementations, all connections are treated equally. In the third implementation, each connection has an associated distance.

## 3. Project Evolution

### Version 1: `shortest-path-with-processes.c`

This was the initial attempt at implementing graph searching using multiple processes.

The main idea was to iterate through the neighbors of the current node and use `fork()` to create a new process for each neighbor.

Each process would move to a neighboring node, check whether it had reached the destination, and print the path if successful.

#### How it works

The program:

1. Creates the five graph nodes using `malloc()`.
2. Assigns names and establishes connections between nodes.
3. Sets A as the starting position and D as the destination.
4. Uses a `while` loop to continue searching.
5. Uses `fork()` to create processes while iterating through the neighbors.
6. Checks whether a process has reached D.
7. Prints the discovered path and terminates the successful process.

#### Problems identified

The initial implementation had several problems that needed to be addressed.

**1. Uninitialized neighbor pointers**

The program used `malloc()` to allocate memory for the nodes.

Unlike `calloc()`, `malloc()` does not initialize allocated memory to zero. Consequently, neighbor pointers that were not explicitly initialized could contain unpredictable values.

This made checking for `NULL` unreliable and could lead to invalid memory accesses.

**2. Missing initialization of node E**

Node E was allocated but never assigned a name or explicitly initialized with an empty neighbor list.

This could result in undefined behavior when the program attempted to access its fields.

**3. Incorrect handling of parent and child processes**

The program did not check the return value of `fork()`.

Both the parent and child continued executing the same instructions, including changing their current positions.

This made it difficult to control which process was responsible for exploring each branch.

The later implementation introduces a check for `pid == 0` so that only the child moves to its assigned neighbor.

**4. No proper boundary for neighbor iteration**

The loop iterated through all ten neighbor positions without checking whether a neighbor existed.

This could cause the program to access invalid or uninitialized pointers.

**5. Path tracking was unreliable**

The initial implementation used the neighbor index to determine where to store a node in the path array.

However, the neighbor index is not necessarily the same as the depth of the current path.

The improved implementation introduces a separate `depth` variable to track the current path correctly.

**6. No mechanism for preventing cycles**

The graph contains connections that allow a process to revisit previously visited nodes.

Without checking the current path, processes could repeatedly revisit nodes.

**7. No process coordination**

The initial implementation did not provide a reliable way for the original process to receive a successful path or coordinate the termination of other searching processes.

These problems motivated the second implementation.

---

### Version 2: `updated-shortest-path-finder.c`

This version improves the initial implementation by addressing the problems identified above and introducing mechanisms for communication and coordination between processes.

The graph remains unweighted, meaning every connection is treated equally.

#### Main improvements

**1. Replaced `malloc()` with `calloc()`**

The nodes are now allocated using:

```c
struct node *node_A = calloc(1, sizeof(struct node));
```

`calloc()` initializes the allocated memory to zero.

This ensures that unused neighbor pointers are initialized to `NULL`, making it possible to identify where the neighbor list ends.

Node E is also explicitly assigned its name.

**2. Improved neighbor iteration**

The loop now checks whether a neighbor exists before attempting to access it:

```c
for (int i = 0; i < 10 && current_position->neighbors[i] != NULL; i++)
```

This prevents the program from continuing through unused neighbor positions.

**3. Added cycle prevention**

The program uses `strchr()` to check whether a neighboring node has already appeared in the current path:

```c
if (strchr(past_positions, current_position->neighbors[i]->name))
    continue;
```

If the node has already been visited along that path, it is skipped.

This prevents a process from revisiting nodes already present in its own path.

**4. Improved parent and child process handling**

The return value of `fork()` is now checked:

```c
pid = fork();

if (pid == 0) {
    current_position = current_position->neighbors[i];
    past_positions[++depth] = current_position->name;
    break;
}
```

Only the child moves to the selected neighbor and updates its path.

The parent continues examining its remaining neighbors and creates additional children.

After creating its children, the parent exits the search loop:

```c
if (pid != 0)
    break;
```

This establishes a clearer division of responsibility between parent and child processes.

**5. Introduced inter-process communication using a pipe**

A pipe is created using:

```c
int fd[2];

pipe(fd);
```

The pipe provides a communication channel between processes.

It has two file descriptors:

- `fd[0]`: Used for reading.
- `fd[1]`: Used for writing.

When a child reaches D, it writes its path into the pipe:

```c
write(fd[1], past_positions, 10);
```

The original process can then retrieve that path using:

```c
read(fd[0], path, 10);
```

This allows the successful child to communicate the discovered route to the original process.

**6. Introduced signals**

The program registers a signal handler:

```c
signal(SIGUSR1, stop_search);
```

When a child finds the destination, it sends `SIGUSR1` to the original process:

```c
kill(root, SIGUSR1);
```

The original process then executes the `stop_search()` function.

This function reads and displays the discovered path.

Afterward, it sends `SIGTERM` to the searching processes in the process group:

```c
kill(0, SIGTERM);
```

The intention is to stop the remaining search processes once a successful route has been found.

**7. Added process waiting**

The program uses:

```c
while (wait(NULL) > 0)
    ;
```

This allows parent processes to wait for their children to terminate and collect their termination statuses.

It also helps prevent terminated child processes from remaining as zombies.

#### Summary of the second version

The second implementation introduces a more structured searching mechanism.

It improves memory initialization, neighbor traversal, path tracking, and process management.

It also introduces pipes and signals to coordinate the search when a destination is found.

---

### Version 3: `weighted-shortest-path-finder.c`

This version builds on the second implementation by introducing distances between nodes.

Unlike the previous implementations, where all connections are treated equally, this version assigns a distance to each connection and uses it to simulate travel time.

#### Introducing weighted edges

Previously, a node contained an array of pointers to neighboring nodes:

```c
struct node {
    char name;
    struct node *neighbors[10];
};
```

The weighted implementation introduces an additional structure:

```c
struct node;

struct edge {
    struct node *node;
    int distance;
};

struct node {
    char name;
    struct edge neighbors[10];
};
```

Each edge now contains:

- A pointer to the neighboring node.
- The distance associated with the connection.

For example:

```c
node_A->neighbors[0] = (struct edge){node_B, 5};
node_A->neighbors[1] = (struct edge){node_C, 1};
```

This represents:

- A to B: distance 5.
- A to C: distance 1.

The program can now distinguish between shorter and longer connections.

#### Introducing simulated travel time

A delay constant is introduced:

```c
#define DELAY 10000
```

The value represents 10 milliseconds when used with `usleep()`, which measures its argument in microseconds.

The program also introduces:

```c
int distance = 0;
```

This variable stores the distance of the most recently selected edge.

Whenever a child moves to a neighboring node, it retrieves the distance of that connection:

```c
distance = current_position->neighbors[i].distance;
```

The process then executes:

```c
usleep(distance * DELAY);
```

This suspends the process for a duration proportional to the distance of the connection.

For example:

| Distance | Simulated delay |
|---|---|
| 1 | 10 milliseconds |
| 2 | 20 milliseconds |
| 3 | 30 milliseconds |
| 5 | 50 milliseconds |

Each process experiences delays as it travels through its selected path.

Consequently, different paths can have different simulated travel times.

#### How this changes the search

Consider two possible routes from A to D:

**Route 1: A → B → D**

- A to B: distance 5.
- B to D: distance 1.
- Total distance: 6.
- Simulated travel time: 60 milliseconds.

**Route 2: A → C → B → D**

- A to C: distance 1.
- C to B: distance 1.
- B to D: distance 1.
- Total distance: 3.
- Simulated travel time: 30 milliseconds.

Although Route 2 contains more edges, its total distance is smaller.

The processes explore their respective routes independently. The process that reaches D and successfully reports its path first triggers the termination mechanism.

This introduces a way to simulate competition between routes based on their distances.

#### Important distinction

The weighted implementation does not guarantee that the mathematically shortest path will be found.

It uses process execution and simulated delays to determine which route reports success first.

Actual execution time can also be affected by process creation overhead, operating-system scheduling, and other factors.

For a reliable shortest-path solution in a weighted graph with nonnegative edge weights, an algorithm such as Dijkstra's algorithm would be more appropriate.

---

## 4. Technologies and Concepts Demonstrated

The project demonstrates several C programming and Linux operating-system concepts.

| Concept | Purpose in the project |
|---|---|
| Structures (`struct`) | Represent graph nodes and edges. |
| Pointers | Connect nodes and navigate the graph. |
| Dynamic memory allocation | Allocate memory for graph nodes using `malloc()` and `calloc()`. |
| Arrays | Store neighboring nodes and previously visited positions. |
| `fork()` | Create child processes to explore different branches. |
| Process IDs (`pid_t`) | Identify and manage processes. |
| Pipes (`pipe()`) | Transfer the discovered path between processes. |
| Signals (`SIGUSR1`, `SIGTERM`) | Notify the original process and coordinate termination. |
| `kill()` | Send signals to individual processes or process groups. |
| `wait()` | Wait for child processes to terminate and collect their statuses. |
| `usleep()` | Simulate travel time based on edge distances. |
| `strchr()` | Check whether a node has already appeared in the current path. |

## 5. Compilation and Execution

The programs can be compiled using GCC on Linux.

Make sure GCC is installed:

```bash
gcc --version
```

Navigate to the directory containing the source files.

### Compile the initial implementation

```bash
gcc -Wall -Wextra -std=gnu11 shortest-path-with-processes.c -o initial-search
```

Run:

```bash
./initial-search
```

### Compile the updated implementation

```bash
gcc -Wall -Wextra -std=gnu11 updated-shortest-path-finder.c -o updated-search
```

Run:

```bash
./updated-search
```

### Compile the weighted implementation

```bash
gcc -Wall -Wextra -std=gnu11 weighted-shortest-path-finder.c -o weighted-search
```

Run:

```bash
./weighted-search
```

The `-Wall` and `-Wextra` flags enable additional compiler warnings, while `-std=gnu11` enables GNU C11 features used by the programs, including `usleep()` and compound literals.

## 6. Expected Behavior

The initial implementation attempts to explore the graph and print a discovered path, but it has memory initialization and process-management problems. Its behavior is therefore not reliable.

The updated implementation should report a path from A to D when a searching process successfully reaches the destination.

The weighted implementation should also report a discovered path, with the search processes experiencing different delays depending on the distances of their selected edges.

The exact output and winning path can vary because process execution and scheduling are not deterministic.

## 7. Known Limitations and Possible Improvements

Although the later implementations address several problems, there are still areas that could be improved.

**1. Fixed-size arrays**

The programs use arrays of size 10 for neighbors and path tracking.

This limits the number of neighbors and the maximum path length.

A more flexible implementation could use dynamically allocated arrays or other data structures.

**2. Process creation overhead**

Creating a process for every branch can introduce significant overhead, especially for larger graphs.

A process-based approach may not always be more efficient than a conventional single-process graph-search algorithm.

**3. Process creation errors**

The updated implementations do not properly handle `fork()` returning `-1`.

A more robust implementation should check for failed process creation and handle it appropriately.

**4. Signal-handler safety**

The current `stop_search()` function performs operations such as `printf()`, `read()`, and `exit()` inside a signal handler.

Several of these functions are not async-signal-safe.

A safer design would use a minimal signal handler to notify the main execution flow, leaving printing and other operations to normal program execution.

**5. Multiple successful processes**

More than one process could potentially reach D and attempt to report success.

The current implementation does not provide a fully synchronized mechanism for selecting exactly one successful result.

**6. Weighted search accuracy**

The weighted implementation uses simulated delays rather than a proper shortest-path algorithm.

Operating-system scheduling and process overhead can affect which process reports success first.

A future implementation could use Dijkstra's algorithm to guarantee the shortest path for nonnegative edge weights.

**7. Resource management**

The implementations could be improved by explicitly closing unused pipe file descriptors and handling child termination more carefully.

## 8. Learning Objectives

This project was developed to explore the relationship between C programming, graph traversal, and Linux process management.

The main learning objectives include:

- Understanding how graphs can be represented using structures and pointers in C.
- Learning how `fork()` creates independent processes.
- Understanding how parent and child processes execute independently.
- Exploring how multiple processes can divide a search problem into separate branches.
- Learning how pipes facilitate communication between processes.
- Understanding how signals can be used for process notification and coordination.
- Exploring how process groups can be used to manage multiple related processes.
- Understanding how delays and process scheduling affect concurrent execution.
- Exploring the difference between unweighted and weighted graphs.

## 9. Conclusion

This project demonstrates an evolving approach to graph searching using Linux processes.

It begins with a basic attempt to explore a graph using `fork()`, progresses to an improved implementation with better path tracking and process coordination, and finally introduces weighted edges and simulated travel time.

The three implementations provide an opportunity to understand how processes can be used to divide computational tasks, how they communicate, and how the operating system manages their execution.

The project also highlights an important distinction between finding a path through a graph and finding the shortest path. While the implementations explore paths using multiple processes, a dedicated shortest-path algorithm would be needed to guarantee an optimal result.