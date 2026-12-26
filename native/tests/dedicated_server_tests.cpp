#include "mo2/net/dedicated_server.hpp"
#include <cassert>
#include <cmath>
int main() {
    using namespace mo2::net;
    DedicatedServerSession server({2, 0.5F});
    assert(server.connect(10));
    assert(server.connect(20));
    assert(!server.connect(30));
    ReplicatedEntityState a;
    a.entity=100; a.sequence=1; a.server_time=1.0;
    assert(server.register_entity(10,a));
    ReplicatedEntityState b=a; b.entity=200;
    assert(server.register_entity(20,b));
    assert(!server.register_entity(30,ReplicatedEntityState{}));
    assert(!server.submit_input(20,100,{1,{0.1F,0,0}}));
    assert(!server.submit_input(10,100,{1,{2,0,0}}));
    assert(server.submit_input(10,100,{1,{0.25F,0,0}}));
    assert(!server.submit_input(10,100,{1,{0.1F,0,0}}));
    ReplicatedEntityState state;
    assert(server.get_entity_state(100,state));
    assert(std::fabs(state.transform.position.x-0.25F)<0.0001F);
    assert(state.sequence==2);
    auto snapshots=server.snapshot_for(20);
    assert(snapshots.size()==2 && snapshots[0].entity==100);
    assert(server.disconnect(10));
    assert(!server.get_entity_state(100,state));
    assert(server.client_count()==1 && server.entity_count()==1);
    assert(!server.disconnect(10));
    return 0;
}
