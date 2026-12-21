#include "mo2/physics/vehicle_cloth.hpp"

#include <cassert>
#include <cmath>
#include <limits>
#include <string>

namespace {
bool near(float a,float b,float e=1.0e-3F){return std::fabs(a-b)<=e;}
}

int main(){
    using namespace mo2;
    VehicleSettings vs;
    std::string error;
    assert(is_valid_vehicle_settings(vs,&error));
    VehicleState vehicle;
    VehicleInput input; input.throttle=1; input.steering=0.5F;
    assert(update_vehicle(vehicle,vs,input,1.0F/60.0F));
    assert(vehicle.forward_speed>0&&vehicle.position.z>0);
    const auto old=vehicle.position;
    input.brake=1; input.throttle=0;
    assert(update_vehicle(vehicle,vs,input,1.0F/60.0F));
    assert(vehicle.forward_speed<vs.maximum_speed);
    assert(!(vehicle.position==old));
    input.steering=2;
    assert(!update_vehicle(vehicle,vs,input,1.0F/60.0F));
    assert(!update_vehicle(vehicle,vs,VehicleInput{},0.5F));

    ClothSettings cs; cs.columns=4; cs.rows=3; cs.solver_iterations=8;
    ClothSimulation cloth;
    assert(cloth.initialize(cs,{0,2,0},&error));
    assert(cloth.particle_count()==12&&cloth.constraint_count()>0);
    assert(cloth.pin(0,0));
    const auto* pinned=cloth.particle(0,0);
    const Vec3 pin_position=pinned->position;
    assert(cloth.update(1.0F/60.0F));
    assert(cloth.particle(0,0)->position==pin_position);
    assert(cloth.particle(2,2)->position.y<2.0F-2.0F*cs.spacing);
    assert(!cloth.update(0.1F));
    assert(cloth.set_particle_position(1,1,{3,3,3}));
    cloth.reset();
    assert((cloth.particle(1,1)->position==Vec3{1.0F,1.0F,0.0F}));
    ClothSettings invalid=cs; invalid.columns=1;
    assert(!cloth.initialize(invalid,{},&error));
    return 0;
}
