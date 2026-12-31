#include <assert.h>
#include <string.h>
#include "battle_nut_bandage.h"
#include "orig/td_plant.h"

static Game world;

static int type_of(const char *name) {
    for (int i=0; i<TD_PLANT_COUNT; ++i)
        if (!strcmp(TD_PLANTS[i].saveName,name)) return i+1;
    return 0;
}

int main(void) {
    int nut=type_of("PlantWallnut"), tall=type_of("PlantTallnut");
    int pumpkin=type_of("PlantPumpkin"), pea=type_of("PlantPeaShooter");
    assert(nut && tall && pumpkin && pea);
    Plant *p=&world.plants[0][0][TD_SLOT_GROUND];
    *p=(Plant){.used=1,.type=nut,.hp=3999,.max_hp=4000,.shield=99,.shield_hp=125};
    assert(!nut_bandage_ready(&world,p,nut,TD_PLANTS[nut-1].physiqueTypeFlags));
    world.shop_features=SHOP_NUT_BANDAGE;
    assert(nut_bandage_ready(&world,p,nut,TD_PLANTS[nut-1].physiqueTypeFlags));
    assert(!nut_bandage_ready(&world,p,tall,TD_PLANTS[tall-1].physiqueTypeFlags));
    nut_bandage_restore(&world,p,0,0,TD_SLOT_GROUND);
    assert(p->hp==4000 && p->shield==99 && p->shield_hp==125);
    assert(!nut_bandage_ready(&world,p,nut,TD_PLANTS[nut-1].physiqueTypeFlags));
    p->type=pea;p->hp=1;p->max_hp=300;
    assert(!nut_bandage_ready(&world,p,pea,TD_PLANTS[pea-1].physiqueTypeFlags));
    *p=(Plant){.used=1,.type=pea,.shield=pumpkin,.shield_hp=1};
    Plant *shell=&world.plants[0][0][TD_SLOT_SURROUND];
    *shell=(Plant){.used=1,.type=pumpkin,.hp=1,.max_hp=4000};
    assert(nut_bandage_ready(&world,shell,pumpkin,TD_PLANTS[pumpkin-1].physiqueTypeFlags));
    nut_bandage_restore(&world,shell,0,0,TD_SLOT_SURROUND);
    assert(shell->hp==4000 && p->used && p->shield_hp==4000);
    return 0;
}
