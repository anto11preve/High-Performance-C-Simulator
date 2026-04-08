# High-Performance Pastry Shop Simulator
### Algorithms and Data Structures (API) Final Project | Politecnico di Milano

> **Grade:** 30/30
> **Language:** C11 (GNU)

## Overview
This repository contains the source code for a discrete-time simulation of an industrial pastry shop. The software manages the entire production lifecycle: storing recipes, handling warehouse inventory with strict expiration dates, fulfilling concurrent orders, and optimizing the loading sequence of delivery trucks based on weight and capacity constraints.

The project was developed as the final requirement for the Algorithms and Principles of Computer Science course and was automatically evaluated by an institutional testing platform against rigorous time and memory complexity bounds.

## Strict Project Constraints
To pass the evaluation with maximum grades, the software had to strictly adhere to the following constraints:
* **No External Libraries:** Built entirely using the standard C library (no Glib, no external hash map implementations allowed).
* **Memory Efficiency:** Strictly bound memory footprint with zero tolerance for memory leaks. All dynamic memory allocation is meticulously managed and verified via Valgrind.
* **Execution Time:** The execution time was tightly bounded, requiring highly optimized data structures to handle millions of operations (insertions, deletions, and searches) within seconds.
* **Single-Threaded:** No multithreading allowed; performance had to be derived purely from algorithmic efficiency and raw C optimization.

## Algorithmic & Data Structure Choices
To meet the rigorous time complexity requirements for most operations, I designed and implemented custom data structures from scratch:

* **Custom Hash Tables (Chained):** Implemented two highly optimized hash tables (size 100,001) with a custom string-hashing function. One manages the Recipe Book, and the other acts as the Warehouse Index, guaranteeing O(1) average access time for ingredient lookups.
* **Ordered Linked Lists:** Used to manage ingredient lots within the warehouse. Lots are dynamically sorted by expiration date to ensure continuous O(1) access to the closest-to-expire ingredients, minimizing food waste.
* **Garbage Collection Logic:** Implemented an active pruning mechanism (`elimina_scaduti()`) that cleans up expired nodes on-the-fly, preventing memory bloat.
* **Custom Queues (FIFO):** Maintained "ready" and "waiting" queues using explicitly tracked head and tail pointers to ensure O(1) enqueue operations for incoming orders.
* **Greedy Courier Loading:** An ad-hoc algorithm handles the delivery truck logic: it scans the ready queue chronologically, enforcing a strict Knapsack-like capacity limit, and then selectively unloads the heaviest orders first by implementing an in-place maximum extraction logic.

## How to Compile and Run
The project uses the standard GCC compiler. It is recommended to compile with optimization flags and memory sanitizers for accurate profiling.

### 1. Compilation
Open a terminal in the root directory and compile the source code:
```bash
gcc -Wall -Werror -std=gnu11 -O2 -g3 main.c -o pasticceria
```

### 2. Standard Execution
The program is designed to read discrete-time commands from `stdin` and output the state to `stdout`. You can run it by feeding it a text file containing the simulation commands:
```bash
./pasticceria < test_input.txt
```

### 3. Memory Profiling (Valgrind)
To verify the complete absence of memory leaks and check heap usage, run the simulation through Valgrind:
```bash
valgrind --leak-check=full --show-leak-kinds=all --track-origins=yes ./pasticceria < test_input.txt
```