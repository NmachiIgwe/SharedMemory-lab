#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <unistd.h>
#include <sys/wait.h>
#include <time.h>

#define BANK     0
#define TURN     1

void ChildProcess(int *ShmPTR);
void ParentProcess(int *ShmPTR);

int main()
{
    int ShmID;
    int *ShmPTR;
    pid_t pid;
    int status;

    srand(time(NULL));

    ShmID = shmget(IPC_PRIVATE, 2 * sizeof(int), IPC_CREAT | 0666);
    if (ShmID < 0) {
        printf("*** shmget error ***\n");
        exit(1);
    }

    ShmPTR = (int *)shmat(ShmID, NULL, 0);
    if ((long)ShmPTR == -1) {
        printf("*** shmat error ***\n");
        exit(1);
    }

    // Initialize shared variables
    ShmPTR[BANK] = 0;
    ShmPTR[TURN] = 0;   // Dad goes first

    pid = fork();

    if (pid < 0) {
        printf("*** fork error ***\n");
        exit(1);
    }
    else if (pid == 0) {
        ChildProcess(ShmPTR);
        exit(0);
    }
    else {
        ParentProcess(ShmPTR);
    }

    wait(&status);

    shmdt((void *)ShmPTR);
    shmctl(ShmID, IPC_RMID, NULL);

    exit(0);
}


// -------------------------------------------------------------
// PARENT PROCESS (DAD)
// -------------------------------------------------------------
void ParentProcess(int *ShmPTR)
{
    int i;
    for (i = 0; i < 25; i++)
    {
        sleep(rand() % 6);

        while (ShmPTR[TURN] != 0) ;   // busy wait

        int account = ShmPTR[BANK];

        if (account <= 100)
        {
            int balance = rand() % 101;   // 0–100

            if (balance % 2 == 0)
            {
                account += balance;
                printf("Dear old Dad: Deposits $%d / Balance = $%d\n",
                       balance, account);
            }
            else
            {
                printf("Dear old Dad: Doesn't have any money to give\n");
            }
        }
        else
        {
            printf("Dear old Dad: Thinks Student has enough Cash ($%d)\n",
                   account);
        }

        ShmPTR[BANK] = account;
        ShmPTR[TURN] = 1;
    }
}


// -------------------------------------------------------------
// CHILD PROCESS (STUDENT)
// -------------------------------------------------------------
void ChildProcess(int *ShmPTR)
{
    int i;
    for (i = 0; i < 25; i++)
    {
        sleep(rand() % 6);

        while (ShmPTR[TURN] != 1) ;   // busy wait

        int account = ShmPTR[BANK];
        int balance = rand() % 51;  // 0–50

        printf("Poor Student needs $%d\n", balance);

        if (balance <= account)
        {
            account -= balance;
            printf("Poor Student: Withdraws $%d / Balance = $%d\n",
                   balance, account);
        }
        else
        {
            printf("Poor Student: Not Enough Cash ($%d)\n", account);
        }

        ShmPTR[BANK] = account;
        ShmPTR[TURN] = 0;
    }
}
