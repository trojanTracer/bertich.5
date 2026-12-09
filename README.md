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

The Makefile generates the following executables:

- `oss` – Central operating system simulator and resource manager.
- `user` – Child process executable.

To remove generated executables and object files:

```bash
make clean
```

### Automatic Dependency Tracking

The Makefile incorporates compiler-generated dependency files to track relationships between source files and included header files.

This ensures that modifications to shared definitions, particularly those contained in `resources.h`, trigger recompilation of the affected source files.

Automatic dependency tracking reduces the possibility of inconsistent executable builds resulting from outdated shared resource definitions.

## Execution

### Command-Line Syntax

```bash
./oss [-h] [-n proc] [-s simul] [-t timelimit] [-i interval] [-f logfile] [-v]
```

### Command-Line Arguments

| Argument | Description |
|---|---|
| `-h` | Displays the help message |
| `-n` | Total number of child processes to launch |
| `-s` | Maximum number of simultaneously active child processes |
| `-t` | Maximum simulated execution lifetime for child processes, in seconds |
| `-i` | Minimum simulated time between process launches, in seconds |
| `-f` | Specifies the system log file |
| `-v` | Enables verbose resource management logging |

### Example Execution – Standard Mode

```bash
./oss -n 3 -s 2 -t 4.3 -i 0.6 -f log.txt
```

This configuration instructs OSS to:

- Launch a total of three child processes.
- Allow no more than two child processes to remain active simultaneously.
- Use a maximum simulated execution lifetime of 4.3 seconds.
- Enforce a minimum simulated interval of 0.6 seconds between process launches.
- Dynamically manage resource requests and releases.
- Periodically execute the deadlock detection algorithm.
- Perform deadlock recovery when necessary.
- Record system activity in `log.txt`.
- Report resource management statistics upon completion.

### Example Execution – Verbose Mode

```bash
./oss -n 3 -s 2 -t 4.3 -i 0.6 -f log.txt -v
```

This configuration enables additional resource allocation, release, blocking, and resource table logging.

## Project Challenges and Solutions

### Deadlock Detection and System State Preservation

**Challenge**

One of the most significant implementation challenges involved developing a deadlock detection algorithm capable of distinguishing between processes that were temporarily blocked and processes that were unable to complete due to deadlock.

The algorithm needed to evaluate available resources, outstanding requests, and existing allocations while simulating hypothetical process completion.

However, these hypothetical calculations could not be allowed to modify the actual resource management state.

**Root Cause**

The initial implementation assumed that passing arrays to a function would create independent copies of their contents.

In C++, ordinary array parameters generally decay into pointers to their underlying elements. Consequently, modifications performed through these parameters affected the original arrays.

This introduced the possibility of corrupting actual resource availability and allocation information during deadlock detection.

**Solution**

Separate temporary arrays were introduced to perform the hypothetical resource allocation and reclamation calculations.

The deadlock detection algorithm was revised to operate on these temporary data structures rather than modifying the actual system resource state.

This preserved the integrity of resource management information while allowing the algorithm to evaluate whether processes could eventually complete.

The experience reinforced the importance of understanding array parameter semantics, data ownership, and isolation between hypothetical calculations and actual system state.

### Process Synchronization and Message Queue Communication

**Challenge**

During testing, the simulator occasionally exhibited unexpected behavior following the termination of a deadlocked process.

The issue was intermittent, making it difficult to reproduce consistently through individual manual executions.

**Root Cause**

OSS could continue execution before the selected process had finished handling its termination instruction.

This created a synchronization issue in which outstanding messages could remain in the message queue and interfere with subsequent communication.

The simulated process table could also become inconsistent with the actual lifecycle of the terminated process.

**Solution**

The deadlock recovery procedure was modified to require explicit synchronization between OSS and the selected process.

OSS now waits for the process to acknowledge its termination instruction and uses `waitpid()` to confirm that the process has exited before completing resource reclamation and process table cleanup.

This ensures that termination-related communication is completed before OSS proceeds with subsequent resource management operations.

Following this correction, the simulator successfully completed 100 consecutive stress tests without encountering the previously observed synchronization issue.

### Resource Allocation and Process Blocking

**Challenge**

Resource allocation required maintaining consistency between resource availability, individual process allocations, outstanding requests, and process states.

Processes requesting unavailable resources needed to remain blocked without continuing to generate additional resource requests.

Additionally, processes needed to resume execution correctly when their outstanding requests could be satisfied.

**Solution**

Resource allocation and process state management were integrated through dedicated ready and blocked queues.

When a resource request cannot be satisfied, the process is marked as blocked and its outstanding request is recorded.

When resources become available, OSS reevaluates blocked processes, grants eligible outstanding requests, updates their allocation information, and returns them to the ready queue.

This approach maintains consistency between process execution eligibility and resource availability.

### Deadlock Recovery Victim Selection

**Challenge**

The initial deadlock recovery mechanism terminated the first deadlocked process encountered in the process table.

This approach did not consider process age or the potential amount of computation lost through termination.

