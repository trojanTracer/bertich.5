# Operating Systems – Project 5: Resource Management, Deadlock Detection, and Recovery

## Project Information

| Attribute | Details |
|---|---|
| Author | Nicklaus Bertich |
| Date Started | November 3, 2026 |
| Course | CMP SCI 4760 – Operating Systems |
| Development Environment | CLion |
| Target Environment | Linux |
| Programming Language | C++ |
| Scripting Language | Bash |
| Build System | Makefile |
| Version Control | Git |

## Project Overview

This project extends the operating system simulator developed in previous projects by implementing dynamic resource allocation, resource contention management, deadlock detection, and deadlock recovery.

The operating system simulator (`oss`) manages a finite pool of resources shared among multiple concurrently active child processes. Throughout their execution, processes dynamically request and release resources through message-based interprocess communication.

When requested resources are unavailable, processes are placed into a blocked state until their requests can be satisfied.

A deadlock detection algorithm periodically evaluates resource availability, current allocations, and outstanding requests to determine whether processes can eventually complete execution.

When a deadlock is detected, OSS implements a selective process termination policy that identifies and terminates the youngest deadlocked process, reclaims its allocated resources, and reevaluates the system.

Additional functionality includes synchronized process termination, configurable logging, resource allocation statistics, automated stress testing, and IPC resource cleanup.

## Project Purpose

The purpose of this project is to simulate resource management within an operating system through the implementation of dynamic resource allocation, resource contention handling, and deadlock detection.

Building upon the process management and interprocess communication mechanisms established in previous projects, the operating system simulator manages a finite pool of resources that concurrent processes can request, acquire, and release throughout their execution.

Additionally, the project demonstrates blocked process management, resource availability tracking, and deadlock recovery through selective process termination and resource reclamation.

A deadlock detection algorithm periodically evaluates resource allocations and outstanding requests to identify deadlocked processes and restore normal system operation.

Detailed system logging and performance statistics are incorporated to evaluate resource allocation efficiency, deadlock frequency, and recovery operations.

## Key Features

- Dynamic resource allocation and reclamation.
- Management of multiple resource classes and instances.
- Randomized resource requests and releases.
- Resource availability tracking.
- Per-process resource allocation tracking.
- Outstanding resource request management.
- Ready and blocked process queues.
- Periodic deadlock detection.
- Deadlock recovery through selective process termination.
- Youngest-process victim selection algorithm.
- Iterative deadlock detection and recovery.
- Synchronized process termination and acknowledgment.
- Bidirectional interprocess communication using System V message queues.
- Centralized simulated system clock maintained in shared memory.
- Process management using Process Control Blocks (PCBs).
- Configurable verbose logging.
- Resource allocation and deadlock recovery statistics.
- Automated stress testing using Bash.
- Automatic compiler dependency tracking.
- Signal-based termination and IPC resource cleanup.

## System Architecture

The project consists of two primary executables, a shared memory segment, a System V message queue, a process table, and resource management data structures.

### OSS – Operating System Simulator

The `oss` executable acts as the central operating system simulator and resource manager.

Its responsibilities include:

- Parsing command-line arguments.
- Allocating and initializing shared memory.
- Creating and managing the message queue.
- Maintaining the simulated system clock.
- Initializing system resources.
- Creating and launching child processes.
- Maintaining Process Control Blocks.
- Managing ready and blocked process queues.
- Receiving resource requests and release notifications.
- Granting available resources.
- Blocking processes when resources are unavailable.
- Reclaiming released resources.
- Satisfying outstanding resource requests.
- Periodically executing the deadlock detection algorithm.
- Selecting deadlocked processes for termination.
- Synchronizing process termination and cleanup.
- Recording system activity.
- Calculating resource management statistics.
- Releasing allocated IPC resources during shutdown.

### User – Child Process

The `user` executable represents an individual process competing for resources within the simulated environment.

Each child process is responsible for:

- Receiving its assigned execution lifetime.
- Attaching to shared memory.
- Accessing the message queue.
- Waiting for communication from OSS.
- Tracking its allocated resources.
- Randomly determining whether to request or release a resource.
- Selecting an eligible resource type.
- Communicating resource operations to OSS.
- Respecting the maximum allocation limits of each resource class.
- Monitoring its simulated execution lifetime.
- Responding to termination instructions.
- Terminating when its execution lifetime expires or when instructed by OSS.

Child processes do not directly modify global resource availability. All resource allocation decisions are centrally managed by OSS.

### Shared Resource Definitions

The `resources.h` header file provides shared resource definitions accessible to both OSS and its child processes.

Maintaining these definitions in a centralized header ensures that both executables operate using consistent resource limits and configuration parameters.

Compiler-generated dependency files are incorporated into the Makefile to ensure that changes to shared header files trigger recompilation of the affected executables.

