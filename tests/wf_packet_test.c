#include "wf_packet.h"
#include <assert.h>
#include <string.h>

#define HEADER(t) 0x57,0x46,1,t,0x10,0xbd,0xa3,0x5b,0x84,0x48,0,0,0,1,0,0,0,42,1,0

// משווים לבתים קבועים מראש כדי לזהות גם טעות משותפת למקודד ולמפענח.
static wf_packet_t check(const uint8_t *data, size_t n)
{
    uint8_t buf[WF_MAX_PACKET+1] = {0};
    wf_packet_t p = {0};
    for (size_t i=0; i<n; ++i) assert(!wf_decode(data,i,&p));
    assert(wf_decode(data,n,&p));
    assert(p.id.boot==1 && p.id.sequence==42 && p.id.origin[5]==0x48);
    assert(wf_encode(&p,buf,n-1)==0);
    assert(wf_encode(&p,buf,n)==n && memcmp(data,buf,n)==0);
    assert(!wf_decode(buf,n+1,&p));
    return p;
}

int main(void)
{
    uint8_t data[] = {HEADER(1),0,1,0x13,2,0x5a};
    const uint8_t high[] = {HEADER(1),1,2,0x12,2,0x5a};
    const uint8_t fault[] = {HEADER(1),2,0,0,0,0};
    const uint8_t beat[] = {HEADER(2),0,0,1,44,1};
    const uint8_t ack[] = {HEADER(3),0x24,1,2,3,4,5,0,0,0,2,0,0,0,7};
    wf_packet_t p = check(data,sizeof data);
    assert(p.type==WF_TELEMETRY && p.sample.temp10==275 && p.sample.rh10==602);
    p = check(high,sizeof high);
    assert(p.sample.status==WF_RANGE && p.sample.temp10==530);
    assert(check(fault,sizeof fault).sample.status==WF_ERROR);
    assert(check(beat,sizeof beat).heartbeat.uptime_s==300);
    assert(check(ack,sizeof ack).ack.sequence==7);
    p = check(data,sizeof data);
    p.hops=1; p.ttl=0; p.sample.temp10=-35; p.sample.status=WF_RANGE;
    assert(wf_encode(&p,data,sizeof data)==sizeof data);
    p = check(data,sizeof data);
    assert(p.sample.temp10==-35 && p.hops==1 && p.ttl==0);
    const uint8_t bad[][2]={{0,0},{2,2},{3,4},{4,1},{13,0},{17,0},
                            {18,1},{19,2},{20,3},{20,2},{23,4}};
    for (size_t i=0; i<sizeof bad/sizeof bad[0]; ++i) {
        unsigned pos=bad[i][0];
        uint8_t saved=data[pos];
        data[pos]=bad[i][1];
        assert(!wf_decode(data,sizeof data,&p));
        assert(p.sample.temp10==-35);
        data[pos]=saved;
    }
    assert(!wf_decode(NULL,25,&p) && !wf_decode(data,sizeof data,NULL));
    assert(!wf_encode(NULL,data,sizeof data));
}
