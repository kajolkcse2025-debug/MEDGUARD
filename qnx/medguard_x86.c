
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <sys/select.h>
#include <time.h>

typedef struct {
    int sequence;
    int authorized;
    int value;
    int minimum;
    int maximum;
    int shutdown;
    char name[48];
} DeviceCommand;

void audit_log(FILE *log, DeviceCommand cmd, const char *result) {
    if (log == NULL) return;

    fprintf(log,
        "Sequence=%d | Command=%s | Value=%d | Result=%s\n",
        cmd.sequence, cmd.name, cmd.value, result);
    fflush(log);
}

int read_full(int fd, void *buffer, size_t size) {
    size_t received = 0;
    char *p = (char *)buffer;

    while (received < size) {
        ssize_t n = read(fd, p + received, size - received);

        if (n == 0) return received == 0 ? 0 : -1;
        if (n < 0) return -1;

        received += (size_t)n;
    }
    return 1;
}

int write_full(int fd, const void *buffer, size_t size) {
    size_t sent = 0;
    const char *p = (const char *)buffer;

    while (sent < size) {
        ssize_t n = write(fd, p + sent, size - sent);
        if (n <= 0) return -1;
        sent += (size_t)n;
    }
    return 0;
}

/* Independent simulated medical-device process */
void device_process(int read_fd) {
    DeviceCommand cmd;
    int heartbeat = 0;
    int running = 1;

    printf("\n[DEVICE PROCESS] PID: %d\n", getpid());
    printf("[DEVICE] Independent control loop ACTIVE.\n");
    fflush(stdout);

    while (running) {
        fd_set readfds;
        struct timeval timeout;

        FD_ZERO(&readfds);
        FD_SET(read_fd, &readfds);

        /* Check for commands, with a 100 ms timeout */
        timeout.tv_sec = 0;
        timeout.tv_usec = 100000;

        int ready = select(read_fd + 1, &readfds, NULL, NULL, &timeout);

        if (ready < 0) {
            perror("[DEVICE] select");
            break;
        }

        if (ready == 0) {
            heartbeat++;
            printf("[DEVICE HEARTBEAT] Control loop active. Count: %d\n",
                   heartbeat);
            fflush(stdout);
            continue;
        }

        int result = read_full(read_fd, &cmd, sizeof(cmd));

        if (result <= 0) {
            printf("[DEVICE] Gateway disconnected unexpectedly.\n");
            break;
        }

        if (cmd.shutdown) {
            printf("\n[DEVICE] Authorized shutdown instruction received.\n");
            running = 0;
            continue;
        }

        printf("[DEVICE] Executing approved command: %s\n", cmd.name);
        printf("[DEVICE] Applied value: %d\n", cmd.value);
        printf("[DEVICE] Control loop remains operational.\n");
        fflush(stdout);
    }

    printf("[DEVICE] Total heartbeat cycles: %d\n", heartbeat);
    printf("[DEVICE] Process stopped safely.\n");

    close(read_fd);
}

/* Security validation and forwarding */
int process_command(
    DeviceCommand cmd,
    int write_fd,
    FILE *log,
    int *last_sequence,
    int show_output
) {
    const char *result;

    if (!cmd.authorized) {
        result = "BLOCKED_UNAUTHORIZED";
    }
    else if (cmd.value < cmd.minimum ||
             cmd.value > cmd.maximum) {
        result = "BLOCKED_OUT_OF_RANGE";
    }
    else if (cmd.sequence <= *last_sequence) {
        result = "BLOCKED_REPLAY";
    }
    else {
        if (write_full(write_fd, &cmd, sizeof(cmd)) != 0) {
            audit_log(log, cmd, "FORWARD_FAILED");
            return -1;
        }

        *last_sequence = cmd.sequence;
        result = "APPROVED";

        if (show_output)
            printf("[APPROVED] Command forwarded to device.\n");
    }

    audit_log(log, cmd, result);

    if (show_output && strcmp(result, "APPROVED") != 0)
        printf("[BLOCKED] %s\n", result);

    return strcmp(result, "APPROVED") == 0 ? 1 : 0;
}

