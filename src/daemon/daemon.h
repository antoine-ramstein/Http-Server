#ifndef DAEMON_H
#define DAEMON_H

#include <sys/types.h>
#include <unistd.h>

void setup_signal_handler(void);
int write_pid_file(const char *pid_file);
int read_pid_file(const char *pid_file, pid_t *pid);
int daemon_start(const char *pid_file);
int daemon_stop(const char *pid_file);
int daemon_restart(const char *pid_file);
void change_global_server_socket(int n);

#endif /* ! DAEMON_H */
