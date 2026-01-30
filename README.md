# Linux System Programming Suite

## Overview
This repository is a collection of low-level utilities developed for Linux systems, focusing on three core areas: system administration tools, process synchronization, and high-performance Inter-Process Communication (IPC).

## Modules

### 1. File System Analyzer
* **Functionality:** Recursive directory traversal with metadata filtering (size, permissions) and binary file structure parsing.
* **Key Skills:** Direct system calls, file descriptors, and custom binary format extraction.

### 2. Thread Synchronization
* **Functionality:** Complex thread management using POSIX Threads (Pthreads).
* **Key Skills:** Mutexes, Semaphores, and custom logical barriers to prevent race conditions in concurrent environments.

### 3. IPC & Shared Memory
* **Functionality:** High-speed data transfer between processes using Shared Memory (shm), file mapping (mmap), and named pipes (FIFOs).
* **Key Skills:** Real-time request-response protocols and memory-mapped I/O.

## Technologies
* **Language:** C (Standard: C99 / POSIX)
* **Environment:** Linux / UNIX System API