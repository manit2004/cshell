#ifndef JOBS_H
#define JOBS_H

#include "shell_types.h"

// Job management functions
void initialize_jobs(ShellInfo *info);
int add_job(ShellInfo *info, pid_t pid, const char *command);
void check_jobs(ShellInfo *info);
int remove_job(ShellInfo *info, int job_id);
Job *find_job_by_pid(ShellInfo *info, pid_t pid);

#endif
