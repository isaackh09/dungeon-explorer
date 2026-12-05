#include "splashkit.h"
#include "splashkit-arrays.h"
#include "dungeon-explorer.h"
#include <cstdlib>
#include <ctime>

void level_up(Player &player, dynamic_array<Item> available_items)
{
    player.level += 1;
    player.damage += 2;
    player.max_hp += 3;
    player.encounters++;

    if (player.level >= 10 && player.encounters == player.level && find_item(player.inventory, available_items[3]) == -1)
    {
        add(player.inventory, available_items[3]);
        load_music("serious", "serious.mp3");
        free_music(music_named("enemy"));
        load_music("enemy", "serious.mp3");
        free_music(music_named("background"));
        load_music("background", "serious.mp3");

        stop_music();
        play_sound_effect("consume");
        play_music("serious");
    }
}

void handle_exploration(GameSession &session, dynamic_array<Item> available_items)
{
    double player_speed = 4.0;
    static string pickup_message = "";
    static int message_timer = 0;

    if (key_down(W_KEY) || key_down(UP_KEY))
        session.player_position.y -= player_speed;
    if (key_down(S_KEY) || key_down(DOWN_KEY))
        session.player_position.y += player_speed;
    if (key_down(A_KEY) || key_down(LEFT_KEY))
        session.player_position.x -= player_speed;
    if (key_down(D_KEY) || key_down(RIGHT_KEY))
        session.player_position.x += player_speed;

    if (key_typed(ESCAPE_KEY))
    {
        play_sound_effect("select");
        session.current_state = PAUSED;
    }

    double room_x = 50, room_y = 100, room_width = 440, room_height = 440, door_size = 60;
    int current_index = find_room(session.dungeon_rooms, session.current_room_coord.x, session.current_room_coord.y);

    if (current_index != -1)
    {
        Room &room = session.dungeon_rooms[current_index];

        if (session.player_position.y < room_y)
        {
            if (room.upper_door && session.player_position.x >= room_x + room_width / 2 - door_size / 2 && session.player_position.x <= room_x + room_width / 2 + door_size / 2)
            {
                session.current_room_coord.y--;
                session.player_position.y = room_y + room_height - 20;
            }
            else
                session.player_position.y = room_y;
        }
        else if (session.player_position.y > room_y + room_height - 20)
        {
            if (room.lower_door && session.player_position.x >= room_x + room_width / 2 - door_size / 2 && session.player_position.x <= room_x + room_width / 2 + door_size / 2)
            {
                session.current_room_coord.y++;
                session.player_position.y = room_y + 20;
            }
            else
                session.player_position.y = room_y + room_height - 20;
        }

        if (session.player_position.x < room_x)
        {
            if (room.left_door && session.player_position.y >= room_y + room_height / 2 - door_size / 2 && session.player_position.y <= room_y + room_height / 2 + door_size / 2)
            {
                session.current_room_coord.x--;
                session.player_position.x = room_x + room_width - 30;
            }
            else
                session.player_position.x = room_x;
        }
        else if (session.player_position.x > room_x + room_width - 20)
        {
            if (room.right_door && session.player_position.y >= room_y + room_height / 2 - door_size / 2 && session.player_position.y <= room_y + room_height / 2 + door_size / 2)
            {
                session.current_room_coord.x++;
                session.player_position.x = room_x + 20;
            }
            else
                session.player_position.x = room_x + room_width - 20;
        }

        int next_index = find_room(session.dungeon_rooms, session.current_room_coord.x, session.current_room_coord.y);
        if (next_index != -1 && !session.dungeon_rooms[next_index].visited)
        {
            if (session.dungeon_rooms[next_index].room_type == 3 || rand() % 100 < 70)
            {
                bool is_boss = (session.dungeon_rooms[next_index].room_type == 3);
                session.current_monster = create_monster(session.difficulty, is_boss);
                session.current_state = MONSTER_ENCOUNTER;
            }
            else
            {
                Item picked_up = available_items[rnd(0, 2)];
                add(session.player.inventory, picked_up);
                play_sound_effect("consume");

                pickup_message = "Picked up: " + picked_up.name + "!";
                message_timer = 90;
            }

            session.dungeon_rooms[next_index].visited = true;
        }

        draw_current_room(room);
    }

    draw_minimap(session.dungeon_rooms, session.current_room_coord);
    if (message_timer > 0)
    {
        draw_text(pickup_message, COLOR_GREEN, 520, 480);
        message_timer--;
    }
    fill_rectangle(COLOR_RED, session.player_position.x, session.player_position.y, 20, 20);
}