## Resource Management

### Resource Configuration

The simulator manages five distinct resource classes, each containing a configurable number of instances.

| Resource Class | Description |
|---|---|
| R0 | Resource class 0 |
| R1 | Resource class 1 |
| R2 | Resource class 2 |
| R3 | Resource class 3 |
| R4 | Resource class 4 |

Each resource class represents a finite pool of interchangeable resource instances.

Although individual processes cannot request more instances of a resource than exist within the system, multiple processes may collectively request more resources than are currently available.

This creates resource contention and introduces the possibility of deadlock.

### Resource Management Data Structures

OSS maintains information regarding available resources, current allocations, and outstanding requests.

| Data Structure | Description |
|---|---|
| Total Resources | Total number of instances defined for each resource class |
| Available Resources | Number of currently unallocated instances of each resource |
| Allocated Resources | Number of instances currently assigned to individual processes |
| Outstanding Requests | Resources requested by processes but not yet granted |
| Ready Queue | Processes eligible to communicate with OSS |
| Blocked Queue | Processes waiting for unavailable resources |

These data structures provide the information necessary for resource allocation decisions, process state management, and deadlock detection.

### Resource Allocation

When a process requests a resource, OSS evaluates the availability of the requested resource class.

If an instance is available:

1. The resource request is granted.
2. The available resource count is decremented.
3. The process's resource allocation is updated.
4. The process remains eligible for execution.

If an instance is unavailable:

1. The outstanding request is recorded.
2. The process is marked as blocked.
3. The process is moved to the blocked queue.
4. Further execution opportunities are withheld until the outstanding request can be satisfied.

This prevents blocked processes from continuing to generate resource requests while waiting for an existing request to be fulfilled.

### Resource Release

When a process releases a resource:

1. The process's allocation for the resource is decremented.
2. The available resource count is incremented.
3. OSS reevaluates outstanding resource requests.
4. Eligible blocked processes may receive the newly available resource.

When a process terminates, all resources allocated to that process are reclaimed and returned to the available resource pool.

### Resource Conservation

Resource management must maintain the following invariant for each resource class:

```
Total Resources = Available Resources + Allocated Resources
```

Maintaining this relationship ensures that resource instances are neither lost nor incorrectly created during allocation, release, process termination, or deadlock recovery.

## Process State Management

The simulator manages process execution through ready and blocked queues.

| State | Description |
|---|---|
| Ready | Process is eligible to communicate with OSS |
| Running | Process is currently participating in a resource management operation |
| Blocked | Process is waiting for an unavailable resource |
| Terminated | Process has exited and its resources have been reclaimed |

### Blocked Process Management

Unlike Project 4, where processes became blocked for a predetermined simulated I/O interval, processes in this implementation remain blocked until their outstanding resource requests can be satisfied.

The duration of a blocked state depends on resource availability rather than a fixed waiting period.

When a requested resource becomes available, OSS:

1. Identifies an eligible blocked process.
2. Grants its outstanding resource request.
3. Updates the resource allocation information.
4. Clears the outstanding request.
5. Updates the process state.
6. Returns the process to the ready queue.

This mechanism ensures that blocked processes resume execution only after their resource requirements have been satisfied.

## Deadlock Detection

### Deadlock Conditions

A resource-allocation deadlock occurs when a group of processes cannot continue execution because each is waiting for resources that cannot become available without intervention.

The simulator provides an environment in which the four necessary Coffman conditions for deadlock can occur.

| Condition | Description |
|---|---|
| Mutual Exclusion | An allocated resource instance cannot simultaneously be assigned to another process |
| Hold and Wait | A process may hold allocated resources while requesting additional resources |
| No Preemption | Resources are not ordinarily reclaimed from active processes without their cooperation |
| Circular Wait | Processes may form a circular dependency involving unavailable resources |

The simulator permits resource contention to occur naturally and uses deadlock detection and recovery rather than proactively preventing all potentially unsafe resource allocations.

### Deadlock Detection Algorithm

The deadlock detection algorithm evaluates whether active processes can eventually complete based on current resource availability, allocated resources, and outstanding requests.

The algorithm operates on temporary representations of the system's resource management data structures.

| Component | Purpose |
|---|---|
| Available | Represents currently available resource instances |
| Allocation | Represents resources currently allocated to each process |
| Request | Represents outstanding resource requests |
| Work | Temporary resource availability used during detection |
| Finish | Tracks processes that can be considered capable of completing |

The detection procedure follows an iterative approach:

1. Initialize temporary resource availability and process completion information.
2. Identify a process whose outstanding resource request can be satisfied using the temporary available resources.
3. Simulate the completion of that process.
4. Return its allocated resources to the temporary resource pool.
5. Mark the process as capable of completing.
6. Repeat while additional processes can be marked as capable of completing.
7. Identify remaining active processes that cannot complete under the simulated resource conditions.

