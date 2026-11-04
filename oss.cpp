/*
 * Created by Nicklaus Bertich on 11/03/26.
 */


/*
 *  Header Files
 */
#include <iostream>
#include <unistd.h>
#include <sys/wait.h>
#include <sys/shm.h>
#include <csignal>
#include <sched.h>
#include <sys/msg.h>
#include <deque>
using namespace std;


/*
 *  Function Prototypes
 */
void help();
int* createSharedMemory();
double incrementClock(int&, int&);
void deleteEntry(int);
void launchUser(double, int, int);
void fillTable(pid_t, int, int);
void printTable(int, int, int);
void handler(int);
void printQueues();
void blockProcess(int, int, int, int);
int unblockProcess();
void printResources();
void handleDeadlock(int);


/*
 *  Define the Process Control Table
 */
struct PCB {
    bool occupied;              //Boolean whether the spot is taken or not
    pid_t pid;                  //Process id number
    int startSeconds;           //Simulated seconds of when the process starts... Estimate
    int startNano;              //Simulated nanoseconds of when the process starts.. Estimate
    int eventWaitSec;           //Simulated seconds until the process becomes unblocked
    int eventWaitNano;          //Simulated nanoseconds until the process becomes unblocked
    int blocked;                //Boolean whether the process is blocked or not
    int resourcesAllocated[5];  //Current resources a process holds
    int requestedResource;      //What resource a process is currently waiting for
};


void deadlockDetectionAlgorithm(int [], PCB[]);


/*
 * Define a message buffer for OSS
 */
#define PERMS 0644

typedef struct msgbuffer {
    long mtype;
    int intData;
} msgbuffer;


/*
 *  Global Variables
 */
msgbuffer sndbuf;
msgbuffer rcvbuf;
PCB processTable[20];    //Creates an array of process tables
int shm_id = -1;         //Shared memory id
int* CLOCK = nullptr;    //System clock pointer
string filename;         //The log file name variable
int msqid;               //ID of the message
FILE* outputFile;        //Pointer to the log file
deque<int> q0;           //Queue to hold the PID
int blocked[20];         //Array of blocked queue processes. Holds the PID
int logLines = 0;        //Hold the number of log lines
int RESOURCES[5] = {2, 2, 2, 2, 2};
int runningProcesses = 0;           //Current number of processes running

//Change the normal clock increment value here!!
int const CLOCKINCREMENT = 10e6; //10,000,000 nanoseconds


