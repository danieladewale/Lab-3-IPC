#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <sys/wait.h>
#include <time.h>

int main()
{
    int shmid_account, shmid_turn;
    int *BankAccount, *Turn;
    pid_t pid;
    
    // Create shared memory for BankAccount
    shmid_account = shmget(IPC_PRIVATE, sizeof(int), IPC_CREAT | 0666);
    if (shmid_account < 0)
    {
        perror("shmget failed for BankAccount");
        exit(1);
    }
    
    // Create shared memory for Turn
    shmid_turn = shmget(IPC_PRIVATE, sizeof(int), IPC_CREAT | 0666);
    if (shmid_turn < 0)
    {
        perror("shmget failed for Turn");
        exit(1);
    }
    
    // Attach shared memory segments
    BankAccount = (int *)shmat(shmid_account, NULL, 0);
    if (BankAccount == (int *)-1)
    {
        perror("shmat failed for BankAccount");
        exit(1);
    }
    
    Turn = (int *)shmat(shmid_turn, NULL, 0);
    if (Turn == (int *)-1)
    {
        perror("shmat failed for Turn");
        exit(1);
    }
    
    // Initialize shared variables
    *BankAccount = 0;
    *Turn = 0;
    
    // Fork to create child process
    pid = fork();
    
    if (pid < 0)
    {
        perror("fork failed");
        exit(1);
    }
    else if (pid > 0)
    {
        // PARENT PROCESS (Dear Old Dad)
        int i, account, balance;
        srand(time(NULL) ^ getpid());
        
        for (i = 0; i < 25; i++)
        {
            // Sleep random time between 0-5 seconds
            sleep(rand() % 6);
            
            // Copy BankAccount to local variable
            account = *BankAccount;
            
            // Wait for turn (strict alternation)
            while (*Turn != 0)
            {
                // Busy wait (no-op)
            }
            
            // Check if student needs money
            if (account <= 100)
            {
                // Try to deposit money
                balance = rand() % 101;  // Random amount 0-100
                
                if (balance % 2 == 0)  // Even number - deposit
                {
                    account += balance;
                    printf("Dear old Dad: Deposits $%d / Balance = $%d\n", balance, account);
                }
                else  // Odd number - no money
                {
                    printf("Dear old Dad: Doesn't have any money to give\n");
                }
            }
            else
            {
                printf("Dear old Dad: Thinks Student has enough Cash ($%d)\n", account);
            }
            
            // Copy local account back to shared BankAccount
            *BankAccount = account;
            
            // Set turn to child
            *Turn = 1;
        }
        
        // Wait for child to finish
        wait(NULL);
        
        // Detach and remove shared memory
        shmdt(BankAccount);
        shmdt(Turn);
        shmctl(shmid_account, IPC_RMID, NULL);
        shmctl(shmid_turn, IPC_RMID, NULL);
    }
    else
    {
        // CHILD PROCESS (Poor Student)
        int i, balance, account;
        srand(time(NULL) ^ getpid());
        
        for (i = 0; i < 25; i++)
        {
            // Sleep random time between 0-5 seconds
            sleep(rand() % 6);
            
            // Copy BankAccount to local variable
            account = *BankAccount;
            
            // Wait for turn (strict alternation)
            while (*Turn != 1)
            {
                // Busy wait (no-op)
            }
            
            // Generate random balance needed (0-50)
            balance = rand() % 51;
            printf("Poor Student needs $%d\n", balance);
            
            // Check if sufficient funds
            if (balance <= account)
            {
                account -= balance;
                printf("Poor Student: Withdraws $%d / Balance = $%d\n", balance, account);
            }
            else
            {
                printf("Poor Student: Not Enough Cash ($%d)\n", account);
            }
            
            // Copy local account back to shared BankAccount
            *BankAccount = account;
            
            // Set turn to parent
            *Turn = 0;
        }
        
        // Detach shared memory
        shmdt(BankAccount);
        shmdt(Turn);
        
        exit(0);
    }
    
    return 0;
}