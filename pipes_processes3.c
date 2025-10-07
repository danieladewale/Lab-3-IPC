#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>

/**
 * Executes the command "cat scores | grep <argument> | sort"
 * Takes one command-line argument for the grep pattern
 * Creates three processes:
 *   P1 (Parent): executes cat scores
 *   P2 (Child): executes grep <argument>
 *   P3 (Grandchild): executes sort
 */

int main(int argc, char **argv)
{
    int pipefd1[2];  // Pipe between cat and grep
    int pipefd2[2];  // Pipe between grep and sort
    int pid1, pid2;

    // Check for correct number of arguments
    if (argc != 2)
    {
        fprintf(stderr, "Usage: %s <grep_pattern>\n", argv[0]);
        fprintf(stderr, "Example: %s Lakers\n", argv[0]);
        return 1;
    }

    char *cat_args[] = {"cat", "scores", NULL};
    char *grep_args[] = {"grep", argv[1], NULL};  // Use command-line argument
    char *sort_args[] = {"sort", NULL};

    // Create first pipe (cat -> grep)
    if (pipe(pipefd1) == -1)
    {
        fprintf(stderr, "Pipe 1 Failed\n");
        return 1;
    }

    // Create second pipe (grep -> sort)
    if (pipe(pipefd2) == -1)
    {
        fprintf(stderr, "Pipe 2 Failed\n");
        return 1;
    }

    // Fork first child (P2 - grep process)
    pid1 = fork();

    if (pid1 < 0)
    {
        fprintf(stderr, "Fork 1 Failed\n");
        return 1;
    }

    if (pid1 == 0)
    {
        // CHILD PROCESS (P2) - handles "grep <argument>"
        
        // Fork second child (P3 - sort process)
        pid2 = fork();

        if (pid2 < 0)
        {
            fprintf(stderr, "Fork 2 Failed\n");
            return 1;
        }

        if (pid2 == 0)
        {
            // GRANDCHILD PROCESS (P3) - handles "sort"
            
            // Get input from second pipe (grep's output)
            dup2(pipefd2[0], 0);
            
            // Close all pipe file descriptors
            close(pipefd1[0]);
            close(pipefd1[1]);
            close(pipefd2[0]);
            close(pipefd2[1]);
            
            // Execute sort
            execvp("sort", sort_args);
            
            // If execvp fails
            perror("execvp sort failed");
            exit(1);
        }
        else
        {
            // CHILD PROCESS (P2) continues - handles "grep"
            
            // Get input from first pipe (cat's output)
            dup2(pipefd1[0], 0);
            
            // Send output to second pipe (to sort)
            dup2(pipefd2[1], 1);
            
            // Close all pipe file descriptors
            close(pipefd1[0]);
            close(pipefd1[1]);
            close(pipefd2[0]);
            close(pipefd2[1]);
            
            // Execute grep with the command-line argument
            execvp("grep", grep_args);
            
            // If execvp fails
            perror("execvp grep failed");
            exit(1);
        }
    }
    else
    {
        // PARENT PROCESS (P1) - handles "cat scores"
        
        // Send output to first pipe (to grep)
        dup2(pipefd1[1], 1);
        
        // Close all pipe file descriptors
        close(pipefd1[0]);
        close(pipefd1[1]);
        close(pipefd2[0]);
        close(pipefd2[1]);
        
        // Execute cat
        execvp("cat", cat_args);
        
        // If execvp fails
        perror("execvp cat failed");
        exit(1);
    }

    return 0;
}