int main(int argc, char* argv[]) {
    //Used to hold and parse the command line arguments
    int option, proc = 0, simul = 0;
    double lifeTime = 0.0, iter = 0.0;


    /*
     *  Turn on alarm handler and set up alarm call
     */
    signal(SIGALRM, handler);
    signal(SIGINT, handler);
    alarm(1);


    /*
     *  Parse the command line arguments (-h -n -s -t -i)
     */
    //Check if no arguments are provided
    if (argc == 1) {
        printf("Use option -h for assistance\n");
        printf("Running oss with default arguments...\n");
    }

    while ((option = getopt(argc, argv, "hn:s:t:i:f:")) != -1) {
        switch (option) {
        case 'h':
            help();
            break;
        case 'n':
            proc = stoi(optarg);
            break;
        case 's':
            simul = stoi(optarg);
            break;
        case 't':
            lifeTime = stod(optarg);
            break;
        case 'i':
            iter = stod(optarg);
            break;
        case 'f':
            filename = optarg;
            break;
        default:
            printf("Use option -h for assistance\n");
            return 1;
            break;
        }
    }


    /*
     *  Input Validation
     */
    if (proc < 1 || proc > 20) {
        //Must be ran with a minimum of 1 process. Must not be ran with more than 20 processes.
        proc = 1;
    }
    if (simul < 1 || simul > 20) {
        //Must be ran with at least 1 process simultaneously. Must not be ran with more than 20 simultaneously.
        simul = 1;
    }
    if (lifeTime <= 0 || lifeTime > 20) {
        //Each user must for a positive amount of time. No user can run for more than 20 seconds.
        lifeTime = 0.5;
    }
    if (iter <= 0 || iter > 10) {
        //Interval has to be positive. Must not be more than 10 seconds
        iter = 0.2;
    }
    if (filename.empty()) {
        //No filename was provided
        filename = "output.txt";
    }


    /*
     *  Print starting parameters
     */
    cout << "OSS starting... \tPID: " << getpid() << "\tPPID: " << getppid() << endl;
    cout << "Called with:" << endl;
    cout << "-n " << proc << endl;
    cout << "-s " << simul << endl;
    cout << "-t " << lifeTime << endl;
    cout << "-i " << iter << endl;
    cout << "-f " << filename.c_str() << endl << endl;


    /*
     * Get a chunk of shared memory, initialize the clock, and open the file
     */
    CLOCK = createSharedMemory();
    int* sec = &CLOCK[0];
    int* nano = &CLOCK[1];
    *sec = *nano = 0;
    outputFile = fopen(filename.c_str(), "w");


    /*
     * Set-up the message queue for OSS
     */
    key_t key;
    system("touch msgq.txt");

    // Get a key for our message queue
    if ((key = ftok("msgq.txt", 1)) == -1) {
        printf("Parent:... Error in ftok\n");
        signal(SIGTERM, handler);
    }

    // Create our message queue
    if ((msqid = msgget(key, PERMS | IPC_CREAT)) == -1) {
        printf("Parent:... Error in msgget\n");
        signal(SIGTERM, handler);
    }
    printf("OSS has created the message queue\n\n");


    /*
     *  Initially launch the limit number of processes
     */
    int total = 0; //Total number of processes that have launched

    //Launch the first user and fill PCB
    launchUser(lifeTime, *sec, *nano);
    incrementClock(*sec, *nano);
    printTable(getpid(), *sec, *nano);
    runningProcesses++;
    total++;

    //Determine the next launch time
    double nextLaunchTime = iter;

    //Continue launching until simul is reached abiding by the specified interval period
    while (runningProcesses < simul && total < proc) {
        incrementClock(*sec, *nano);
        fprintf(outputFile, "OSS: OSS spent %dns waiting to launch next process\n", CLOCKINCREMENT);

        if (*sec + *nano >= nextLaunchTime) {
            launchUser(lifeTime, *sec, *nano);
            incrementClock(*sec, *nano);
            printTable(getpid(), *sec, *nano);
            runningProcesses++;
            total++;

            //Update next launch window
            nextLaunchTime = *sec + *nano + iter;
        }
    }


    /*
     *  Continue to loop until until theres no more users to launch and all users have expired
     */
    int printProcessTableS = *sec;           //Hold seconds of when to print process table
    int printProcessTableN = *nano + 500e6;  //Hold nanoseconds of when to print process table
    int deadlockDetection = 1;      //Hold the next time run deadlock detection
    int id = 0;     //Hold the process id of next user to send message to
    int index = 0;  //Hold the process table index of a PID

    //Normalize clock when nanoseconds reaches/exceeds 1,000,000,000
    if (printProcessTableN >= 1e9) {
        printProcessTableN -= 1e9;
        printProcessTableS++;
    }


    while (total < proc || runningProcesses > 0) {
        //Determine if a new user should be launched abiding by the rules
        if (runningProcesses < simul && total < proc && *sec + *nano >= nextLaunchTime) {
            launchUser(lifeTime, *sec, *nano);
            printTable(getpid(), *sec, *nano);
            runningProcesses++;
            total++;

            //Update next launch window
            nextLaunchTime = *sec + *nano + iter;
        }


        //Determine if any blocked process should be changed to ready
        unblockProcess();


        //Increment the clock
        incrementClock(*sec, *nano);


        //Check if there is a process ready to run
        if (!q0.empty()) {
            id = q0.front();
            q0.pop_front();
        }
        else
            deadlockDetectionAlgorithm(RESOURCES, processTable);


        //There exists a process ready to run
        if (id != 0) {
            //Send a message to the user process
            sndbuf.mtype = id;
            if (logLines < 10000) {
                fprintf(outputFile, "OSS: Dispatching process %d at time %d:%d\n", id, *sec,
                        *nano);
                logLines++;
            }
            if (msgsnd(msqid, &sndbuf, sizeof(msgbuffer) - sizeof(long), 0) == -1) {
                printf("OSS failed to send message to user %d!\n", id);
                signal(SIGTERM, handler);
            }


            //Receive a message from the user process
            if (msgrcv(msqid, &rcvbuf, sizeof(msgbuffer) - sizeof(long), getpid(), 0) == -1) {
                printf("OSS failed to receive message from user %d!\n", id);
                signal(SIGTERM, handler);
            }
            printf("OSS received %d as a message from user %d\n\n", rcvbuf.intData, id);


            //OSS determines what the user sent back
            if (rcvbuf.intData == 0) {
                //User is going to terminate

                if (logLines < 10000) {
                    fprintf(outputFile, "OSS: User %d is planning to terminate\n", id);
                    logLines++;
                }
                printf("User %d is planning to terminate\n", id);

                wait(nullptr);
                deleteEntry(id);

                printQueues();
            }
            else if (rcvbuf.intData > 0) {
                //User is requesting a resource

                if (logLines < 10000) {
                    fprintf(outputFile, "OSS: User %d is requesting resource %d\n", id, rcvbuf.intData);
                    logLines++;
                }

                if (RESOURCES[rcvbuf.intData - 1] == 0) {
                    fprintf(outputFile, "OSS: Resource %d not available... Blocking process %d\n", rcvbuf.intData, id);
                    blockProcess(id, *sec, *nano, rcvbuf.intData);
                } else {
                    fprintf(outputFile, "OSS: User %d is being granted resource %d\n", id, rcvbuf.intData);

                    //Update global resources
                    RESOURCES[abs(rcvbuf.intData) - 1]--;

                    //Update PCB resources
                    while (processTable[index].pid != id)
                        index++;
                    processTable[index].resourcesAllocated[abs(rcvbuf.intData) - 1]++;

                    //Place user back into queue
                    q0.push_back(id);

                    printResources();
                }

            }
            else {
                //User is releasing a resource

                if (logLines < 10000) {
                    fprintf(outputFile, "OSS: User %d is releasing resource %d\n", id, -rcvbuf.intData);
                    logLines++;
                }

                //Update global resources
                RESOURCES[abs(rcvbuf.intData) - 1]++;

                //Update PCB resources
                while (processTable[index].pid != id)
                    index++;
                processTable[index].resourcesAllocated[abs(rcvbuf.intData) - 1]--;

                //Place user back into queue
                q0.push_back(id);

                printResources();
            }


            //Reset id and index for next pass
            id = 0;
            index = 0;
        }


        //Increment the clock
        incrementClock(*sec, *nano);


        //Output process table, queues, and resources every half second of simulated time
        if (*sec >= printProcessTableS && *nano >= printProcessTableN) {
            printTable(getpid(), *sec, *nano);
            printQueues();
            printResources();

            //Update next time interval
            printProcessTableN += 500e6;

            //Normalize clock when nanoseconds reaches/exceeds 1,000,000,000
            if (printProcessTableN >= 1e9) {
                printProcessTableN -= 1e9;
                printProcessTableS++;
            }
        }


        //Run deadlock detection every second of simulated time
        // if (*sec >= deadlockDetection) {
        //     deadlockDetectionAlgorithm();
        //
        //     //Update next time interval
        //     deadlockDetection++;
        // }
    }


    /*
     *  Check if process table and queues are truly empty
     */
    bool tableFlag = false;
    for (auto& i : processTable)
        if (i.occupied)
            tableFlag = true;
    if (tableFlag) {
        printf("Process table is not empty!\n");
        signal(SIGTERM, handler);
    }
    if (!q0.empty()) {
        printf("Queues are not empty!\n");
        signal(SIGTERM, handler);
    }


    /*
     *  Print final summary
     */
    fprintf(outputFile, "\nOSS Terminating... \tPID: %d\tPPID: %d\n", getpid(), getppid());
    printf("\nOSS Terminating... \tPID: %d\tPPID: %d\n", getpid(), getppid());
    printf("%d user(s) were launched and terminated\n", total);


    /*
     *  End of program
     */
    fclose(outputFile);
    shmdt(CLOCK);
    CLOCK = nullptr;
    shmctl(shm_id, IPC_RMID, nullptr);
    if (msgctl(msqid, IPC_RMID, nullptr) == -1) {
        printf("msgctl to get rid of queue in parent failed\n");
        exit(1);
    }
    return 0;
}


