#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "voice.h"
#include "../../core/commands.h"

#ifdef _WIN32
#include <process.h>
#define NEXUS_POPEN  _popen
#define NEXUS_PCLOSE _pclose
#else
#define NEXUS_POPEN  popen
#define NEXUS_PCLOSE pclose
#endif

static int nexus_json_command(const char *line)
{
    const char *field = strstr(line, "\"command\":");
    if (field == NULL) return 0;

    field = strchr(field, ':');
    if (field == NULL) return 0;
    field++;
    while (*field == ' ' || *field == '"') field++;

    if (strncmp(field, "SYSTEM_INFO", 11) == 0) return SYSTEM_INFO;
    if (strncmp(field, "START_AI", 8) == 0) return START_AI;
    if (strncmp(field, "SHUTDOWN", 8) == 0) return SHUTDOWN;
    if (strncmp(field, "VOICE_STOP", 10) == 0) return -1;
    return 0;
}

int nexus_voice_run(NexusVoiceCommandHandler handler, void *context)
{
    char line[1024];
    FILE *pipe = NEXUS_POPEN("python voice\\voice_listener.py", "r");

    if (pipe == NULL) {
        fprintf(stderr, "NEXUS Voice: cannot start Python. Install Python and dependencies.\n");
        return -1;
    }

    printf("NEXUS Voice: listening. Say a command or 'выключи голосовое управление'.\n");

    while (fgets(line, sizeof(line), pipe) != NULL) {
        int command = nexus_json_command(line);

        if (command == -1) {
            printf("NEXUS Voice: listening stopped.\n");
            break;
        }
        if (command > 0 && handler != NULL) {
            handler(command, context);
            if (command == SHUTDOWN) break;
        } else if (strstr(line, "\"command\":\"UNKNOWN\"") != NULL) {
            printf("NEXUS Voice: unknown command. Add its phrase to voice\\commands.db.\n");
        } else if (strstr(line, "\"event\":\"error\"") != NULL) {
            printf("NEXUS Voice: %s\n", line);
        }
    }

    return NEXUS_PCLOSE(pipe);
}
