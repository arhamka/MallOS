#pragma once
enum module { OVERVIEW, CCTV, DOORS, ENERGY, LIGHTING, PA, SHOPS, INVENTORY,
              INCIDENTS, REPORTS, ADMINISTRATION, DIAGNOSTICS, MODULES };
enum rights { VIEW=1, CHANGE=2, OWN=4, LIMITED=8, EXPORT=16, REPORT=32 };
static inline unsigned rights(unsigned role, unsigned module) {
    // Section 12.4. Inventory is conditional for management, off by default.
    static const unsigned char matrix[5][MODULES] = {
        {1,17,3,33,3,3,3,0,3,1,3,3},
        {1, 1,1,33,1,3,3,0,3,1,9,0},
        {1,17,3,0,0,3,1,0,3,9,0,0},
        {1, 0,1,33,3,1,1,0,9,9,0,0},
        {5, 0,0,5,0,0,7,7,0,5,0,0}
    };
    if (role < 1 || role > 5 || module >= MODULES)
        return 0;
    return matrix[role-1][module];
}
