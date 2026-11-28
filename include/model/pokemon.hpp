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

/// One entry of a Pokémon's "moves" array: the move together with the version
/// group it was learned in, how it was learned, and the level it was learned
/// at. A move the Pokémon learns in several version groups or through several
/// methods yields one entry per combination.
struct Move
{
    std::string name;
    std::string version_group;
    std::string learn_method;  // "level-up", "machine", "tutor", ...
    int level = 0;             // level_learned_at; 0 unless learned by level-up
};

struct Pokemon
{
    int id = 0;
    std::string name;
    std::vector<std::string> types;
    std::vector<std::string> abilities;
    std::vector<Stat> stats;
    std::vector<Move> moves;
    int height = 0;   // decimetres
    int weight = 0;   // hectograms
    std::string sprite_url;
};

}  // namespace pokedex::model
