#include "match/arena.hpp"

namespace speedball::arena {

const Layout& layout(MapId id)
{
    using enum Edge;
    static const std::vector<Mouth> side_goals{{Left, field.left, goal_bottom, goal_top, true, false},
                                                {Right, field.right, goal_bottom, goal_top, false, true}};
    static const std::vector<Box> side_clouds(smog.begin(), smog.end());
    static const std::vector<Corner> rounded{{27,32,20,-1,-1},{292,32,20,1,-1},
                                              {27,150,20,-1,1},{292,150,20,1,1}};
    static const std::array<Layout, map_count> maps{{
        {"DEFAULT", {platforms.begin(), platforms.end()}, side_clouds, side_goals,
         {{true,portal_left,portal_right}}, 160,119,70,93},
        {"OPEN", {}, side_clouds, side_goals, {}, 160,field.bottom,70,93,rounded},
        {"THREE PLATFORMS", {{91,146,87,90,true},{174,229,87,90,true},{92,228,44,47,true},
          {7,22,90,149},{297,312,90,149},{7,22,49,52},{297,312,49,52}},
         side_clouds, {{Left,7,52,90,true,false},{Right,312,52,90,false,true}},
         {{true,112,208},{false,149,170},{false,12,49}}, 160,47,70,93},
        {"FOUR PLATFORMS", {{94,148,89,92,true},{172,226,89,92,true},{74,128,49,52,true},{192,246,49,52,true},
          {7,16,86,166},{303,312,86,166},{7,16,15,47},{303,312,15,47}},
         side_clouds, {{Left,7,47,86,true,false},{Right,312,47,86,false,true}}, {}, 121,92,70,93,rounded},
        {"FIVE PLATFORMS", {{91,146,87,90,true},{174,229,87,90,true},{49,81,68,71,true},{239,271,68,71,true},
          {127,193,51,54,true},{142,178,12,51}}, {{85,142,12,61},{178,235,12,61}},
         {{Right,142,12,51,true,true},{Left,178,12,51,false,false}},
         {{true,82,102},{true,218,238}}, 160,54,50,115,rounded},
        {"VERTICAL", {{126,194,91,94,true},{69,73,74,115},{247,251,74,115},
          {116,119,12,62},{201,204,12,62},{88,91,12,31},{229,232,12,31}},
         {{65,132,138,170},{188,255,138,170},{63,123,12,73},{197,257,12,73}},
         {{Floor,12,91,116,true,true},{Ceiling,170,91,116,true,true},
          {Floor,12,204,229,false,false},{Ceiling,170,204,229,false,false}},
         {{false,12,77},{true,119,201}}, 160,94,46,68,{{27,150,20,-1,1},{292,150,20,1,1},{69,31,19,1,-1},{251,31,19,-1,-1}}}
    }};
    return maps[static_cast<unsigned>(id)];
}

}
