#include "define.h"
#include "common.h"

// TODO: Remove global and create allocator for events.
VParser parser;
VEvent header;
VEvent events[1024] = {0};
VEvent chunks[17];

void initParser(const char* path) {
    parser.start = fileBuffer(path);
    parser.current = parser.start;
    parser.type = byteType();
    parser.tracker.offset = 0;
    parser.tracker.chunk = chunks;
}

/*
 * Suspiciously similar functions to Robert Nystrom's scanner 
 * in crafting interpreters.
 */

// Check for out-of-bounds pointer.
static bool isEnd() {
    return (parser.offset) > parser.size;
}

static u8 advance(void) {
    parser.current++;
    parser.offset++;
    return parser.current[-1];
}

static void nextEvent(u32 len) {
    for (int i = 0; i < len; i++)
    {
        advance();
    }
}

// Sets start pointer to current pointer.
static void set() {
    parser.start = parser.current;
}

static u8 check(void) {
    return *parser.current;
}

static u32 parseBE32(const u8* data) {
    return (data[0] << 24) | (data[1] << 16) | (data[2] << 8) | data[3];
}

static u16 parseBE16(const u8* data) {
    return (data[0] << 8) | data[1];
}

// Checks if top bit is set.
static bool isTopBitSet(const u8 data) {
    return (data & 0x80) == 0x80; // *Bitwise magic*
}

EventType byteType() {
    if (memcmp(parser.current, "MThd", 4) == 0) 
    {
        parser.current += 4; 
        return BYTE_HEADER;
    } else if (memcmp(parser.current, "MTrk", 4) == 0) 
    {
        parser.current += 4; 
        return BYTE_TRACK;
    }

    u8 byte = advance();
    if (byte == 0xFF) byte = advance();
    else if (byte != 0xF0 && byte != 0xF7) byte &= 0xF0;

    switch (byte) {
        // MIDI Events.
        case 0x80:
            return BYTE_NOFF;
        case 0x90:
            return BYTE_NON;
        case 0xA0:
            return BYTE_AFTERTOUCH;
        case 0xB0:
            return BYTE_CC;
        case 0xC0:
            return BYTE_PROG_CHANGE;
        case 0xD0:
            return BYTE_CH_PRESSURE;
        case 0xE0:
            return BYTE_PITCH_WHEEL;
        
        // Meta Events.
        case 0x00:
            return BYTE_SEQ_NUM;
        case 0x01:
        case 0x02:
        case 0x03:
        case 0x04:
        case 0x05:
        case 0x06:
        case 0x07:
            return BYTE_TEXT;
        case 0xF0:
        case 0xF7:
            return BYTE_SYSEX;
        case 0x20:
            return BYTE_CH_PREFIX;
        case 0x51:
            return BYTE_SET_TEMPO;
        case 0x54:
            return BYTE_OFFSET;
        case 0x58:
            return BYTE_TIME_SIG;
        case 0x59: 
            return BYTE_KEY_SIG;
        case 0x2F:
            return BYTE_EOT;
        default:
            return BYTE_UNKNOWN;
    }
}

static u32 midiLookup(EventType type) {
    u32 lengths[] = {
        [BYTE_NON] = 3,
        [BYTE_NOFF] = 3,
        [BYTE_AFTERTOUCH] = 3,
        [BYTE_CC] = 3,
        [BYTE_PROG_CHANGE] = 2,
        [BYTE_CH_PRESSURE] = 2,
        [BYTE_PITCH_WHEEL] = 3,
    };

    return lengths[type];
}

/*
 * This type of function has been done so many times in the past
 * that it almost felt like a sin to change it, but I did make 
 * some adjustments to make the actual functionality clearer.
 */
static u32 readVarLen() {
    u32 value = 0;
    u8 c;

    if (isEnd())
    {
        fprintf(stderr, "File is incomplete or malformed.");
        exit(64);
    }

    do
    {
        c = advance(); // Move the pointer before assigning.
        value = (value << 7) | (c & 0x7F);
    } while (isTopBitSet(c) && !isEnd()); // Check the escape status.

    set();
    return value;
}

VEvent eventSetter() {
    u32 deltaTime;
    u32 length;
    EventType type;

    deltaTime = readVarLen();
    type = byteType();

    if (type < BYTE_SEQ_NUM)
    {
        length = midiLookup(type);
        assert(length == 3 || length == 2);
    } else
    {
        length = readVarLen();
        if (type == BYTE_EOT) return (VEvent){{deltaTime, type, length}, NULL};
        // Move past event data.
        nextEvent(length);
    }

    return (VEvent){(VEncoding){deltaTime, type, length}, parser.start};
}

VChunkTracker chunkSetter() {
    VChunkTracker tracker = {0};
    tracker.chunk = events;
    for (int i = 0; i < 3; i++)
    {
        tracker.chunk[i] = eventSetter();
    }

    return tracker;
}

u8* fileBuffer(const char* path) {
    FILE* mfile = fopen(path, "rb");
    if (!mfile)
    {
        fprintf(stderr, "Unable to open file or the file path does not exist.");
        exit(74);
    }

    fseek(mfile, 0l, SEEK_END);
    long fsize = ftell(mfile);
    rewind(mfile);

    u8* buffer = (u8 *)malloc(fsize);
    if (!buffer)
    {
        fprintf(stderr, "Memory allocation failed.");
        exit(74);
    }

    parser.size = fread(buffer, 1, fsize, mfile);
    if (parser.size < fsize)
    {
        fprintf(stderr, "File read was unsuccessful.");
        exit(74);
    }

    fclose(mfile);
    return buffer;
}

int main(int argc, const char* argv[]) {
    if (argc != 2)
    {
        fprintf(stderr, "Usage: [Vonnegut] path");
        return 1;
    }

    u8 bytes[] = {0x00, 0xFF, 0x58, 0x04, 0x04, 0x02, 0x30, 0x08, 0x00, 0xFF, 0x59, 0x02, 0x00, 0x00, 0x00, 0xFF, 0x2F, 0x00};
    parser.start = bytes;
    parser.current = parser.start;
    parser.size = 18;
    parser.offset = 0;

    VChunkTracker tracker = chunkSetter();
    printEvents(tracker);

    parser.start = NULL;
    return 0;
}