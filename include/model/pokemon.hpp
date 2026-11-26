#pragma once

#include <string>
#include <vector>

namespace pokedex::model
{

struct Stat
{
    std::string name;
    int value = 0;
};

struct Pokemon
{
    int id = 0;
    std::string name;
    std::vector<std::string> types;
    std::vector<std::string> abilities;
    std::vector<Stat> stats;
    int height = 0;   // decimetres
    int weight = 0;   // hectograms
    std::string sprite_url;
};

}  // namespace pokedex::model
