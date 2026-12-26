#include "mo2/net/replication.hpp"
#include <cassert>
#include <cmath>
int main() {
    using namespace mo2::net;
    ReplicatedEntityState base;
    base.entity=7;base.sequence=1;base.server_time=1.0;
    ReplicatedEntityState next=base;
    next.sequence=2;next.server_time=2.0;
    next.transform.position={1.234F,2.0F,-3.0F};
    next.transform.rotation={0.25F,1.5F,0.0F};
    next.velocity={3.0F,0.0F,0.0F};
    const auto delta=make_delta(base,next);
    assert((delta.fields&PositionField)!=0);
    assert((delta.fields&RotationField)!=0);
    assert((delta.fields&VelocityField)!=0);
    ReplicatedEntityState decoded;
    assert(apply_delta(base,delta,decoded));
    assert(std::fabs(decoded.transform.position.x-1.234F)<0.001F);
    assert(std::fabs(decoded.transform.rotation.y-1.5F)<0.011F);
    assert(std::fabs(decoded.velocity.x-3.0F)<0.011F);
    assert(!apply_delta(decoded,delta,base));
    SnapshotBuffer buffer(3);
    assert(buffer.push(base));assert(buffer.push(next));
    ReplicatedEntityState later=next;later.sequence=3;later.server_time=3.0;
    later.transform.position={3.0F,4.0F,5.0F};
    assert(buffer.push(later));assert(buffer.size(7)==3);
    ReplicatedEntityState sampled;
    assert(buffer.sample(7,2.5,sampled));
    assert(std::fabs(sampled.transform.position.x-2.117F)<0.01F);
    ClientPrediction prediction({0,0,0});
    assert(prediction.predict({1,{1,0,0}}));
    assert(prediction.predict({2,{1,0,0}}));
    assert(prediction.position().x==2.0F);
    assert(prediction.reconcile({0.5F,0,0},1));
    assert(prediction.position().x==1.5F);
    assert(prediction.pending_input_count()==1);
    assert(!prediction.predict({2,{1,0,0}}));
    return 0;
}
