#define _GNU_SOURCE


#include  <stdio.h>
#include  <stdlib.h>
#include  <sys/types.h>
#include  <sys/ipc.h>
#include  <sys/shm.h>
#include <unistd.h>
#include <sys/wait.h>
#include <semaphore.h>
#include <sys/mman.h>   // For mmap
#include <fcntl.h>     // For O_CREAT (semaphores)
#include <time.h>      // For random numbers
void dear_old_dad(int *BankAccount, sem_t *bankSem);
void lovable_mom(int *BankAccount, sem_t *bankSem);
void poor_student(int id, int *BankAccount, sem_t *bankSem);
void random_sleep(int max_seconds);






int  main(int  argc, char *argv[])
{
     int ShmID;
     int *BankAccount;
     pid_t pid;


     if (argc != 3 && argc != 4) {
    printf("Usage: %s #Dad #Students OR %s #Dad #Mom #Students\n", argv[0], argv[0]);
    fflush(stdout);
    exit(1);
}

     ShmID = shmget(IPC_PRIVATE, sizeof(int), IPC_CREAT | 0666);
     if (ShmID < 0) { perror("shmget"); exit(1); }
     
     BankAccount = (int *) shmat(ShmID, NULL, 0);
     if (BankAccount == (void *) -1) { perror("shmat"); exit(1); }
     
     *BankAccount = 0; // start balance at $0


     sem_t *bankSem;
     bankSem = mmap(NULL, sizeof(sem_t), PROT_READ | PROT_WRITE,
               MAP_SHARED | MAP_ANONYMOUS, -1, 0);
    
      if (bankSem == MAP_FAILED) { perror("mmap"); exit(1); }

      sem_init(bankSem, 1, 1);  // shared, initial value 1

     int numDad = 1, numMom = 0, numStudents = 1;
if (argc == 3) { // Dad + students
    numDad = atoi(argv[1]);
    numStudents = atoi(argv[2]);
} else if (argc == 4) { // Dad + Mom + students
    numDad = atoi(argv[1]);
    numMom = atoi(argv[2]);
    numStudents = atoi(argv[3]);
}

srand(time(NULL));
// Fork Dads
for (int i = 0; i < numDad; i++) {
    pid = fork();
    if (pid == 0) { dear_old_dad(BankAccount, bankSem); exit(0); }
}

// Fork Moms
for (int i = 0; i < numMom; i++) {
    pid = fork();
    if (pid == 0) { lovable_mom(BankAccount, bankSem); exit(0); }
}

// Fork Students
for (int i = 0; i < numStudents; i++) {
    pid = fork();
    if (pid == 0) { poor_student(i+1, BankAccount, bankSem); exit(0); }
}

// Parent waits
while(1) wait(NULL);


     
}


void random_sleep(int max_seconds) {
    int t = rand() % (max_seconds + 1);
    sleep(t);
}

void dear_old_dad(int *BankAccount, sem_t *bankSem) {
    int localBalance = 0;
    while(1) {
        random_sleep(5);
        printf("Dear Old Dad: Attempting to Check Balance\n");
        fflush(stdout);
        int r = rand() % 2;
        sem_wait(bankSem);
        localBalance = *BankAccount;
        if (r == 0) {  // attempt deposit
            if (localBalance < 100) {
                int amount = rand() % 100 + 1;
                localBalance += amount;
                *BankAccount = localBalance;
                printf("Dear Old Dad: Deposits $%d / Balance = $%d\n", amount, localBalance);
                fflush(stdout);
            } else {
                printf("Dear Old Dad: Thinks Student has enough Cash ($%d)\n", localBalance);
                fflush(stdout);
            }
        } else {
            printf("Dear Old Dad: Last Checking Balance = $%d\n", localBalance);
            fflush(stdout);
        }
        sem_post(bankSem);
    }
}

void lovable_mom(int *BankAccount, sem_t *bankSem) {
    int localBalance = 0;
    while(1) {
        random_sleep(10);
        printf("Lovable Mom: Attempting to Check Balance\n");
        fflush(stdout);
        sem_wait(bankSem);
        localBalance = *BankAccount;
        if (localBalance <= 100) {
            int amount = rand() % 125 + 1;
            localBalance += amount;
            *BankAccount = localBalance;
            printf("Lovable Mom: Deposits $%d / Balance = $%d\n", amount, localBalance);
            fflush(stdout);
        } else {
            printf("Lovable Mom: Balance is sufficient ($%d)\n", localBalance);
            fflush(stdout);
        }
        sem_post(bankSem);
    }
}

void poor_student(int id, int *BankAccount, sem_t *bankSem) {
    int localBalance = 0;
    while(1) {
        random_sleep(5);
        printf("Poor Student %d: Attempting to Check Balance\n", id);
        fflush(stdout);
        int r = rand() % 2;
        sem_wait(bankSem);
        localBalance = *BankAccount;
        if (r == 0) {  // attempt withdraw
            int need = rand() % 50 + 1;
            printf("Poor Student %d needs $%d\n", id, need);
            fflush(stdout);
            if (need <= localBalance) {
                localBalance -= need;
                *BankAccount = localBalance;
                printf("Poor Student %d: Withdraws $%d / Balance = $%d\n", id, need, localBalance);
                fflush(stdout);
            } else {
                printf("Poor Student %d: Not Enough Cash ($%d)\n", id, localBalance);
                fflush(stdout);
            }
        } else {
            printf("Poor Student %d: Last Checking Balance = $%d\n", id, localBalance);
            fflush(stdout);
        }
        sem_post(bankSem);
    }
}