/* Security gateway process */
void security_gateway(int write_fd) {
    int last_sequence = 0;
    int approved = 0;
    int blocked = 0;
    int total = 0;

    FILE *log = fopen("/tmp/medguard_audit.log", "a");

    if (log == NULL)
        perror("[AUDIT] Cannot open log");
    else {
        fprintf(log, "\n--- MEDGUARD SESSION STARTED ---\n");
        fflush(log);
    }

    DeviceCommand commands[] = {
        {1, 1, 50, 0, 100, 0, "Normal authorized command"},
        {2, 0, 70, 0, 100, 0, "Unauthorized command"},
        {3, 1, 150, 0, 100, 0, "Out-of-range command"},
        {1, 1, 60, 0, 100, 0, "Replayed command"},
        {4, 1, 65, 0, 100, 0, "Second valid command"}
    };

    int count = sizeof(commands) / sizeof(commands[0]);

    printf("\n[SECURITY GATEWAY] PID: %d\n", getpid());
    printf("[SECURITY] Enforcement ACTIVE.\n");
    printf("[AUDIT] Logging ACTIVE.\n");

    printf("\n========== NORMAL SECURITY TESTS ==========\n");

    for (int i = 0; i < count; i++) {
        printf("\n[SECURITY] Inspecting: %s\n", commands[i].name);

        int result = process_command(
            commands[i], write_fd, log, &last_sequence, 1
        );

        if (result < 0) goto shutdown;

        if (result == 1) approved++;
        else blocked++;

        total++;
    }

    printf("\n========== ATTACK SIMULATION ==========\n");
    printf("[ATTACK] Starting 1000 unauthorized requests.\n");
    printf("[DEVICE] Control loop will continue during attack.\n\n");

    clock_t start = clock();

    for (int i = 0; i < 1000; i++) {
        DeviceCommand attack = {0};

        attack.sequence = 100 + i;
        attack.authorized = 0;
        attack.value = 50;
        attack.minimum = 0;
        attack.maximum = 100;

        snprintf(attack.name, sizeof(attack.name),
                 "Flood request %d", i + 1);

        int result = process_command(
            attack, write_fd, log, &last_sequence, 0
        );

        if (result < 0) goto shutdown;

        if (result == 1) approved++;
        else blocked++;

        total++;

        /* Controlled delay to make concurrent operation observable */
        if ((i % 10) == 0) {
            struct timespec delay = {0, 10000000};
            nanosleep(&delay, NULL);
        }
    }

    clock_t end = clock();

    printf("\n[ATTACK] 1000 unauthorized requests processed.\n");
    printf("[ATTACK] All unauthorized requests rejected.\n");

    if (start != (clock_t)-1 && end != (clock_t)-1) {
        double elapsed =
            ((double)(end - start) * 1000.0) / CLOCKS_PER_SEC;

        printf("[METRIC] Gateway CPU time: %.3f ms\n", elapsed);
    }

    printf("\n========== SECURITY SUMMARY ==========\n");
    printf("[METRIC] Total commands: %d\n", total);
    printf("[METRIC] Approved: %d\n", approved);
    printf("[METRIC] Blocked: %d\n", blocked);

    if (total > 0) {
        printf("[METRIC] Blocked percentage: %.2f%%\n",
               (double)blocked * 100.0 / total);
    }

    if (log != NULL) {
        fprintf(log,
            "SUMMARY | Total=%d | Approved=%d | Blocked=%d\n",
            total, approved, blocked);
        fflush(log);
    }

shutdown:
    printf("\n[SECURITY] Sending authorized shutdown instruction.\n");

    DeviceCommand stop = {0};
    stop.shutdown = 1;
    strcpy(stop.name, "Authorized shutdown");

    if (write_full(write_fd, &stop, sizeof(stop)) != 0)
        printf("[ERROR] Shutdown instruction could not be sent.\n");

    if (log != NULL) {
        fprintf(log, "--- MEDGUARD SESSION ENDED ---\n");
        fclose(log);
    }

    close(write_fd);
}

int main(void) {
    int channel[2];

    printf("\n========================================\n");
    printf("       MEDGUARD SECURITY RUNTIME\n");
    printf("========================================\n");

    printf("[SYSTEM] QNX resilience demonstration.\n");

    if (pipe(channel) == -1) {
        perror("pipe");
        return EXIT_FAILURE;
    }

    pid_t child = fork();

    if (child < 0) {
        perror("fork");
        close(channel[0]);
        close(channel[1]);
        return EXIT_FAILURE;
    }

    if (child == 0) {
        close(channel[1]);
        device_process(channel[0]);
        return EXIT_SUCCESS;
    }

    close(channel[0]);

    printf("[SYSTEM] Gateway PID: %d\n", getpid());
    printf("[SYSTEM] Device PID: %d\n", child);
    printf("[SYSTEM] Independent processes established.\n");

    security_gateway(channel[1]);

    int status;
    waitpid(child, &status, 0);

    printf("\n========================================\n");
    printf("       MEDGUARD DEMO COMPLETE\n");
    printf("========================================\n");

    printf("[RESULT] Security validation completed.\n");
    printf("[RESULT] Attack simulation completed.\n");
    printf("[RESULT] Device heartbeat monitoring demonstrated.\n");
    printf("[RESULT] Authorized shutdown completed.\n");
    printf("[RESULT] Audit log: /tmp/medguard_audit.log\n");

    return EXIT_SUCCESS;
}