Processes that remain unable to complete are identified as deadlocked.

The algorithm performs hypothetical resource allocation and reclamation without modifying the actual system resource state.

### Deadlock Detection Frequency

Deadlock detection is performed periodically according to the simulated system clock.

The assignment defines a detection interval of one simulated second.

Periodic detection allows the simulator to identify deadlocks while avoiding the overhead of executing the detection algorithm after every individual resource operation.

### Deadlock Detection vs. Deadlock Avoidance

This project implements deadlock detection rather than deadlock avoidance.

| Strategy | Description |
|---|---|
| Deadlock Prevention | Restricts resource management policies to eliminate at least one necessary deadlock condition |
| Deadlock Avoidance | Evaluates resource requests to avoid entering unsafe system states |
| Deadlock Detection | Allows deadlocks to occur and periodically identifies them |
| Deadlock Recovery | Restores system operation after a deadlock has been identified |

Unlike Banker's Algorithm, this implementation does not require advance knowledge of each process's maximum future resource demand to evaluate every allocation decision.

Resources are granted when available, and deadlocks are resolved when detected.

## Deadlock Recovery

### Recovery Strategy

When the deadlock detection algorithm identifies deadlocked processes, OSS initiates a recovery procedure.

The recovery procedure consists of:

1. Identifying the deadlocked processes.
2. Selecting a process for termination.
3. Sending a termination instruction to the selected process.
4. Waiting for the process to acknowledge the termination instruction.
5. Confirming process termination using `waitpid()`.
6. Reclaiming the terminated process's allocated resources.
7. Removing its Process Control Block.
8. Reevaluating resource availability and outstanding requests.
9. Reexecuting the deadlock detection algorithm.
10. Repeating recovery operations until the detected deadlock has been resolved.

This iterative approach avoids unnecessarily terminating every process involved in a deadlock.

### Victim Selection Algorithm

The deadlock recovery mechanism implements a youngest-process victim selection policy.

Initially, the recovery procedure selected the first deadlocked process encountered in the process table.

Although this approach was functional, it did not consider how long each process had been executing or the amount of work that could potentially be lost through termination.

The revised victim selection algorithm identifies the deadlocked process with the most recent simulated start time.

The procedure creates a temporary table containing:

- Process identifiers of deadlocked processes.
- Simulated start times in seconds.
- Simulated start times in nanoseconds.

These timestamps are compared to identify the process that entered the system most recently.

### Victim Selection Example

Consider the following hypothetical deadlocked processes:

| Process | Simulated Start Time | Relative Age |
|---|---:|---|
| P1 | 0.500 seconds | Oldest |
| P2 | 1.200 seconds | Intermediate |
| P3 | 2.400 seconds | Youngest |

The victim selection algorithm selects P3 for termination because it has the most recent start time.

Following termination, P3's allocated resources are reclaimed, and the deadlock detection algorithm is executed again.

### Victim Selection Rationale

The youngest-process selection policy is based on the assumption that recently created processes have generally completed less work than processes that have been active for longer periods.

The intended benefits include:

- Minimizing potentially wasted computation.
- Preserving longer-running processes.
- Avoiding arbitrary process termination.
- Providing a consistent recovery policy.
- Limiting unnecessary process termination through repeated deadlock evaluation.

Process age serves as a heuristic for completed work rather than a direct measurement of CPU service time. Consequently, this policy does not guarantee the minimum possible recovery cost in every scenario.

## Interprocess Communication

OSS and its child processes communicate through a System V message queue.

The message queue facilitates resource management operations, process coordination, and synchronized termination.

| System Call | Purpose |
|---|---|
| `msgget()` | Creates or accesses a message queue |
| `msgsnd()` | Sends resource management and control messages |
| `msgrcv()` | Receives resource management and control messages |
| `msgctl()` | Performs message queue control and removal operations |

### Message-Based Resource Management

Communication between OSS and its child processes supports the following operations:

| Operation | Description |
|---|---|
| Resource Request | Child process requests an instance of a resource |
| Resource Grant | OSS authorizes allocation of a requested resource |
| Resource Release | Child process releases an allocated resource |
| Normal Termination | Child process indicates that its execution lifetime has expired |
| Forced Termination | OSS instructs a deadlocked process to terminate |
| Termination Acknowledgment | Child process confirms receipt and handling of the termination instruction |

### Synchronized Process Termination

During deadlock recovery, OSS must ensure that a selected process has completed its termination procedure before removing its process table entry.

The termination sequence follows a coordinated acknowledgment model:

