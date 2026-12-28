#include "mo2/physics/vehicle_cloth.hpp"

#include <algorithm>
#include <cmath>
#include <limits>

namespace mo2 {
namespace {
bool finite(float v) noexcept { return std::isfinite(v); }
bool finite_vec(const Vec3& v) noexcept { return finite(v.x) && finite(v.y) && finite(v.z); }
float length(const Vec3& v) noexcept { return std::sqrt(v.x*v.x+v.y*v.y+v.z*v.z); }
}

bool is_valid_vehicle_settings(const VehicleSettings& s, std::string* error) noexcept {
    auto fail=[error](const char* m){ if(error)*error=m; return false; };
    if(error) error->clear();
    if(!finite(s.mass)||!finite(s.engine_force)||!finite(s.brake_force)||
       !finite(s.maximum_speed)||!finite(s.steering_angle_degrees)||
       !finite(s.wheel_base)||!finite(s.drag)||!finite(s.rolling_resistance))
        return fail("vehicle settings must be finite");
    if(s.mass<=0||s.engine_force<0||s.brake_force<0||s.maximum_speed<=0||
       s.steering_angle_degrees<0||s.steering_angle_degrees>80||
       s.wheel_base<=0||s.drag<0||s.rolling_resistance<0)
        return fail("vehicle settings are outside supported ranges");
    return true;
}

bool is_valid_vehicle_input(const VehicleInput& i) noexcept {
    return finite(i.throttle)&&finite(i.brake)&&finite(i.steering)&&
           i.throttle>=-1&&i.throttle<=1&&i.brake>=0&&i.brake<=1&&
           i.steering>=-1&&i.steering<=1;
}

bool update_vehicle(VehicleState& state,const VehicleSettings& s,
                    const VehicleInput& input,float dt) noexcept {
    if(!is_valid_vehicle_settings(s)||!is_valid_vehicle_input(input)||
       !finite_vec(state.position)||!finite_vec(state.velocity)||
       !finite(state.heading_radians)||!finite(state.forward_speed)||
       !finite(dt)||dt<=0||dt>0.1F) return false;
    const float acceleration=input.throttle*s.engine_force/s.mass;
    const float brake_accel=input.brake*s.brake_force/s.mass;
    const float prev_speed=state.forward_speed;
    float speed=prev_speed+acceleration*dt;
    if(brake_accel>0) {
        const float reduction=brake_accel*dt;
        speed=std::fabs(speed)<=reduction?0.0F:speed-std::copysign(reduction,speed);
    }
    speed-=speed*(s.drag*std::fabs(speed)+s.rolling_resistance)*dt;
    speed=std::clamp(speed,-s.maximum_speed,s.maximum_speed);
    const float avg_speed=0.5F*(prev_speed+speed);
    const float steering_angle=input.steering*radians(s.steering_angle_degrees);
    const float yaw_rate=(std::fabs(s.wheel_base)>1.0e-6F)
        ? avg_speed*std::tan(steering_angle)/s.wheel_base : 0.0F;
    state.heading_radians+=yaw_rate*dt;
    state.forward_speed=speed;
    state.velocity={std::sin(state.heading_radians)*speed, state.velocity.y,
                    std::cos(state.heading_radians)*speed};
    const Vec3 step_velocity{std::sin(state.heading_radians)*avg_speed, state.velocity.y,
                             std::cos(state.heading_radians)*avg_speed};
    state.position=state.position+step_velocity*dt;
    return finite_vec(state.position)&&finite_vec(state.velocity)&&finite(state.heading_radians);
}

std::size_t ClothSimulation::index(std::size_t c,std::size_t r) const noexcept {
    return r*settings_.columns+c;
}

bool ClothSimulation::initialize(const ClothSettings& s,const Vec3& origin,std::string* error) {
    auto fail=[error](const char* m){ if(error)*error=m; return false; };
    if(error) error->clear();
    if(s.columns<2||s.rows<2||s.columns>256||s.rows>256||
       s.columns>s.columns*s.rows || s.columns*s.rows>65536)
        return fail("cloth grid dimensions must be between 2 and 256 with at most 65536 particles");
    if(!finite(s.spacing)||s.spacing<=0||!finite(s.particle_mass)||s.particle_mass<=0||
       !finite(s.damping)||s.damping<0||s.damping>=1||
       s.solver_iterations<1||s.solver_iterations>64||!finite_vec(s.gravity)||!finite_vec(origin))
        return fail("invalid cloth physical settings or origin");
    settings_=s;
    particles_.clear(); constraints_.clear(); initial_particles_.clear();
    particles_.reserve(s.columns*s.rows);
    for(std::size_t r=0;r<s.rows;++r) for(std::size_t c=0;c<s.columns;++c) {
        Vec3 p{origin.x+static_cast<float>(c)*s.spacing,
               origin.y-static_cast<float>(r)*s.spacing,origin.z};
        particles_.push_back({p,p,false});
    }
    auto add=[this](std::size_t a,std::size_t b,float scale=1.0F){
        constraints_.push_back({a,b,settings_.spacing*scale});
    };
    for(std::size_t r=0;r<s.rows;++r) for(std::size_t c=0;c<s.columns;++c) {
        const auto i=index(c,r);
        if(c+1<s.columns) add(i,index(c+1,r));
        if(r+1<s.rows) add(i,index(c,r+1));
        if(c+1<s.columns&&r+1<s.rows) {
            add(i,index(c+1,r+1),1.41421356F);
            add(index(c+1,r),index(c,r+1),1.41421356F);
        }
        if(c+2<s.columns) add(i,index(c+2,r),2.0F);
        if(r+2<s.rows) add(i,index(c,r+2),2.0F);
    }
    initial_particles_=particles_;
    return true;
}

bool ClothSimulation::pin(std::size_t c,std::size_t r,bool value) noexcept {
    if(c>=settings_.columns||r>=settings_.rows||particles_.empty()) return false;
    auto& p=particles_[index(c,r)]; p.pinned=value;
    if(value) p.previous_position=p.position;
    return true;
}

bool ClothSimulation::set_particle_position(std::size_t c,std::size_t r,const Vec3& p) noexcept {
    if(c>=settings_.columns||r>=settings_.rows||particles_.empty()||!finite_vec(p)) return false;
    auto& particle=particles_[index(c,r)];
    particle.position=p; particle.previous_position=p;
    return true;
}

bool ClothSimulation::update(float dt) noexcept {
    if(particles_.empty()||!finite(dt)||dt<=0||dt>0.05F) return false;
    const float damp=1.0F-settings_.damping;
    for(auto& p:particles_) {
        if(p.pinned) continue;
        const Vec3 current=p.position;
        const Vec3 velocity=(p.position-p.previous_position)*damp;
        p.position=p.position+velocity+settings_.gravity*(dt*dt);
        p.previous_position=current;
    }
    for(unsigned int iteration=0;iteration<settings_.solver_iterations;++iteration) {
        for(const auto& c:constraints_) {
            auto& a=particles_[c.particle_a]; auto& b=particles_[c.particle_b];
            const Vec3 delta=b.position-a.position;
            const float len=length(delta);
            if(!finite(len)||len<=1.0e-7F) continue;
            const float error=(len-c.rest_length)/len;
            const float wa=a.pinned?0.0F:1.0F;
            const float wb=b.pinned?0.0F:1.0F;
            const float total=wa+wb;
            if(total<=0) continue;
            const Vec3 correction=delta*error;
            if(wa>0) a.position=a.position+correction*(wa/total);
            if(wb>0) b.position=b.position-correction*(wb/total);
        }
    }
    for(const auto& p:particles_) if(!finite_vec(p.position)||!finite_vec(p.previous_position)) return false;
    return true;
}

void ClothSimulation::reset() noexcept {
    if(initial_particles_.size()==particles_.size()) particles_=initial_particles_;
}
const ClothParticle* ClothSimulation::particle(std::size_t c,std::size_t r) const noexcept {
    if(c>=settings_.columns||r>=settings_.rows||particles_.empty()) return nullptr;
    return &particles_[index(c,r)];
}

} // namespace mo2