/*
 *  Function to print the entirety of the process table
 */
void printTable(int pid, int s, int ns) {
    int len;                  //Used along with the buffer
    static char buffer[4600]; //The buffer used to write into

    len = snprintf(buffer, sizeof(buffer),
                   "\nOSS PID: %d\t"
                   "SysClockSecs: %d\t"
                   "SysClockNano: %03d,%03d,%03d\n",
                   pid, s, ns / 1000000, ns / 1000 % 1000, ns % 1000);
    logLines++;

    len += snprintf(buffer + len, sizeof(buffer) - len, "-----Process Table-----\n"
                    "%1s    %-5s    %-11s    %-12s    %-15s    %-15s    %-15s    %-7s    %-7s\n",
                    "#", "PID", "StartS(est)", "StartN(est)", "EventWaitS(est)",
                    "EventWaitN(est)", "Resources Held", "Blocked", "Request");
    logLines++;

    for (int i = 0; i < 20; i++) {
        if (processTable[i].occupied) {
            len += snprintf(buffer + len, sizeof(buffer) - len,
                            "%1d    %-5d    %-11d    %-12d    %-15d    %-15d    ",
                            i, processTable[i].pid, processTable[i].startSeconds, processTable[i].startNano,
                            processTable[i].eventWaitSec, processTable[i].eventWaitNano);

            for (int j : processTable[i].resourcesAllocated) {
                len += snprintf(buffer + len, sizeof(buffer) - len,
                    "%d  ", j);
            }

            len += snprintf(buffer + len, sizeof(buffer) - len,
                "    %-7d    %-7d\n",
                processTable[i].blocked, processTable[i].requestedResource);

            logLines++;
        }
    }
    len += snprintf(buffer + len, sizeof(buffer) - len, "\n");
    write(STDOUT_FILENO, buffer, len);
    if (logLines < 10000)
        fprintf(outputFile, "%s", buffer);
}


