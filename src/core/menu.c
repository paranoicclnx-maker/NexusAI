#include <stdio.h>
#include <string.h>
#include "menu.h"
#include "commands.h"
#include "../modules/system/system.h"
#include "../modules/voice/voice.h"
#include "shutdown.h"
#include "../modules/ai/ai.h"
#include "errors.h"

static void nexus_execute_command(int command, void *context)
{
    int *running = (int *)context;

    switch (command) {
        case SYSTEM_INFO:
            nexus_system_info();
            break;
        case START_AI:
            if (nexus_check_ai() == AI_SUCCESS) {
                printf("Ollama is installed!\\n");
            } else {
                printf("Ollama is not installed!\\n");
            }
            break;
        case SHUTDOWN:
            nexus_shutdown();
            printf("Exiting Nexus AI...\\n");
            *running = 0;
            break;
        default:
            printf("Unknown command ID: %d\\n", command);
            break;
    }
}

void nexus_menu(void)
{
    int running = 1;

    while (running == 1) {
        char command[50];

        printf("========================\\n");
        printf("        NEXUS AI        \\n");
        printf("========================\\n\\n");
        printf(" System information (/system)\\n");
        printf(" Start AI (/start)\\n");
        printf(" Voice control (/voice)\\n");
        printf(" Shutdown || Exit (/exit)\\n");
        printf("Select command: ");

        if (fgets(command, sizeof(command), stdin) == NULL) {
            if (feof(stdin)) {
                running = 0;
                nexus_shutdown();
            } else if (ferror(stdin)) {
                nexus_print_error(ERROR_STREAM);
                running = 0;
                nexus_shutdown();
            } else {
                nexus_print_error(ERROR_UNKNOWN);
            }
            continue;
        }

        command[strcspn(command, "\\n")] = '\\0';

        if (strcmp(command, "/system") == 0) {
            nexus_execute_command(SYSTEM_INFO, &running);
        } else if (strcmp(command, "/start") == 0) {
            nexus_execute_command(START_AI, &running);
        } else if (strcmp(command, "/voice") == 0) {
            (void)nexus_voice_run(nexus_execute_command, &running);
        } else if (strcmp(command, "/exit") == 0) {
            nexus_execute_command(SHUTDOWN, &running);
        } else {
            printf("Unknown command\\n");
        }
    }
}