**Solution**

A youngest-process victim selection algorithm was introduced.

The algorithm compares the simulated start times of deadlocked processes and selects the most recently created process for termination.

This provides a consistent recovery policy intended to reduce potentially wasted computation while preserving longer-running processes.

Following each termination, the system is reevaluated to determine whether additional recovery operations are necessary.

### Shared Header Dependency Management

**Challenge**

Modifications to the shared `resources.h` header file did not consistently trigger recompilation of both executables.

This created the possibility of OSS and its child processes operating with inconsistent resource definitions.

**Root Cause**

The original Makefile did not adequately track dependencies between source files and included header files.

**Solution**

Compiler-generated dependency files were incorporated into the Makefile.

This allows the build system to automatically identify affected source files and recompile them when shared header definitions change.

The revised build configuration improves compilation reliability and maintains consistency between executable components.

## Testing and Validation

### Automated Stress Testing

Automated Bash testing was utilized to repeatedly execute the simulator and identify intermittent resource management and synchronization failures.

The testing process provides the following functionality:

- Repeated execution of the operating system simulator.
- Tracking of successful executions.
- Tracking of failed executions.
- Identification of intermittent communication failures.
- Validation of deadlock detection and recovery behavior.
- Regression testing following implementation changes.

Automated testing was particularly valuable when investigating the intermittent synchronization issue associated with deadlocked process termination.

### Stress Testing Results

Following the implementation of synchronized process termination and acknowledgment handling, the simulator successfully completed 100 consecutive stress tests.

| Metric | Result |
|---|---:|
| Total Test Executions | 100 |
| Successful Executions | 100 |
| Failed Executions | 0 |
| Observed Success Rate | 100% |

These results demonstrate successful execution under the tested configuration and provide evidence that the previously observed termination synchronization issue was resolved.

### Functional Validation

Additional areas of functional validation include:

- Correct parsing of command-line arguments.
- Successful shared memory and message queue initialization.
- Enforcement of concurrent process limits.
- Correct resource initialization.
- Resource request and release operations.
- Immediate resource allocation.
- Resource availability tracking.
- Per-process resource allocation tracking.
- Blocking processes when resources are unavailable.
- Granting outstanding resource requests.
- Correct blocked process recovery.
- Resource reclamation following normal termination.
- Accurate deadlock detection.
- Preservation of actual system state during deadlock detection.
- Youngest-process victim selection.
- Synchronized forced termination.
- Iterative deadlock recovery.
- Resource allocation statistics.
- Standard and verbose logging.
- Log file output restrictions.
- Automatic header dependency tracking.
- Signal-based termination.
- IPC resource cleanup.

### IPC Resource Inspection

Linux provides utilities for inspecting and managing System V IPC resources.

To inspect existing shared memory segments:

```bash
ipcs -m
```

To inspect existing message queues:

```bash
ipcs -q
```

To manually remove a shared memory segment if necessary:

```bash
ipcrm -m <shmid>
```

To manually remove a message queue if necessary:

```bash
ipcrm -q <msqid>
```

These utilities are particularly useful when investigating abnormal termination or residual IPC resource allocations.

## Generative AI Disclosure

**Generative AI Used:** ChatGPT

Generative AI was utilized during the original development of this project as a troubleshooting and technical reference resource.

### Prompts and Assistance

| Prompt | Assistance Provided |
|---|---|
| Why does my program occasionally fail after terminating a deadlocked process? | Assisted in investigating an intermittent synchronization issue involving outstanding message queue communication and process termination |
| How do I make my Makefile recompile both programs when a shared header changes? | Explained how compiler-generated dependency files could be incorporated into the Makefile |

### Summary

ChatGPT was initially consulted after the simulator exhibited intermittent execution failures following the termination of deadlocked processes.

Through debugging discussions, the issue was traced to OSS continuing execution before the selected process had completed its termination procedure.

The implementation was revised to require a termination acknowledgment from the child process and confirmation of process exit through `waitpid()` before completing resource reclamation and process table cleanup.

Following these changes, the simulator successfully completed 100 consecutive stress tests without encountering the previously observed synchronization issue.

Additional assistance involved resolving a Makefile dependency management issue associated with the shared `resources.h` header file.

Compiler-generated dependency files were incorporated into the build system to ensure that changes to shared header definitions triggered recompilation of affected source files.

Generative AI assistance was primarily used to investigate specific technical problems and improve implementation reliability.

## Academic Context

This project was developed as part of CMP SCI 4760 – Operating Systems.

It is the fifth project in a progressive series of operating system implementations designed to establish practical experience with Linux system calls, process management, interprocess communication, scheduling, resource management, and memory management.

Building upon the process coordination and scheduling infrastructure introduced in previous projects, this implementation introduces dynamic resource allocation, resource contention, deadlock detection, and selective process termination.

The project provides practical experience with resource allocation algorithms, process synchronization, deadlock recovery policies, automated stress testing, and system reliability.

These concepts further establish the foundation for implementing more advanced operating system resource and memory management mechanisms.
