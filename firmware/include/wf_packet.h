#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

enum { WF_HEADER = 20, WF_MAX_PACKET = 34 };
enum { WF_TELEMETRY = 1, WF_HEARTBEAT = 2, WF_ACK = 3 };
enum { WF_OK = 0, WF_RANGE = 1, WF_ERROR = 2 };
enum { WF_HEALTH_UNKNOWN = 0, WF_HEALTH_OK = 1, WF_HEALTH_FAULT = 2 };

// מזהה להודעה אחת. בשידור חוזר שומרים את כל שלושת השדות.
typedef struct {
    uint8_t origin[6];
    uint32_t boot, sequence;
} wf_id_t;

// מבנה מקומי בלבד. הקידוד לרדיו נעשה בית אחר בית כדי למנוע תלות בריפוד של המהדר.
typedef struct {
    wf_id_t id;
    uint8_t type, ttl, hops;
    union {
        struct { uint8_t status; int16_t temp10; uint16_t rh10; } sample;
        struct { uint32_t uptime_s; uint8_t health; } heartbeat;
        wf_id_t ack;
    };
} wf_packet_t;

// אפס מציין כשל בקידוד. בפענוח כושל הפלט נשאר ללא שינוי.
size_t wf_encode(const wf_packet_t *p, uint8_t *buf, size_t capacity);
bool wf_decode(const uint8_t *buf, size_t len, wf_packet_t *out);