void handle_open_inventory(GameSession &session, dynamic_array<Item> available_items)
{
    static bool equipped_knife = false;
    static GameState prev_state = EXPLORING;
    static bool input_locked = true;

    if (session.current_state != INVENTORY)
    {
        prev_state = session.current_state;
        session.current_state = INVENTORY;
        input_locked = true;
    }

    static int item_selection = 0;
    int inv_length = length(session.player.inventory);

    // Keep item selection within bounds of current inventory size
    if (inv_length == 0)
    {
        item_selection = 0;
    }
    else if (item_selection >= inv_length)
    {
        item_selection = inv_length - 1;
    }

    draw_text("=== INVENTORY ===", COLOR_WHITE, 335, 180);

    if (inv_length == 0)
    {
        draw_text("Inventory is empty!", COLOR_YELLOW, 330, 260);
    }
    else
    {
        for (int i = 0; i < inv_length; i++)
        {
            color item_color = (i == item_selection) ? COLOR_YELLOW : COLOR_WHITE;

            // Special color highlighting for Knife / Locket
            if (session.player.inventory[i].name == "Knife")
                item_color = (i == item_selection) ? COLOR_PINK : COLOR_RED;
            else if (session.player.inventory[i].name == "Locket")
                item_color = (i == item_selection) ? COLOR_LIGHT_YELLOW : COLOR_YELLOW;

            draw_text(session.player.inventory[i].name, item_color, 320, 240 + (i * 30));
        }
    }

    draw_text("Press [Up/Down] to navigate | [Enter] Use | [ESC] Back", COLOR_GRAY, 210, 480);

    if (!key_down(RETURN_KEY))
        input_locked = false;

    if (inv_length > 0)
    {
        if (key_typed(DOWN_KEY) || key_typed(S_KEY))
        {
            item_selection = (item_selection + 1) % inv_length;
            play_sound_effect("select");
        }
        else if (key_typed(UP_KEY) || key_typed(W_KEY))
        {
            item_selection = (item_selection - 1 + inv_length) % inv_length;
            play_sound_effect("select");
        }
    }

    if (key_typed(ESCAPE_KEY))
    {
        play_sound_effect("select");
        session.current_state = prev_state;
    }

    if (!input_locked && key_typed(RETURN_KEY) && inv_length > 0)
    {
        Item selected_item = session.player.inventory[item_selection];

        if (selected_item.name == "Healing Potion" || selected_item.name == "Pie")
        {
            session.player.hp += selected_item.health;
            if (session.player.hp > session.player.max_hp)
                session.player.hp = session.player.max_hp;
            play_sound_effect("consume");
            remove(session.player.inventory, item_selection);
        }
        else if (selected_item.name == "Attack Up")
        {
            play_sound_effect("consume");
            session.player.damage += selected_item.attack;
            remove(session.player.inventory, item_selection);
        }
        else if (selected_item.name == "Knife" && !equipped_knife)
        {
            play_sound_effect("consume");
            session.player.damage += selected_item.attack;
            equipped_knife = true;
        }
        else if (selected_item.name == "Locket" && session.current_monster.is_boss)
        {
            play_sound_effect("locket");
            session.current_state = VICTORY;
            stop_music();
        }

        if (item_selection >= length(session.player.inventory) && item_selection > 0)
        {
            item_selection--;
        }
    }
}

