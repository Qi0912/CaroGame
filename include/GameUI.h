#pragma once

#include <SFML/Graphics.hpp>
#include "Localization.h"
#include <string>
#include <vector>

class GameUI
{
public:
    enum class GameMode { PvP, PvAI };
    enum class Difficulty { Easy, Medium, Hard };

    struct SaveSlotInfo
    {
        int slot_number = 0;
        int moves_played = 0;
        int elapsed_seconds = 0;
        char next_player = 'X';
        GameMode mode = GameMode::PvP;
        Difficulty difficulty = Difficulty::Medium;
    };

    // Initialize board UI resources and state.
    static void initialize();

    // Start a new round while preserving the selected mode/difficulty.
    static void start_new_game();

    // Load one of the ten saved rounds. Returns false on failure.
    static bool load_game(int slot_number);

    // List the available saved games, ordered by slot number.
    static std::vector<SaveSlotInfo> list_saved_games();

    // Read the current board status message for menu error feedback.
    static std::string get_status_message();

    // Store the selection made on the New Game screen.
    static void set_game_mode(GameMode mode);
    static void set_difficulty(Difficulty difficulty);

    // Expose the current UI selections.
    static GameMode get_game_mode();
    static Difficulty get_difficulty();

    // Shared background-music controls used by the Home/Options screens.
    static bool is_music_available();
    static bool is_music_enabled();
    static void set_music_enabled(bool enabled);
    static float get_music_volume();
    static void set_music_volume(float volume);

    // Check if AI is currently calculating a move in the background.
    static bool is_ai_thinking();

    static Language get_language();
    static void set_language(Language lang);

    // Persistent settings management (stored in setting/settings.txt)
    static bool load_settings();
    static bool save_settings();

    // Frame update logic (processes background AI move completion).
    static void update();

    // Return true when main should switch back to Home.
    static bool handle_mouse_click(int mouse_x, int mouse_y);

    // Draw the board screen in the window.
    static void draw(sf::RenderWindow& window, const sf::Font& font);
};
