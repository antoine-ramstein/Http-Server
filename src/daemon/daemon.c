#define _POSIX_C_SOURCE 200809L
#include "daemon.h"

#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

volatile sig_atomic_t server_running = 1;
static int global_server_socket = -1;

static void signal_handler(int signal)
{
    if (signal == SIGINT)
    {
        server_running = 0;
        if (global_server_socket != -1)
        {
            close(global_server_socket);
            global_server_socket = -1;
        }
    }
}

void setup_signal_handler(void)
{
    struct sigaction siga;
    siga.sa_handler = signal_handler;
    sigemptyset(&siga.sa_mask);
    siga.sa_flags = 0;

    sigaction(SIGINT, &siga, NULL);
    siga.sa_handler = SIG_IGN;
    sigaction(SIGPIPE, &siga, NULL);
}

int write_pid_file(const char *pid_file)
{
    if (!pid_file)
        return -1;

    FILE *file = fopen(pid_file, "w");
    if (!file)
        return -1;

    fprintf(file, "%d\n", getpid());
    fclose(file);
    return 0;
}

int read_pid_file(const char *pid_file, pid_t *pid)
{
    if (!pid_file)
        return -1;

    FILE *file = fopen(pid_file, "r");
    if (!file)
        return -1;

    char buffer[16];
    if (!fgets(buffer, 16, file))
    {
        fclose(file);
        return -1;
    }

    fclose(file);

    int res = atoi(buffer);
    if (res <= 0)
        return -1;

    *pid = res;
    return 0;
}

int daemon_start(const char *pid_file)
{
    if (!pid_file)
        return -1;

    pid_t prev;
    if (read_pid_file(pid_file, &prev) == 0)
    {
        if (kill(prev, 0) == 0)
        {
            fprintf(stderr, "Daemon is already running. PID: %d\n", prev);
            return 2;
        }
        remove(pid_file);
    }

    pid_t pid = fork();
    if (pid == -1)
        return -1;

    if (pid > 0)
        return 0;
    else
    {
        close(STDIN_FILENO);
        close(STDOUT_FILENO);
        close(STDERR_FILENO);
        if (write_pid_file(pid_file) == -1)
            _exit(1);
    }
    return 1;
}

int daemon_stop(const char *pid_file)
{
    if (!pid_file)
        return 0;

    pid_t pid;
    if (read_pid_file(pid_file, &pid) == -1)
    {
        return 0;
    }

    if (kill(pid, 0) != 0)
    {
        remove(pid_file);
        return 0;
    }

    kill(pid, SIGINT);
    waitpid(pid, NULL, WNOHANG);

    time_t start = time(NULL);
    while (time(NULL) - start < 3)
    {
        if (kill(pid, 0) != 0)
        {
            remove(pid_file);
            return 0;
        }
    }

    if (kill(pid, 0) == 0)
    {
        kill(pid, SIGKILL);
        start = time(NULL);
        while (time(NULL) - start < 1)
        {
            if (kill(pid, 0) != 0)
                break;
        }
    }

    remove(pid_file);
    return 0;
}

int daemon_restart(const char *pid_file)
{
    daemon_stop(pid_file);
    return daemon_start(pid_file);
}

void change_global_server_socket(int n)
{
    global_server_socket = n;
}