void handle_monster_encounter(GameSession &session, dynamic_array<Item> available_items)
{
    static int action_timer = 0;
    static int total_attacks = 1;
    static int current_attack = 0;

    if (session.current_monster.is_boss)
        draw_text("=== BOSS ENCOUNTER ===", COLOR_RED, 310, 160);
    else
        draw_text("=== MONSTER ENCOUNTER ===", COLOR_RED, 295, 160);

    draw_text("Monster HP: " + to_string(session.current_monster.hp) + "/" + to_string(session.current_monster.max_hp), COLOR_WHITE, 335, 210);
    draw_health_bar(250, 235, 300, 18, session.current_monster.hp, session.current_monster.max_hp, COLOR_RED, COLOR_DARK_GRAY);

    if (session.encounter_phase == PLAYER_TURN)
    {
        draw_text("Your Turn: [F] Attack | [P] Open Inventory | [R] Run", COLOR_WHITE, 210, 310);

        if (key_typed(F_KEY))
        {
            play_sound_effect("select");
            session.encounter_phase = PLAYER_ATTACK_TIMING;
            action_timer = 60;
        }
        else if (key_typed(P_KEY))
        {
            handle_open_inventory(session, available_items);
        }
        else if (key_typed(R_KEY))
        {
            play_sound_effect("select");
            if (!session.current_monster.is_boss && session.run_attempts > 5)
            {
                session.player.encounters++;
                if (session.player.encounters == 10 && session.player.level == 0)
                {
                    play_sound_effect("locket");
                    add(session.player.inventory, available_items[4]);
                }
                session.encounter_phase = PLAYER_TURN;
                session.encounter_music_count = 0;
                if (find_item(session.player.inventory, available_items[3]) == -1)
                {
                    stop_music();
                    play_music("background");
                }
                session.run_attempts = 0;
                session.current_state = EXPLORING;
            }
            else
            {
                session.run_attempts++;
                session.encounter_phase = ENEMY_ATTACK_PHASE;
                action_timer = 90;
                total_attacks = rnd(1, 4);
                current_attack = 0;
            }
        }
    }
    else if (session.encounter_phase == PLAYER_ATTACK_TIMING)
    {
        action_timer -= 2;
        draw_text("Attacking! Press [F] in the green area!", COLOR_GREEN, 245, 300);

        int sweet_low = (session.difficulty == EASY) ? 15 : ((session.difficulty == HARD) ? 25 : 20);
        int sweet_high = (session.difficulty == EASY) ? 45 : ((session.difficulty == HARD) ? 35 : 40);

        draw_timing_bar(action_timer, 60, sweet_low, sweet_high, 250, 340, 300, 20);

        int dealt_damage = session.player.damage;

        if (key_typed(F_KEY))
        {
            if (action_timer > sweet_high || action_timer < sweet_low)
                dealt_damage = session.player.damage / 2;

            play_sound_effect("attack");
            session.current_monster.hp -= dealt_damage;

            if (session.current_monster.hp <= 0)
            {
                level_up(session.player, available_items);

                session.encounter_phase = PLAYER_TURN;
                if (session.current_monster.is_boss)
                {
                    stop_music();
                    session.current_state = VICTORY;
                }
                else
                {
                    session.encounter_music_count = 0;
                    session.run_attempts = 0;
                    session.current_state = LEVEL_UP_SCREEN;
                }
            }
            else
            {
                delay(400);
                session.encounter_phase = ENEMY_ATTACK_PHASE;
                action_timer = 90;
                total_attacks = rnd(1, 4);
                current_attack = 0;
            }
        }
        else if (action_timer <= 0)
        {
            session.current_monster.hp -= (session.player.damage / 2);

            if (session.current_monster.hp <= 0)
            {
                level_up(session.player, available_items);
                session.encounter_phase = PLAYER_TURN;
                if (session.current_monster.is_boss)
                {
                    stop_music();
                    session.current_state = VICTORY;
                }
                else
                {
                    session.run_attempts = 0;
                    session.current_state = LEVEL_UP_SCREEN;
                }
            }
            else
            {
                session.encounter_phase = ENEMY_ATTACK_PHASE;
                action_timer = 90;
                total_attacks = rnd(1, 4);
                current_attack = 0;
            }
        }
    }
    else if (session.encounter_phase == ENEMY_ATTACK_PHASE)
    {
        static int attack_speed = rnd(1, 3);
        action_timer -= attack_speed;

        draw_text("Enemy Combo (" + to_string(current_attack + 1) + "/" + to_string(total_attacks) + "): Press [SPACE]!", COLOR_YELLOW, 230, 270);
        draw_text("Enemy is attacking!", COLOR_YELLOW, 320, 300);

        int dodge_low = (session.difficulty == EASY) ? 20 : ((session.difficulty == HARD) ? 40 : 30);
        int dodge_high = (session.difficulty == EASY) ? 70 : ((session.difficulty == HARD) ? 55 : 60);

        draw_timing_bar(action_timer, 90, dodge_low, dodge_high, 250, 340, 300, 20);

        int base_dmg = session.current_monster.damage;

        if (key_typed(SPACE_KEY))
        {
            if (action_timer > dodge_high || action_timer < dodge_low)
            {
                int penalty_dmg = base_dmg + 2;
                session.player.hp -= penalty_dmg;
                play_sound_effect("damaged");
            }

            current_attack++;
            if (current_attack < total_attacks)
                action_timer = 90;
            else
                session.encounter_phase = PLAYER_TURN;
        }
        else if (action_timer <= 0)
        {
            play_sound_effect("damaged");
            int penalty_dmg = base_dmg + 4;
            session.player.hp -= penalty_dmg;

            current_attack++;
            if (current_attack < total_attacks)
                action_timer = 90;
            else
            {
                session.encounter_phase = PLAYER_TURN;
                attack_speed = rnd(1, 3);
            }
        }
    }
}