/*
 *  Function to fill the Process Control Block table
 */
void fillTable(pid_t ID, int startS, int startN) {
    //Find the first available process table slot
    int index = 0;
    while (processTable[index].occupied == true)
        index++;

    //Put information into first available process table slot
    processTable[index].occupied = true;
    processTable[index].pid = ID;
    processTable[index].startSeconds = startS;
    processTable[index].startNano = startN;

    processTable[index].eventWaitSec = 0;
    processTable[index].eventWaitNano = 0;

    processTable[index].blocked = false;

    for (int & i : processTable[index].resourcesAllocated)
        i = 0;

    processTable[index].requestedResource = 0;
}


/*
 *  Function that prints a helpful reminder of how to run this program
 */
void help() {
    cout << "The acceptable options and arguments are: " << endl;
    cout << "-h   \t    -> Displays this help message" << endl;
    cout << "-n ##\t    -> Specify the total number of processes to launch" << endl;
    cout << "-s ##\t    -> Specify the number of processes that can be running simultaneously" << endl;
    cout << "-t ##.##    -> Specify how long (in seconds) each user process run for" << endl;
    cout << "-i ##.##    -> Specify the minimum interval between user launches" << endl;
    cout << "-f   \t    -> Specify the file name to send OSS output" << endl;
    cout << "EXAMPLE USE CASE: \t ./oss -n 5 -s 2 -t 2.5 -i 0.4 -f output.txt" << endl;
}


/*
 *  Function to create a shared section of memory to be used by oss and user processes
 */
int* createSharedMemory() {
    const int BUFF_SZ = sizeof(int) * 2;

    int shm_key = ftok("oss.cpp", 0);
    if (shm_key == -1) {
        printf("Parent:... Error in ftok\n");
        exit(1);
    }

    shm_id = shmget(shm_key, BUFF_SZ, 0700 | IPC_CREAT);
    if (shm_id == -1) {
        printf("Parent:... Error in shmget\n");
        exit(1);
    }

    int* clock = (int*)shmat(shm_id, nullptr, 0);
    if (clock == nullptr) {
        printf("Parent:... Error in shmat\n");
        exit(1);
    }

    return clock;
}


/*
 *  Function to increment the clock
 */
