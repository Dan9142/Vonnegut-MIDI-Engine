#pragma once

#include "common.h"

typedef enum {
    SMF_SINGLE_TRACK,
    SMF_MULTI_TRACK,
    SMF_MULTI_PATTERN
} TrackFormat;

typedef enum {
    // Chunk Events.
    BYTE_HEADER,
    BYTE_TRACK,

    // MIDI Events.
    BYTE_NON,
    BYTE_NOFF,
    BYTE_AFTERTOUCH,
    BYTE_CC,
    BYTE_PROG_CHANGE,
    BYTE_CH_PRESSURE,
    BYTE_PITCH_WHEEL,

    // Meta Events.
    BYTE_SEQ_NUM,
    BYTE_TEXT,
    BYTE_SYSEX,
    BYTE_CH_PREFIX,
    BYTE_SET_TEMPO,
    BYTE_OFFSET,
    BYTE_TIME_SIG,
    BYTE_KEY_SIG,
    BYTE_EOT,

    BYTE_UNKNOWN
} EventType;

typedef struct {
    u32 deltaTime;
    EventType eventType;
    u32 length;
} VEncoding;

// At runtime, we'll generate an array of events.
typedef struct {
    VEncoding encoding;
    u8* start;
} VEvent;

// Keeps a reference to each chunk.
typedef struct {
    VEncoding encoding;
    VEvent* chunk;
    size_t offset;
} VChunkTracker;

// Would love to get rid of this later.
typedef struct {
    u32 length;
    u16 format;
    u16 nTracks;
    u16 divisions;
} VHeader;

typedef struct {
    u8* start;
    u8* current;

    size_t offset;
    size_t size;

    EventType type;
    VChunkTracker tracker;
} VParser;