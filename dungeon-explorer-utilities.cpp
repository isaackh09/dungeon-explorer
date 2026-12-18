#include "splashkit.h"
#include "splashkit-arrays.h"
#include "dungeon-explorer.h"
#include <ctime>

Item read_item(string name_, int heal_, int attack_)
{
    Item item;
    item.name = name_;
    item.health = heal_;
    item.attack = attack_;
    return item;
}

int find_room(const dynamic_array<Room> &dungeon_rooms, int target_x, int target_y)
{
    for (int i = 0; i < length(dungeon_rooms); i++)
    {
        if (dungeon_rooms[i].x == target_x && dungeon_rooms[i].y == target_y)
        {
            return i;
        }
    }
    return -1;
}

int find_item(dynamic_array<Item> inventory, Item target)
{
    for (int i = 0; i < length(inventory); i++)
    {
        if (target.name == inventory[i].name)
        {
            return i;
        }
    }
    return -1;
}

Monster create_monster(Difficulty difficulty, bool is_boss, Player player)
{
    Monster monster;
    monster.is_boss = is_boss;

    int base_hp = 10;
    if (difficulty == EASY)
        base_hp = 20;
    else if (difficulty == MEDIUM)
        base_hp = 30;
    else if (difficulty == HARD)
        base_hp = 44;

    if (is_boss)
    {
        monster.name = "Boss Monster";
        monster.hp = fmax(100, (base_hp * 10 * (player.level + player.damage + player.max_hp)) + 10;
        monster.damage = (difficulty == HARD) ? 8 : 5;
    }
    else
    {
        monster.name = "Wild Monster";
        monster.hp = fmax(20, (base_hp * player.level)) + 10;
        monster.damage = (difficulty == HARD) ? 5 : 3;
    }

    monster.max_hp = monster.hp;
    return monster;
}

Cards create_card(string name, int hits, int health, int damage, int heal, int defence, string description)
{
    Cards card;
    card.name = name;
    card.defence = defence;
    card.hits = hits;
    card.health = health;
    card.damage = damage;
    card.heal = heal;
    card.description = description;

    return card;
}

void generate_dungeon(dynamic_array<Room> &dungeon_rooms)
{
    srand(time(0));
    int grid_x = 5;
    int grid_y = 5;

    Room start_room;
    start_room.x = grid_x;
    start_room.y = grid_y;
    start_room.visited = true;
    start_room.room_type = 1;
    add(dungeon_rooms, start_room);

    int target_room_count = 30;

    while (length(dungeon_rooms) < target_room_count)
    {
        int direction = rand() % 4;
        if (direction == 0 && grid_y > 1)
            grid_y--;
        else if (direction == 1 && grid_y < MAP_SIZE - 1)
            grid_y++;
        else if (direction == 2 && grid_x > 1)
            grid_x--;
        else if (direction == 3 && grid_x < MAP_SIZE - 1)
            grid_x++;

        if (find_room(dungeon_rooms, grid_x, grid_y) == -1)
        {
            Room new_room;
            new_room.x = grid_x;
            new_room.y = grid_y;
            add(dungeon_rooms, new_room);
        }
    }

    for (int i = 0; i < length(dungeon_rooms); i++)
    {
        int rx = dungeon_rooms[i].x;
        int ry = dungeon_rooms[i].y;

        if (find_room(dungeon_rooms, rx, ry - 1) != -1)
            dungeon_rooms[i].upper_door = true;
        if (find_room(dungeon_rooms, rx, ry + 1) != -1)
            dungeon_rooms[i].lower_door = true;
        if (find_room(dungeon_rooms, rx - 1, ry) != -1)
            dungeon_rooms[i].left_door = true;
        if (find_room(dungeon_rooms, rx + 1, ry) != -1)
            dungeon_rooms[i].right_door = true;
    }

    if (length(dungeon_rooms) > 0)
    {
        int farthest_index = 0;
        double max_distance = 0;

        for (int i = 1; i < length(dungeon_rooms); i++)
        {
            double dist = abs(dungeon_rooms[i].x - 5) + abs(dungeon_rooms[i].y - 5);
            if (dist > max_distance)
            {
                max_distance = dist;
                farthest_index = i;
            }
        }
        dungeon_rooms[farthest_index].room_type = 3;
    }
}

void draw_health_bar(double x, double y, double width, double height, int current_hp, int max_hp, color bar_color, color bg_color)
{
    if (current_hp < 0)
        current_hp = 0;
    if (current_hp > max_hp)
        current_hp = max_hp;

    fill_rectangle(bg_color, x, y, width, height);
    draw_rectangle(COLOR_WHITE, x, y, width, height);

    if (max_hp > 0 && current_hp > 0)
    {
        double fill_width = (width - 2.0) * (static_cast<double>(current_hp) / max_hp);
        fill_rectangle(bar_color, x + 1, y + 1, fill_width, height - 2.0);
    }
}

void draw_minimap(const dynamic_array<Room> &dungeon_rooms, point_2d current_room_coord)
{
    int minimap_start_x = 520;
    int minimap_start_y = 100;
    int cell_size = 18;

    draw_text("=== MAP ===", COLOR_WHITE, minimap_start_x + 50, minimap_start_y - 25);

    for (int i = 0; i < length(dungeon_rooms); i++)
    {
        Room room = dungeon_rooms[i];

        if (!room.visited && room.room_type != 3)
            continue;

        color box_color = COLOR_WHITE;
        if (room.x == (int)current_room_coord.x && room.y == (int)current_room_coord.y)
        {
            box_color = COLOR_GREEN;
        }
        else if (room.room_type == 3)
        {
            box_color = COLOR_RED;
        }

        fill_rectangle(box_color, minimap_start_x + (room.x * cell_size), minimap_start_y + (room.y * cell_size), cell_size - 2, cell_size - 2);
    }
}

void draw_current_room(const Room &room)
{
    double room_x = 50, room_y = 100, room_width = 440, room_height = 440;

    fill_rectangle(COLOR_GRAY, room_x, room_y, room_width, room_height);
    draw_rectangle(COLOR_WHITE, room_x, room_y, room_width, room_height);

    double door_size = 60;
    if (room.upper_door)
        fill_rectangle(COLOR_BLACK, room_x + room_width / 2 - door_size / 2, room_y, door_size, 10);
    if (room.lower_door)
        fill_rectangle(COLOR_BLACK, room_x + room_width / 2 - door_size / 2, room_y + room_height - 10, door_size, 10);
    if (room.left_door)
        fill_rectangle(COLOR_BLACK, room_x, room_y + room_height / 2 - door_size / 2, 10, door_size);
    if (room.right_door)
        fill_rectangle(COLOR_BLACK, room_x + room_width - 10, room_y + room_height / 2 - door_size / 2, 10, door_size);
}

void draw_timing_bar(int current_time, int max_time, int sweet_low, int sweet_high, double x, double y, double width, double height)
{
    fill_rectangle(COLOR_DARK_GRAY, x, y, width, height);
    draw_rectangle(COLOR_WHITE, x, y, width, height);

    double scale = width / (double)max_time;
    double sweet_x = x + (max_time - sweet_high) * scale;
    double sweet_w = (sweet_high - sweet_low) * scale;
    fill_rectangle(COLOR_GREEN, sweet_x, y, sweet_w, height);

    double cursor_x = x + (max_time - current_time) * scale;
    fill_rectangle(COLOR_RED, cursor_x - 2, y - 4, 4, height + 8);
}