double incrementClock(int& seconds, int& nanoseconds) {
    nanoseconds += CLOCKINCREMENT;

    //Normalize clock when nanoseconds reaches/exceeds 1,000,000,000
    if (nanoseconds >= 1e9) {
        nanoseconds -= 1e9;
        seconds++;
    }

    return seconds + nanoseconds / 1e9;
}


/*
 *  Function to delete an entry in the process table
 */
void deleteEntry(int id) {
    int index = 0;

    //Find the index of the PID entry in the process table
    while (processTable[index].pid != id)
        index++;

    //Clear/free the PCB slot
    processTable[index].occupied = false;
    processTable[index].pid = 0;
    processTable[index].startSeconds = 0;
    processTable[index].startNano = 0;
    processTable[index].eventWaitSec = 0;
    processTable[index].eventWaitNano = 0;
    processTable[index].blocked = false;
    processTable[index].requestedResource = 0;

    //Un-allocate the resources and give them back to OSS
    for (int j = 0; j < 5; j++)
        RESOURCES[j] += processTable[index].resourcesAllocated[j];

    for (int & i : processTable[index].resourcesAllocated)
        i = 0;

    printResources();

    runningProcesses--;
}


/*
 *  Function to launch a user process
 */
void launchUser(double lifeTime, int seconds, int nanoseconds) {
    int lifeSeconds = static_cast<int>(lifeTime);
    int lifeNanoseconds = static_cast<int>((lifeTime - lifeSeconds) * 1e9);

    //Fork the oss process into a new user process
    pid_t userpid = fork();

    if (userpid == 0) {
        const string arg0 = "./user";
        const string arg1 = to_string(lifeSeconds);
        const string arg2 = to_string(lifeNanoseconds);

        execlp(arg0.c_str(), arg0.c_str(), arg1.c_str(), arg2.c_str(), (char*)0);
    }
    else if (userpid > 0) {
        //Attempt to get the parent to yield the cpu
        sched_yield();
    }
    else {
        cout << stderr << "\tExec failed, terminating..." << endl;
        signal(SIGTERM, handler);
    }

    //Each newly launched process gets put into the q0
    if (logLines < 10000) {
        fprintf(outputFile, "OSS: Generating process with PID %d and putting it in q0 at time %d:%d\n", userpid,
                seconds,
                nanoseconds);
        fprintf(outputFile, "OSS: OSS spent %dns launching a new process\n", CLOCKINCREMENT);
        logLines++;
    }
    q0.push_back(userpid);
    printQueues();

    fillTable(userpid, seconds, nanoseconds);
}


/*
 *  Function to kill all user processes in the process table and free up shared memory
 */
void handler(int sig) {
    printf("\n\n*** Process Termination ***\n");

    //Send kill signal to all users in the process table
    for (auto& i : processTable)
        if (i.occupied)
            kill(i.pid, sig);

    //Free up the shared memory
    shmdt(CLOCK);
    CLOCK = nullptr;
    shmctl(shm_id, IPC_RMID, nullptr);

    //Get rid of message queue
    if (msgctl(msqid, IPC_RMID, nullptr) == -1)
        printf("msgctl to get rid of queue in parent failed\n");

    //Close the log file
    fclose(outputFile);

    exit(1);
}


/*
 *  Function to print the queue and the blocked list
 */
void printQueues() {
    if (logLines < 10000) {
        fprintf(outputFile, "\nOSS: q0[");
        for (int i : q0) {
            fprintf(outputFile, "%d,", i);
        }

        fprintf(outputFile, "]\tblocked[");
        for (int i = 0; i < 20; i++) {
            if (blocked[i] != 0)
                fprintf(outputFile, "%d,", blocked[i]);
        }

        fprintf(outputFile, "]\n");
        logLines++;
    }
}


/*
 *  Function to update process table for a blocked process
 */
void blockProcess(int id, int s, int n, int r) {
    int index = 0;

    //Find the index of the PID entry in the process table
    while (processTable[index].pid != id)
        index++;

    processTable[index].blocked = true;
    processTable[index].eventWaitSec = s;
    processTable[index].eventWaitNano = n;
    processTable[index].requestedResource = r;

    //Put blocked process into the blocked "queue"
    blocked[index] = id;

    printQueues();
    fprintf(outputFile, "\n");
}