void handle_menu(GameSession &session)
{
    Item pie = read_item("Pie", 10, 0);
    if (key_typed(DOWN_KEY) || key_typed(S_KEY))
    {
        session.menu_selection = (session.menu_selection + 1) % 3;
        play_sound_effect("select");
    }
    else if (key_typed(UP_KEY) || key_typed(W_KEY))
    {
        session.menu_selection = (session.menu_selection - 1 + 3) % 3;
        play_sound_effect("select");
    }

    draw_text("=== DUNGEON EXPLORER ===", COLOR_WHITE, 300, 180);
    draw_text("Select Your Difficulty (Use Up/Down + Enter):", COLOR_WHITE, 230, 230);

    color easy_color = (session.menu_selection == 0) ? COLOR_YELLOW : COLOR_WHITE;
    color med_color = (session.menu_selection == 1) ? COLOR_YELLOW : COLOR_WHITE;
    color hard_color = (session.menu_selection == 2) ? COLOR_YELLOW : COLOR_WHITE;

    draw_text("Easy", easy_color, 380, 290);
    draw_text("Medium", med_color, 370, 330);
    draw_text("Hard", hard_color, 380, 370);

    if (key_typed(RETURN_KEY))
    {
        play_sound_effect("select");
        if (session.menu_selection == 0)
        {
            session.difficulty = EASY;
            add(session.player.inventory, pie);
        }
        else if (session.menu_selection == 1)
        {
            session.difficulty = MEDIUM;
            add(session.player.inventory, pie);
        }
        else if (session.menu_selection == 2)
        {
            session.difficulty = HARD;
        }
        session.current_state = EXPLORING;
    }
}

