// Aftermath VI additions, 2026-12-23. GPL-3.0-only, like the upstream project.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <limits>

namespace aftermath {
enum Preset { Realistic, Brutal, Extreme };
inline constexpr float preset_chance[3]={.65f,1.f,1.35f};
inline constexpr float preset_blood[3]={.75f,1.f,1.2f};
inline constexpr float preset_threshold[3]={1.20f,1.f,.75f};
enum Family { Pistol, Magnum, SMG, Rifle, Shotgun, Sniper, Explosive, Vehicle, Blade, Blunt, Other, Families };
inline constexpr const char* family_names[Families] = {
    "Pistol", "Magnum", "SMG", "Rifle", "Shotgun", "Sniper", "Explosive", "Vehicle", "Blade", "Blunt", "Other"};
struct Settings {
    Preset preset=Brutal;
    std::array<float, Families> chance{5, 10, 8, 25, 85, 75, 100, 45, 35, 0, 0};
    std::array<unsigned, Families> minimum_hits{3, 2, 3, 2, 1, 1, 1, 1, 2, 1, 1};
    float damage_multiplier = 1.f; // injury buildup only; does not alter bullet health damage
    double window_seconds = 0;    // zero: retain buildup for this ped's lifetime
    bool death_blood = true;
    float cut_slowmo_chance = 10.f;
    bool distance_effects = true;
    float range_chance_power = 1.5f;
    float distant_blood_floor = .30f;
    float blood_intensity = 1.65f;
    float postmortem_chance_multiplier = .5f;
    std::array<float, 8> location_blood{1.8f, .7f, 1.f, 1.1f, .7f, .95f, 1.1f, 1.3f};
    float neck_blood = 1.6f;
    double blood_refresh_duration = 90;
    double blood_refresh_interval = 15;
    unsigned blood_refresh_limit = 16;
    float blood_refresh_radius = 60;
    bool limb_reactions=true, blood_trails=true, armour_checks=true;
    float armour_blood_multiplier=.4f;
    float arm_injury_threshold=.20f, leg_injury_threshold=.25f;
    float wounded_accuracy_multiplier=.65f;
    float trail_minimum_injury=.15f, trail_spacing=2.f;
    double trail_interval=2, wound_effect_seconds=120;
    unsigned wounded_limit=24;
    bool critical_headshots=true;
    bool graduated_blood=true, wound_positioned_blood=true, blast_reactions=true;
    float blood_growth_interval=.5f, blast_mid_radius=3.5f;
    float blast_partial_min=.35f, blast_knockdown_min=.12f, blast_partial_chance=.65f;
    float blast_two_limb_min=.75f, blast_two_limb_radius=2.5f;
};
// Two simulation-tick buckets account for writes before or after the scan without masking later hits.
struct HealthLedger {
    struct Bucket { uint64_t frame=0; int64_t delta=0; bool valid=false; };
    std::array<Bucket,2> buckets{};
    void add(int before,int after,uint64_t frame) {
        auto& b=buckets[frame%2];
        if(!b.valid || b.frame!=frame) b={frame,0,true};
        b.delta+=int64_t(before)-int64_t(after);
    }
    int64_t take(uint64_t frame) {
        int64_t total=0;
        for(auto& b:buckets) {
            if(b.valid && frame>=b.frame && frame-b.frame<=1) total+=b.delta;
            b={};
        }
        return total;
    }
};
inline int external_damage(int previous,int now,int64_t self_delta) {
    return int(std::clamp(int64_t(previous)-int64_t(now)-self_delta,int64_t(0),int64_t(std::numeric_limits<int>::max())));
}
enum BlastTier { BlastNone, BlastKnockdown, BlastPartial, BlastWhole };
inline BlastTier blast_tier(float distance,float injury,float direct_radius,float outer_radius,
                            float whole_threshold,const Settings& settings) {
    if(!std::isfinite(distance) || !std::isfinite(injury) || distance<0 || distance>outer_radius || injury<=0) return BlastNone;
    if(distance<=direct_radius && injury>=whole_threshold) return BlastWhole;
    if(distance<=std::min(settings.blast_mid_radius,outer_radius) && injury>=settings.blast_partial_min) return BlastPartial;
    return injury>=settings.blast_knockdown_min ? BlastKnockdown : BlastNone;
}
inline unsigned blast_limb_count(float injury,float distance,const Settings& settings) {
    return injury>=settings.blast_two_limb_min && distance<=settings.blast_two_limb_radius ? 2u : 1u;
}
struct Offset2 {float x=0,y=0;};
inline Offset2 blood_offset(float a,float radius,float spread,float dx,float dy) {
    a=std::clamp(a,0.f,1.f); radius=std::clamp(radius,0.f,1.f); spread=std::clamp(spread,0.f,2.f);
    const float length=std::sqrt(dx*dx+dy*dy);
    if(std::isfinite(length) && length>.001f) {
        dx/=length;dy/=length;
        const float forward=radius*spread,side=(a-.5f)*spread*.65f;
        return {dx*forward-dy*side,dy*forward+dx*side};
    }
    const float angle=a*6.2831853f,r=std::sqrt(radius)*spread;
    return {std::cos(angle)*r,std::sin(angle)*r};
}
// Smooth, bounded range curves. 'No falloff' stays neutral; malformed distances use the weak end.
inline float distance_strength(float distance, float full_to, float weak_from, float minimum) {
    minimum = std::clamp(minimum, 0.f, 1.f);
    if (weak_from <= 0 || weak_from <= full_to) return 1.f;
    if (!std::isfinite(distance)) return minimum;
    if (distance <= full_to) return 1.f;
    if (distance >= weak_from) return minimum;
    const float t = std::clamp((distance - full_to) / (weak_from - full_to), 0.f, 1.f);
    const float smooth = t * t * (3.f - 2.f * t);
    return 1.f - (1.f - minimum) * smooth;
}
template<class Query>
inline float estimate_blast_distance(float outer_radius, Query inside) {
    float lo=0, hi=outer_radius;
    for(int i=0;i<4;++i) {
        const float middle=(lo+hi)*.5f;
        if(inside(middle)) hi=middle; else lo=middle;
    }
    return hi; // conservative upper bound on nearest active explosion distance
}
inline float ranged_chance(float chance, float strength, const Settings& settings, bool corpse) {
    const float factor = settings.distance_effects ?
        std::pow(std::clamp(strength, 0.f, 1.f), settings.range_chance_power) : 1.f;
    const float dead = corpse ? settings.postmortem_chance_multiplier : 1.f;
    return std::clamp(chance * preset_chance[settings.preset] * factor * dead, 0.f, 100.f);
}
inline int blood_budget(int base, float strength, int part, bool neck, const Settings& settings) {
    strength = std::clamp(strength, 0.f, 1.f);
    if (settings.distance_effects && strength <= 0) return 0;
    const float location = neck ? settings.neck_blood : settings.location_blood[std::clamp(part, 0, 7)];
    const float close_budget = std::clamp(float(base) * location * settings.blood_intensity * preset_blood[settings.preset], 0.f, 20.f);
    const float range = settings.distance_effects ? settings.distant_blood_floor +
        (1.f - settings.distant_blood_floor) * strength : 1.f;
    return std::clamp(int(std::lround(close_budget * range)), 0, 20);
}
inline float damage_threshold(float original,const Settings& settings) {
    return original>=2.f ? original : std::clamp(original*preset_threshold[settings.preset],.01f,1.95f);
}
inline int wounded_accuracy(int original,float multiplier) {
    return std::min(original,std::max(5,int(std::lround(original*multiplier))));
}
struct Region {
    float damage = 0;
    unsigned hits = 0;
    double last = 0;
    Family family = Other;
};
struct Wounds { std::array<Region, 6> regions{}; };
// The engine's limb ids group hand/forearm/upper arm and foot/calf/thigh by side.
inline int region_for(int limb) {
    if (limb == 0) return 0;
    if (limb >= 3 && limb <= 5) return 1;
    if (limb >= 6 && limb <= 8) return 2;
    if (limb >= 9 && limb <= 11) return 3;
    if (limb >= 12 && limb <= 14) return 4;
    return 5;
}
struct Result { float accumulated = 0; unsigned hits = 0; bool eligible = false; bool critical=false; };
inline Result record(Wounds& wounds, int limb, Family family, float damage,
                     float required, double now, const Settings& settings, bool accumulate) {
    if (!std::isfinite(damage) || damage <= 0 || !std::isfinite(now)) return {};
    Region& r = wounds.regions[region_for(limb)];
    // Never carry damage from a rifle into a later pistol roll, or from another weapon family.
    if (r.family != family || (settings.window_seconds > 0 && now - r.last > settings.window_seconds)) r = {};
    r.family = family;
    r.last = now;
    r.hits = std::min(r.hits + 1u, 10000u);
    const float added = damage * std::clamp(settings.damage_multiplier, .1f, 5.f);
    r.damage = std::min(1.95f, accumulate ? r.damage + added : added);
    // 2 is the upstream 'never sever' sentinel and must stay a hard prohibition.
    const bool critical=settings.critical_headshots && limb==0 &&
        (family==Rifle || family==Shotgun || family==Sniper) && required<2.f && added>=required;
    return {r.damage,r.hits,required<2.f && r.damage>=required &&
        (critical || r.hits>=settings.minimum_hits[family]),critical};
}
inline bool roll(float chance, float unit_random) {
    return chance > 0.f && (chance >= 100.f || unit_random < chance / 100.f);
}
}
