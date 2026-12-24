#include "custom_balance.hpp"
#include <cstdlib>
#include <iostream>
#include <limits>
void require(bool ok, const char* why) { if (!ok) { std::cerr << "FAIL: " << why << '\n'; std::exit(1); } }
int main() {
    aftermath::Settings s;
    aftermath::Wounds w;
    auto r = aftermath::record(w, 4, aftermath::Rifle, .2f, .5f, 1, s, true);
    require(!r.eligible, "one rifle hit cannot sever");
    r = aftermath::record(w, 5, aftermath::Rifle, .2f, .5f, 2, s, true);
    require(!r.eligible, "two light hits remain below the threshold");
    r = aftermath::record(w, 3, aftermath::Rifle, .2f, .5f, 3, s, true);
    require(r.eligible && r.hits == 3, "damage accumulates across segments of the same arm");
    r = aftermath::record(w, 7, aftermath::Rifle, .2f, .5f, 4, s, true);
    require(!r.eligible && r.hits == 1, "opposite arms have independent wounds");
    r = aftermath::record(w, 4, aftermath::Pistol, .1f, .5f, 5, s, true);
    require(!r.eligible && r.hits == 1 && r.accumulated < .11f, "pistol cannot reuse rifle buildup");
    for (int i=0;i<30;++i) r=aftermath::record(w,5,aftermath::Pistol,.4f,2.f,6+i,s,true);
    require(!r.eligible, "never-sever rules survive arbitrary cumulative damage");
    s.window_seconds = 2;
    r=aftermath::record(w,4,aftermath::Pistol,.1f,.5f,100,s,true);
    require(r.hits==1, "optional timeout resets the hit chain");
    require(!aftermath::roll(0,0) && aftermath::roll(100,1), "zero and guaranteed chances are exact");
    require(aftermath::roll(5,.049f) && !aftermath::roll(5,.05f), "pistol 5 percent probability boundary");
    require(!aftermath::record(w,3,aftermath::Rifle,std::numeric_limits<float>::quiet_NaN(),.1f,101,s,true).eligible,
            "invalid damage is refused");
    aftermath::Wounds fresh;
    require(fresh.regions[1].hits==0, "a recycled ped starts with no wounds");
    require(aftermath::distance_strength(10,15,65,.5f)==1.f, "close pistol shot keeps full strength");
    require(aftermath::distance_strength(65,15,65,.5f)==.5f, "weak-range boundary is exact");
    require(aftermath::distance_strength(100,4,14,0)==0, "distant shotgun has no extra severing strength");
    require(aftermath::distance_strength(300,0,0,0)==1, "disabled falloff is neutral");
    const auto blast=aftermath::estimate_blast_distance(6,[](float radius){return radius>=2.1f;});
    require(blast>=2.1f && blast<=2.1f+6.f/16.f, "blast distance is a conservative nearest-blast estimate");
    require(aftermath::distance_strength(std::numeric_limits<float>::infinity(),15,65,.5f)==.5f,
            "unknown distance is never treated as point blank");
    float previous=1;
    for(int d=0;d<=400;++d) {
        float v=aftermath::distance_strength(float(d),50,250,.65f);
        require(v<=previous+.00001f && v>=.65f && v<=1, "rifle distance curve is monotonic and bounded");
        previous=v;
    }
    const float close=aftermath::ranged_chance(25,1,s,false);
    const float far=aftermath::ranged_chance(25,.65f,s,false);
    require(close==25 && far<close && far>0, "distance scales the conditional gore chance");
    require(aftermath::ranged_chance(25,.65f,s,true)==far*.5f, "corpse modifier is separate from living damage");
    require(aftermath::blood_budget(7,1,0,false,s)>aftermath::blood_budget(7,1,1,false,s),
            "head and hand hits produce different added blood budgets");
    require(aftermath::blood_budget(7,.65f,0,false,s)<aftermath::blood_budget(7,1,0,false,s),
            "blood from a far hit is reduced even when close-range blood was capped");
    require(aftermath::blood_budget(20,1,0,false,s)==20 && aftermath::blood_budget(20,0,0,false,s)==0,
            "blood caps and zero shotgun strength are respected");
    s.distance_effects=false;
    require(aftermath::ranged_chance(25,0,s,false)==25, "distance switch bypasses the chance curve");
    s.preset=aftermath::Realistic;
    require(aftermath::ranged_chance(25,1,s,false)<25 && aftermath::damage_threshold(.5f,s)>.5f,
            "Realistic preset reduces severing and raises injury thresholds");
    s.preset=aftermath::Extreme;
    require(aftermath::ranged_chance(25,1,s,false)>25 && aftermath::damage_threshold(2,s)==2,
            "Extreme increases intensity while preserving never-sever rules");
    require(aftermath::wounded_accuracy(70,.65f)<70 && aftermath::wounded_accuracy(2,.65f)==2,
            "arm injury reduces accuracy without improving a low-accuracy NPC");
    aftermath::Settings v3;
    aftermath::Wounds head;
    auto critical=aftermath::record(head,0,aftermath::Rifle,1.f,.70f,1,v3,true);
    require(critical.eligible && critical.critical && critical.hits==1,
            "regression: 150/150 rifle headshot can qualify on its first hit");
    aftermath::Wounds weak;
    require(!aftermath::record(weak,0,aftermath::Rifle,.2f,.7f,1,v3,true).eligible,"weak head hit is not a critical bypass");
    aftermath::Wounds pistol;
    require(!aftermath::record(pistol,0,aftermath::Pistol,1.f,2.f,1,v3,true).eligible,"pistol never-head rule survives critical fix");
    aftermath::Wounds arm;
    require(!aftermath::record(arm,5,aftermath::Rifle,1.f,.65f,1,v3,true).eligible,"limbs still require repeated hits");
    v3.critical_headshots=false;
    aftermath::Wounds off;
    require(!aftermath::record(off,0,aftermath::Rifle,1.f,.7f,1,v3,true).eligible,"critical headshot bypass can be disabled");
    aftermath::HealthLedger ledger;
    ledger.add(100,95,10);
    require(aftermath::external_damage(100,95,ledger.take(10))==0,"own bleeding is not a new hit");
    ledger.add(80,75,11);
    require(aftermath::external_damage(100,75,ledger.take(11))==20,"real hit survives subtraction of own bleeding");
    ledger.add(80,90,12);
    require(aftermath::external_damage(100,90,ledger.take(12))==20,"own healing does not hide a simultaneous hit");
    ledger.add(100,95,13); ledger.add(95,90,14);
    require(aftermath::external_damage(100,90,ledger.take(14))==0,"before/after-scan writes combine across two ticks");
    ledger.add(100,50,20);
    require(aftermath::external_damage(100,80,ledger.take(22))==20,"stale write cannot hide a later bullet");
    require(aftermath::blast_tier(.8f,.9f,1.25f,6,.6f,v3)==aftermath::BlastWhole,"direct strong blast permits full destruction");
    require(aftermath::blast_tier(2.2f,.6f,1.25f,6,.6f,v3)==aftermath::BlastPartial,"middle blast permits partial injuries");
    require(aftermath::blast_tier(4.5f,.2f,1.25f,6,.6f,v3)==aftermath::BlastKnockdown,"outer blast gives knockdown");
    require(aftermath::blast_tier(7,1,1.25f,6,.6f,v3)==aftermath::BlastNone,"outside blast radius gets no added reaction");
    require(aftermath::blast_limb_count(.9f,2,v3)==2 && aftermath::blast_limb_count(.4f,2,v3)==1,
            "partial blasts are capped at one or two limbs");
    const auto directed=aftermath::blood_offset(.5f,1,.8f,1,0);
    require(directed.x>0 && std::fabs(directed.y)<.001f,"wound blood follows the known impact direction");
    for(int i=0;i<100;++i) {
        auto p=aftermath::blood_offset(float(i)/99.f,.8f,1.4f,0,0);
        require(std::isfinite(p.x) && std::isfinite(p.y) && p.x*p.x+p.y*p.y<=1.4f*1.4f+.001f,
                "unknown-direction blood remains finite and bounded around the wound");
    }
    std::cout << "PASS: regional damage, family isolation, probabilities, distance curves, body blood, caps and invalid input\n";
}
