#include "wf_packet.h"
#include <string.h>

// שולחים קודם את הבית המשמעותי ביותר, גם אם המעבד שומר אותו אחרון בזיכרון.
static void put(uint8_t *b, uint32_t v, unsigned n)
{
    while (n) {
        b[--n] = (uint8_t)v;
        v >>= 8;
    }
}

static uint32_t get(const uint8_t *b, unsigned n)
{
    uint32_t v = 0;
    while (n--) v = (v << 8) | *b++;
    return v;
}

static void put_id(uint8_t *b, const wf_id_t *id)
{
    memcpy(b, id->origin, 6);
    put(b+6, id->boot, 4);
    put(b+10, id->sequence, 4);
}

static wf_id_t get_id(const uint8_t *b)
{
    wf_id_t id = {.boot = get(b+6, 4), .sequence = get(b+10, 4)};
    memcpy(id.origin, b, 6);
    return id;
}

static bool valid_id(const wf_id_t *id)
{
    const uint8_t zero[6] = {0};
    return !(id->origin[0] & 1) && memcmp(id->origin, zero, 6) != 0
           && id->boot && id->sequence;
}

static size_t wire_size(uint8_t type)
{
    switch (type) {
    case WF_TELEMETRY:
    case WF_HEARTBEAT: return WF_HEADER + 5;
    case WF_ACK: return WF_HEADER + 14;
    default: return 0;
    }
}

static bool valid(const wf_packet_t *p)
{
    // בגרסה הראשונה מותר ממסר אחד בלבד.
    if (!valid_id(&p->id) || p->ttl + p->hops != 1) return false;
    switch (p->type) {
    case WF_TELEMETRY:
        if (p->sample.status == WF_ERROR)
            return p->sample.temp10 == 0 && p->sample.rh10 == 0;
        return p->sample.status <= WF_RANGE && p->sample.rh10 <= 1000;
    case WF_HEARTBEAT: return p->heartbeat.health <= WF_HEALTH_FAULT;
    case WF_ACK: return valid_id(&p->ack);
    default: return false;
    }
}

size_t wf_encode(const wf_packet_t *p, uint8_t *b, size_t capacity)
{
    if (!p || !b || !valid(p)) return 0;
    size_t len = wire_size(p->type);
    if (capacity < len) return 0;
    b[0] = 'W'; b[1] = 'F'; b[2] = 1; b[3] = p->type;
    put_id(b+4, &p->id);
    b[18] = p->ttl; b[19] = p->hops;
    uint8_t *body = b + WF_HEADER;
    switch (p->type) {
    case WF_TELEMETRY:
        body[0] = p->sample.status;
        put(body+1, (uint16_t)p->sample.temp10, 2);
        put(body+3, p->sample.rh10, 2);
        break;
    case WF_HEARTBEAT:
        put(body, p->heartbeat.uptime_s, 4);
        body[4] = p->heartbeat.health;
        break;
    case WF_ACK:
        put_id(body, &p->ack);
        break;
    }
    return len;
}

bool wf_decode(const uint8_t *b, size_t len, wf_packet_t *out)
{
    // בודקים אורך לפני הגישה לשדות כדי שחבילה קטועה לא תגרום לקריאה מעבר למערך.
    if (!b || !out || len < WF_HEADER || b[0] != 'W' || b[1] != 'F' ||
        b[2] != 1 || len != wire_size(b[3])) return false;
    wf_packet_t p = {.type=b[3], .id=get_id(b+4), .ttl=b[18], .hops=b[19]};
    const uint8_t *body = b + WF_HEADER;
    switch (p.type) {
    case WF_TELEMETRY: {
        int32_t raw = get(body+1, 2);
        p.sample.status = body[0];
        p.sample.temp10 = raw >= 32768 ? raw - 65536 : raw;
        p.sample.rh10 = get(body+3, 2);
        break;
    }
    case WF_HEARTBEAT:
        p.heartbeat.uptime_s = get(body, 4);
        p.heartbeat.health = body[4];
        break;
    case WF_ACK:
        p.ack = get_id(body);
        break;
    }
    if (!valid(&p)) return false;
    *out = p;
    return true;
}