void handle_pause(GameSession &session, dynamic_array<Item> available_items)
{
    static int pause_selection = 0;

    color continue_color = (pause_selection == 0) ? COLOR_YELLOW : COLOR_WHITE;
    color inventory_color = (pause_selection == 1) ? COLOR_YELLOW : COLOR_WHITE;
    color quit_color = (pause_selection == 2) ? COLOR_YELLOW : COLOR_WHITE;

    draw_text("=== PAUSED ===", COLOR_WHITE, 340, 200);
    draw_text("Continue", continue_color, 360, 280);
    draw_text("Inventory", inventory_color, 355, 330);
    draw_text("Quit", quit_color, 375, 380);

    if (key_typed(DOWN_KEY) || key_typed(S_KEY))
    {
        pause_selection = (pause_selection + 1) % 3;
        play_sound_effect("select");
    }
    else if (key_typed(UP_KEY) || key_typed(W_KEY))
    {
        pause_selection = (pause_selection - 1 + 3) % 3;
        play_sound_effect("select");
    }

    if (key_typed(RETURN_KEY))
    {
        play_sound_effect("select");
        if (pause_selection == 0)
        {
            pause_selection = 0;
            session.current_state = EXPLORING;
        }
        else if (pause_selection == 1)
        {
            pause_selection = 0;
            handle_open_inventory(session, available_items);
        }
        else if (pause_selection == 2)
        {
            pause_selection = 0;
            session.current_state = DIFFICULTY_SELECT;
        }
    }
    else if (key_typed(ESCAPE_KEY))
    {
        play_sound_effect("select");
        pause_selection = 0;
        session.current_state = EXPLORING;
    }
}

void reset_game(GameSession &session)
{
    session.player = Player();
    clear(session.dungeon_rooms);
    generate_dungeon(session.dungeon_rooms);

    free_music(music_named("background"));
    load_music("background", "background.mp3");
    free_music(music_named("enemy"));
    load_music("enemy", "enemy.mp3");

    session.current_room_coord = {5, 5};
    session.background_music_count = 0;
    session.encounter_music_count = 0;
    session.encounter_phase = PLAYER_TURN;
    session.run_attempts = 0;
}

void handle_game_over(GameSession &session)
{
    static int try_again_choice = 0;

    draw_text("=== GAME OVER ===", COLOR_RED, 320, 200);
    draw_text("You died in the dungeon...", COLOR_WHITE, 310, 250);
    draw_text("Try again?", COLOR_WHITE, 360, 310);

    color yes_color = (try_again_choice == 0) ? COLOR_YELLOW : COLOR_WHITE;
    color no_color = (try_again_choice != 0) ? COLOR_YELLOW : COLOR_WHITE;

    draw_text("Yes", yes_color, 320, 360);
    draw_text("No", no_color, 450, 360);

    if (key_typed(D_KEY) || key_typed(RIGHT_KEY) || key_typed(A_KEY) || key_typed(LEFT_KEY))
    {
        play_sound_effect("select");
        try_again_choice = (try_again_choice == 0) ? 1 : 0;
    }
    else if (key_typed(RETURN_KEY))
    {
        play_sound_effect("death");
        if (try_again_choice == 0)
        {
            reset_game(session);
            session.current_state = DIFFICULTY_SELECT;
        }
        else
        {
            close_current_window();
        }
    }
}

