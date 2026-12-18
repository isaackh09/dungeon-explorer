#include "splashkit.h"
#include "splashkit-arrays.h"

const int MAP_SIZE = 50;

enum Difficulty
{
    EASY,
    MEDIUM,
    HARD
};

enum GameState
{
    DIFFICULTY_SELECT,
    EXPLORING,
    MONSTER_ENCOUNTER,
    LEVEL_UP_SCREEN,
    PAUSED,
    INVENTORY,
    GAME_OVER,
    VICTORY,
    STATS
};

enum EncounterPhase
{
    PLAYER_TURN,
    PLAYER_ATTACK_TIMING,
    ENEMY_ATTACK_PHASE
};

struct Item
{
    string name;
    int health;
    int attack;
};

struct Room
{
    int x;
    int y;
    bool visited = false;
    bool upper_door = false;
    bool lower_door = false;
    bool left_door = false;
    bool right_door = false;
    int room_type = 0;
};

struct Player
{
    int hp = 20;
    int max_hp = 20;
    int damage = 10;
    int level = 0;
    int encounters = 0;
    int hits = 1;
    int defence = 0;
    bool war_machine = false;
    bool rage = false;
    double mult = 1;
    dynamic_array<Item> inventory;
};

struct Monster
{
    string name = "Monster";
    int hp = 15;
    int max_hp = 15;
    int damage = 3;
    bool is_boss = false;
};

struct GameSession
{
    GameState current_state = DIFFICULTY_SELECT;
    GameState pre_pause_state = EXPLORING;
    Difficulty difficulty = MEDIUM;
    dynamic_array<Room> dungeon_rooms;
    Player player;
    Monster current_monster;
    point_2d current_room_coord = {5, 5};
    point_2d player_position = {260, 310};
    EncounterPhase encounter_phase = PLAYER_TURN;
    int run_attempts = 0;
    int background_music_count = 0;
    int encounter_music_count = 0;
    int menu_selection = 0;
};

struct Cards
{
    string name;
    int hits = 0;
    int health = 0;
    int damage = 0;
    int heal = 0;
    int defence = 0;
    string description;
};

Item read_item(string name_, int heal_, int attack_);
Monster create_monster(Difficulty difficulty, bool is_boss, Player player);
int find_room(const dynamic_array<Room> &dungeon_rooms, int target_x, int target_y);
int find_item(dynamic_array<Item> inventory, Item target);
void generate_dungeon(dynamic_array<Room> &dungeon_rooms);

void draw_health_bar(double x, double y, double width, double height, int current_hp, int max_hp, color bar_color, color bg_color);
void draw_minimap(const dynamic_array<Room> &dungeon_rooms, point_2d current_room_coord);
void draw_current_room(const Room &room);
void draw_timing_bar(int current_time, int max_time, int sweet_low, int sweet_high, double x, double y, double width, double height);
Cards create_card(string name, int hits, int health, int damage, int heal, int defence, string description);
void handle_level_up_screen(GameSession &session, dynamic_array<Item> available_items, const dynamic_array<Cards> &cards);
void apply_card(Player &player, const Cards &card);