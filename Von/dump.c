#include "define.h"
#include "common.h"

void printEvents(VChunkTracker tracker) {
    for (int i = 0; i < 3; i++)
    {
        printf("%d\n", tracker.chunk[i].encoding.eventType);
    }
}