void handle_game()
{
    GameSession session;

    Item healing_potion = read_item("Healing Potion", 20, 0);
    Item pie = read_item("Pie", 10, 0);
    Item attack_potion = read_item("Attack Up", 0, 5);
    Item knife = read_item("Knife", 0, 20);
    Item locket = read_item("Locket", 0, 0);

    dynamic_array<Item> available_items;
    add(available_items, healing_potion);
    add(available_items, pie);
    add(available_items, attack_potion);
    add(available_items, knife);
    add(available_items, locket);

    generate_dungeon(session.dungeon_rooms);
    open_window("Dungeon Explorer", 800, 600);

    while (!quit_requested())
    {
        process_events();
        clear_screen(COLOR_BLACK);

        if (session.player.hp < 1 && session.current_state != GAME_OVER && session.current_state != VICTORY && session.current_state != DIFFICULTY_SELECT && find_item(session.player.inventory, available_items[4]) == -1)
        {
            session.player.hp = 0;
            play_sound_effect("death");
            session.current_state = GAME_OVER;
            stop_music();
        }
        else if (session.player.hp < 1 && session.current_state != GAME_OVER && session.current_state != VICTORY && session.current_state != DIFFICULTY_SELECT && find_item(session.player.inventory, available_items[4]) != -1)
        {
            session.player.hp = 1;
            play_sound_effect("death");
            play_sound_effect("locket");
        }

        if (session.current_state == DIFFICULTY_SELECT)
        {
            handle_menu(session);
        }
        else if (session.current_state == EXPLORING)
        {
            if (session.background_music_count == 0)
            {
                if (!music_playing())
                    play_music("background");
                session.background_music_count = 1;
            }
            handle_exploration(session, available_items);
        }
        else if (session.current_state == MONSTER_ENCOUNTER)
        {
            if (session.encounter_music_count == 0)
            {
                if (session.current_monster.is_boss)
                {
                    pause_music();
                    play_sound_effect("encounter");
                    stop_music();
                    play_music("boss");

                    if (find_item(session.player.inventory, available_items[4]) != -1)
                        play_sound_effect("locket");
                }
                else
                {
                    if (find_item(session.player.inventory, available_items[3]) != -1)
                    {
                        play_sound_effect("encounter");
                        if (!music_playing())
                            play_music("serious");
                    }
                    else
                    {
                        pause_music();
                        play_sound_effect("encounter");
                        play_music("enemy");
                    }
                }
            }
            session.encounter_music_count++;
            handle_monster_encounter(session, available_items);
        }
        else if (session.current_state == INVENTORY)
        {
            handle_open_inventory(session, available_items);
        }
        else if (session.current_state == GAME_OVER)
        {
            handle_game_over(session);
        }
        else if (session.current_state == VICTORY)
        {
            draw_text("=== VICTORY! ===", COLOR_GREEN, 330, 220);
            draw_text("You conquered the dungeon!", COLOR_WHITE, 290, 270);
        }
        else if (session.current_state == LEVEL_UP_SCREEN)
        {
            draw_text("=== MONSTER DEFEATED ===", COLOR_GREEN, 290, 200);
            draw_text("Level up!", COLOR_WHITE, 360, 250);
            draw_text("Press [Enter] to continue exploring", COLOR_YELLOW, 250, 310);

            if (key_typed(RETURN_KEY))
            {
                play_sound_effect("select");
                if (find_item(session.player.inventory, available_items[3]) == -1)
                {
                    stop_music();
                    resume_music();
                }
                session.background_music_count = 0;
                session.current_state = EXPLORING;
            }
        }
        else if (session.current_state == PAUSED)
        {
            handle_pause(session, available_items);
        }

        if (session.current_state != DIFFICULTY_SELECT)
        {
            draw_text("Player HP:", COLOR_WHITE, 50, 20);
            draw_health_bar(135, 18, 150, 16, session.player.hp, session.player.max_hp, COLOR_GREEN, COLOR_DARK_GRAY);

            draw_text("LV: " + to_string(session.player.level), COLOR_WHITE, 520, 20);

            string diff_str = (session.difficulty == EASY) ? "EASY" : ((session.difficulty == HARD) ? "HARD" : "MEDIUM");
            draw_text("Diff: " + diff_str, COLOR_YELLOW, 650, 20);
        }

        refresh_screen(60);
    }
}

void handle_music()
{
    load_sound_effect("select", "select.mp3");
    load_sound_effect("encounter", "encounter.mp3");
    load_sound_effect("attack", "attack.mp3");
    load_sound_effect("death", "death.mp3");
    load_sound_effect("consume", "consume.mp3");
    load_sound_effect("locket", "locket.mp3");
    load_sound_effect("damaged", "damaged.mp3");
    load_music("background", "background.mp3");
    load_music("enemy", "enemy.mp3");
    load_music("boss", "boss.mp3");
}

int main()
{
    handle_music();
    handle_game();

    close_current_window();
    return 0;
}