```
OSS                          User Process
 |                                |
 |---- Termination Request ------>|
 |                                |
 |<--- Termination Acknowledgment-|
 |                                |
 |                           Process Exits
 |
 |---- waitpid()
 |
 |---- Reclaim Resources
 |
 |---- Remove PCB
 |
 |---- Reevaluate Deadlock
```

This mechanism prevents outstanding termination messages from interfering with subsequent communication and maintains consistency between actual process lifecycles and the simulated process table.

## Shared Memory – Simulated System Clock

The simulated system clock remains accessible to OSS and all active child processes through shared memory.

| Component | Description |
|---|---|
| Seconds | Number of elapsed simulated seconds |
| Nanoseconds | Fractional component of simulated time |

OSS maintains exclusive responsibility for advancing the simulated system clock.

Child processes examine the clock to determine whether their assigned execution lifetimes have expired.

The simulated clock also provides timestamps for resource requests, allocation events, process creation, deadlock detection, and recovery operations.

## Process Control Blocks (PCBs)

OSS maintains a process table containing up to 20 Process Control Block entries.

Each PCB stores information necessary for process management, resource allocation, and deadlock detection.

| Field | Description |
|---|---|
| Occupied | Indicates whether the process table entry is in use |
| PID | Process identifier |
| Start Seconds | Simulated seconds at process creation |
| Start Nanoseconds | Simulated nanoseconds at process creation |
| Blocked | Indicates whether the process is waiting for a resource |
| Resources Allocated | Array containing the number of allocated instances of each resource class |
| Requested Resource | Resource class associated with the outstanding request |

The process table provides the information necessary to identify resource ownership, track outstanding requests, manage process states, and select deadlock recovery victims.

Process table entries are reclaimed and made available for reuse following process termination.

## System Logging

OSS records resource management and process activity to standard output and a configurable log file.

Logged information includes:

- Process creation events.
- Process table contents.
- Resource requests.
- Successful resource allocations.
- Resource releases.
- Available resource instances.
- Per-process resource allocations.
- Blocked process information.
- Process unblocking events.
- Deadlock detection executions.
- Identified deadlocked processes.
- Deadlock recovery operations.
- Selected termination victims.
- Reclaimed resources.
- Process termination events.
- Final resource management statistics.

### Verbose Logging

Verbose logging is enabled using the `-v` command-line argument.

This mode provides additional information regarding individual resource management operations, including:

- Successful resource grants.
- Resource release operations.
- Requests that result in process blocking.
- Resource allocation tables after every 20 successful grants.

Verbose mode is particularly useful when investigating resource contention, allocation consistency, and deadlock recovery behavior.

### Log File Management

Log file output is limited to 10,000 lines.

This restriction prevents excessive log file growth during prolonged execution or unexpected simulation behavior while preserving relevant diagnostic information.

## Resource Management Statistics

At termination, OSS generates a report summarizing resource allocation and deadlock recovery activity.

| Metric | Description |
|---|---|
| Total Resource Requests | Total number of resource requests received from child processes |
| Immediate Resource Grants | Number of requests satisfied without process blocking |
| Deadlock Detection Executions | Number of times the deadlock detection algorithm was executed |
| Deadlock-Related Terminations | Number of processes terminated during deadlock recovery |
| Immediate Grant Percentage | Percentage of resource requests satisfied immediately |

The immediate resource grant percentage is calculated using the following relationship:

```
Immediate Grant Percentage =
    (Immediate Resource Grants / Total Resource Requests) × 100
```

These statistics provide insight into resource contention, allocation efficiency, deadlock frequency, and the cost of recovery operations.

## Operating System Concepts

| Concept | Application |
|---|---|
| Resource Management | Managing a finite pool of shared system resources |
| Dynamic Resource Allocation | Assigning resource instances during process execution |
| Resource Contention | Managing competing requests for limited resources |
| Resource Reclamation | Recovering resources following release or termination |
| Deadlock Detection | Identifying processes unable to complete due to resource dependencies |
| Deadlock Recovery | Restoring system operation through selective process termination |
| Coffman Conditions | Understanding the conditions necessary for resource-allocation deadlock |
| Victim Selection | Selecting a deadlocked process based on simulated process age |
| Process State Management | Managing ready, blocked, running, and terminated processes |
| Interprocess Communication | Coordinating resource operations through message queues |
| Process Synchronization | Coordinating termination through acknowledgments and `waitpid()` |
| Process Control Blocks | Maintaining process metadata and resource allocation information |
| Simulated Time | Maintaining execution lifetimes and detection intervals |
| Signal Handling | Responding to interrupts and abnormal termination |
| Automated Testing | Evaluating system reliability through repeated execution |
| Dependency Management | Automatically recompiling affected source files following header modifications |
| System Logging | Recording resource allocation and deadlock recovery activity |

## Compilation

Compile the project by executing the following command from the project directory:

```bash
make
```

The
