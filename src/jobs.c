#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>
#include <signal.h>
#include "../include/shell.h"

void initialize_jobs(ShellInfo *info) {
    info->job_count = 0;
    info->next_job_id = 1;
    info->foreground_pid = 0;
    info->foreground_cmd[0] = '\0';
    
    for (int i = 0; i < MAX_JOBS; i++) {
        info->jobs[i].running = 0;
        info->jobs[i].stopped = 0;
        info->jobs[i].pid = 0;
        info->jobs[i].job_id = 0;
        info->jobs[i].command[0] = '\0';
    }
}

int add_job(ShellInfo *info, pid_t pid, const char *command) {
    if (info->job_count >= MAX_JOBS) {
        printf("Maximum number of background jobs reached\n");
        return -1;
    }
    
    // Find an empty slot
    int index = -1;
    for (int i = 0; i < MAX_JOBS; i++) {
        if (!info->jobs[i].running) {
            index = i;
            break;
        }
    }
    
    if (index == -1) return -1;
    
    // Add the job
    info->jobs[index].job_id = info->next_job_id++;
    info->jobs[index].pid = pid;
    info->jobs[index].running = 1;
    info->jobs[index].stopped = 0;
    strncpy(info->jobs[index].command, command, MAX_CMD_LENGTH - 1);
    info->jobs[index].command[MAX_CMD_LENGTH - 1] = '\0';
    info->job_count++;
    
    return info->jobs[index].job_id;
}

Job *find_job_by_pid(ShellInfo *info, pid_t pid) {
    for (int i = 0; i < MAX_JOBS; i++) {
        if (info->jobs[i].running && info->jobs[i].pid == pid) {
            return &info->jobs[i];
        }
    }
    return NULL;
}

int remove_job(ShellInfo *info, int job_id) {
    for (int i = 0; i < MAX_JOBS; i++) {
        if (info->jobs[i].running && info->jobs[i].job_id == job_id) {
            info->jobs[i].running = 0;
            info->job_count--;
            return 1;
        }
    }
    return 0;
}

void check_jobs(ShellInfo *info) {
    int status;
    pid_t pid;
    
    // Check for any completed background jobs (non-blocking)
    while ((pid = waitpid(-1, &status, WNOHANG)) > 0) {
        Job *job = find_job_by_pid(info, pid);
        if (job) {
            if (WIFEXITED(status)) {
                printf("\n%s with pid %d exited normally\n", job->command, job->pid);
            } else {
                printf("\n%s with pid %d exited abnormally\n", job->command, job->pid);
            }
            remove_job(info, job->job_id);
        }
    }
}
