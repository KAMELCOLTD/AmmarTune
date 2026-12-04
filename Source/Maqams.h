#pragma once
#include <vector>

namespace Maqams
{
    // steps are quarter-tone positions (24 per octave) relative to the root note
    struct Maqam { const char* name; std::vector<int> steps; };

    inline const std::vector<Maqam>& all()
    {
        static const std::vector<Maqam> list = {
            { "Chromatic 12", { 0,2,4,6,8,10,12,14,16,18,20,22 } },
            { "Quarter-tone 24", { 0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23 } },
            { "Rast - راست",      { 0,4,7,10,14,18,21 } },
            { "Bayati - بيات",    { 0,3,6,10,14,16,20 } },
            { "Hijaz - حجاز",     { 0,2,8,10,14,16,20 } },
            { "Saba - صبا",       { 0,3,6,8,14,16,20 } },
            { "Kurd - كرد",       { 0,2,6,10,14,16,20 } },
            { "Nahawand - نهاوند", { 0,4,6,10,14,16,22 } },
            { "Ajam - عجم",       { 0,4,8,10,14,18,22 } }
        };
        return list;
    }
}