/*
 *  Function to go through process table and and unblock processes that need to be unblocked
 *  1 ==> unblock | 0 ==> remain blocked
 */
int unblockProcess() {
    int flag = 0;

    fprintf(outputFile, "OSS: Attempting to unblock processes\n");

    //Check if any blocked process can be unblocked by seeing if the requested resource is available
    for (auto & i : processTable) {
        if (i.occupied && i.blocked) {
            if (RESOURCES[i.requestedResource - 1] != 0) {
                flag = 1;
                i.eventWaitSec = 0;
                i.eventWaitNano = 0;
                i.blocked = false;
                i.resourcesAllocated[i.requestedResource - 1]++;
                i.requestedResource = 0;

                //remove blocked process from the blocked "queue" and add to q0
                int index = 0;
                while (processTable[index].pid != i.pid)
                    index++;
                blocked[index] = 0;
                q0.push_back(i.pid);
            }
        }
    }


    return flag;
}


/*
 * Function to print the available resources and the allocated resources
 */
void printResources() {
    int len = 0;                    //Used along with the buffer
    static char buffer[4600];       //The buffer used to write into

    //Print the resources available to user processes
    fprintf(outputFile, "\n---Total resources available---\n\t\t");
    for (int i = 1; i <= 5; i++)
        fprintf(outputFile, " R%d ", i);

    fprintf(outputFile, "\n\t\t");

    for (auto& i : RESOURCES)
        fprintf(outputFile, "  %d\t", i);

    fprintf(outputFile, "\n");

    //Print the resources each of the user processes hold
    fprintf(outputFile, "\n---Total resources allocated---\n\t\t");
    for (int i = 1; i <= 5; i++)
        len += snprintf(buffer + len, sizeof(buffer) - len," R%d\t", i);
    len += snprintf(buffer + len, sizeof(buffer) - len, "\n");
    logLines++;

    for (int i = 0; i < 20; i++) {
        if (processTable[i].occupied) {
            len += snprintf(buffer + len, sizeof(buffer) - len, "%4d  ", processTable[i].pid);
            for (int j = 0; j < 5; j++) {
                len += snprintf(buffer + len, sizeof(buffer) - len,"   %d", processTable[i].resourcesAllocated[j]);
            }
            len += snprintf(buffer + len, sizeof(buffer) - len, "\n");
        }
        logLines++;
    }

    len += snprintf(buffer + len, sizeof(buffer) - len, "\n");
    if (logLines < 10000)
        fprintf(outputFile, "%s", buffer);
}


/*
 * Function to run the deadlock detection algorithm
 */
void deadlockDetectionAlgorithm(int r[], PCB p[]) {
    printf("Running the deadlock detection algorithm\n");


    for (int k = 0; k < 20; k++) {
        //First assume non-blocked processes finish and release all their resources
        for (auto & i : processTable) {
            if (!i.blocked) {
                for (int j = 0; j < 5; j++) {
                    r[j] += i.resourcesAllocated[j];
                }
            }
        }

        //Second see if any blocked process can be un-blocked now
        for (int i = 0; i < 20; i++) {
            if (p[i].blocked) {
                if (r[p[i].requestedResource - 1] != 0) {
                    r[p[i].requestedResource - 1]--;
                    p[i].blocked = false;
                }
            }
        }

        //Third check if any processes remain blocked
        if (p[k].blocked) {
            handleDeadlock(p[k].pid);
        }
    }
}


/*
 * Function to handle a deadlock
 */
void handleDeadlock(int id) {
    //Tell process to terminate
    sndbuf.mtype = id;
    sndbuf.intData = -1;

    fprintf(outputFile,"OSS has detected a deadlock... Telling %d to terminate\n", id);

    if (msgsnd(msqid, &sndbuf, sizeof(msgbuffer) - sizeof(long), 0) == -1) {
        printf("OSS failed to send message to user %d!\n", id);
        signal(SIGTERM, handler);
    }

    //remove blocked process from the blocked "queue"
    int index = 0;
    while (processTable[index].pid != id)
        index++;
    blocked[index] = 0;

    deleteEntry(id);

    printQueues();
    printResources();
}