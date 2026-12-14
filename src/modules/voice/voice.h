#ifndef VOICE_H
#define VOICE_H

typedef void (*NexusVoiceCommandHandler)(int command, void *context);

/* Runs the local Python speech recognizer until the user says a stop phrase. */
int nexus_voice_run(NexusVoiceCommandHandler handler, void *context);

#endif
