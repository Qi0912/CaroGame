#include <SFML/Graphics.hpp>
#include "GameUI.h"
#include <SFML/Audio.hpp>

#include "CaroBoard.h"
#include "AI_Player.h"
#include "Pair.h"
#include "Localization.h"

#include <iostream>
#include <fstream>
#include <string>
#include <cmath>
#include <filesystem>
#include <system_error>
#include <future>
#include <chrono>
#include <cstdint>
#include <iomanip>
#include <sstream>

// Search-metric functions are implemented in the existing AI_Player.cpp.
// Keep these declarations here to avoid introducing an additional header.
void AI_ResetSearchMetrics() noexcept;
std::uint64_t AI_GetCurrentNodeCount() noexcept;
double AI_GetLastElapsedMilliseconds() noexcept;

using namespace std;

// ======================================================
// 1. GAME CONFIGURATION (BACKEND 15 x 15)
// ======================================================

const int BOARD_SIZE = 15;

const float CELL_SIZE = 35.0f;
const float BOARD_X = 40.0f;
const float BOARD_Y = 120.0f;
const float BOARD_PIXEL_SIZE = BOARD_SIZE * CELL_SIZE; // 15 * 35 = 525 px

const unsigned int WINDOW_WIDTH = 1100;
const unsigned int WINDOW_HEIGHT = 760;

// Backend instance
static CaroBoard caro_board;

// Asynchronous AI calculation
static std::future<Pair<int, int>> ai_future;
static bool ai_thinking = false;

// Last completed AI search metrics. While searching, the UI displays a live
// elapsed timer and the node count published by AI_Player.cpp.
static std::chrono::steady_clock::time_point ai_search_started_at{};
static double last_ai_search_ms = 0.0;
static std::uint64_t last_ai_nodes = 0;
static bool has_ai_metrics = false;

// Winning line rendering & delay
static bool has_winning_line = false;
static int win_r1 = 0, win_c1 = 0, win_r2 = 0, win_c2 = 0;
static bool win_show_dialog = false;
static sf::Clock win_dialog_timer;
static int final_elapsed_seconds = 0;

// ======================================================
// 2. GAME UI STATE
// ======================================================

static bool show_exit_dialog = false;
static bool show_save_dialog = false;
static int last_saved_slot = 0;
static bool oldest_save_was_replaced = false;
static sf::Music music;
static bool music_available = false;
static bool music_on = false;
static float music_volume = 80.0f;
static sf::Clock game_clock;

static bool game_over = false;
static char winning_player = 0; // 'X', 'O', or 0 for a draw.
static int elapsed_time_offset_seconds = 0;
static GameUI::GameMode current_game_mode = GameUI::GameMode::PvP;
static GameUI::Difficulty current_difficulty = GameUI::Difficulty::Medium;

// ======================================================
// 3. COLORS
// ======================================================

const sf::Color BG_COLOR(10, 15, 29);
const sf::Color PANEL_COLOR(18, 27, 47);
const sf::Color PANEL_BORDER(48, 65, 96);

const sf::Color CELL_COLOR_1(22, 32, 53);
const sf::Color CELL_COLOR_2(25, 36, 58);
const sf::Color GRID_COLOR(48, 65, 95);

const sf::Color CYAN_COLOR(55, 222, 255);
const sf::Color PURPLE_COLOR(178, 132, 255);
const sf::Color EXIT_RED(255, 77, 94);

const sf::Color TEXT_COLOR(235, 242, 255);
const sf::Color MUTED_COLOR(143, 160, 190);

// ======================================================
// 4. MOVE HISTORY
// ======================================================

struct Move
{
    int row;
    int col;
    char player;
};

static Vector<Move> move_history;
static bool move_history_available = true;

// ======================================================
// 5. BUTTON POSITIONS
// ======================================================

const float SAVE_X = 625.0f;
const float SAVE_Y = 460.0f;

const float UNDO_X = 830.0f;
const float UNDO_Y = 460.0f;

const float MUSIC_X = 625.0f;
const float MUSIC_Y = 525.0f;

const float EXIT_X = 830.0f;
const float EXIT_Y = 525.0f;

const float BUTTON_W = 185.0f;
const float BUTTON_H = 48.0f;

// ======================================================
// 6. EXIT DIALOG POSITIONS
// ======================================================

const float DIALOG_X = 250.0f;
const float DIALOG_Y = 265.0f;
const float DIALOG_W = 600.0f;
const float DIALOG_H = 220.0f;

const float CANCEL_X = 290.0f;
const float CANCEL_Y = 410.0f;
const float CANCEL_W = 170.0f;
const float CANCEL_H = 45.0f;

const float CONFIRM_X = 485.0f;
const float CONFIRM_Y = 410.0f;
const float CONFIRM_W = 325.0f;
const float CONFIRM_H = 45.0f;

// ======================================================
// 6A. SAVE SUCCESS DIALOG POSITIONS
// ======================================================

const float SAVE_DIALOG_X = 240.0f;
const float SAVE_DIALOG_Y = 238.0f;
const float SAVE_DIALOG_W = 620.0f;
const float SAVE_DIALOG_H = 285.0f;

const float SAVE_CONTINUE_X = 290.0f;
const float SAVE_CONTINUE_Y = 430.0f;
const float SAVE_CONTINUE_W = 210.0f;
const float SAVE_CONTINUE_H = 46.0f;

const float SAVE_EXIT_X = 535.0f;
const float SAVE_EXIT_Y = 430.0f;
const float SAVE_EXIT_W = 270.0f;
const float SAVE_EXIT_H = 46.0f;

// ======================================================
// 6B. WIN / DRAW DIALOG POSITIONS
// ======================================================

const float RESULT_DIALOG_X = 250.0f;
const float RESULT_DIALOG_Y = 240.0f;
const float RESULT_DIALOG_W = 600.0f;
const float RESULT_DIALOG_H = 270.0f;

const float PLAY_AGAIN_X = 285.0f;
const float PLAY_AGAIN_Y = 435.0f;
const float PLAY_AGAIN_W = 230.0f;
const float PLAY_AGAIN_H = 46.0f;

const float RESULT_HOME_X = 540.0f;
const float RESULT_HOME_Y = 435.0f;
const float RESULT_HOME_W = 270.0f;
const float RESULT_HOME_H = 46.0f;

// ======================================================
// 7. TEXT HELPER
// ======================================================

static void draw_text(
    sf::RenderWindow& window,
    const sf::Font& font,
    const sf::String& content,
    unsigned int size,
    sf::Vector2f position,
    sf::Color color
)
{
    sf::Text text(font, content, size);
    text.setPosition(position);
    text.setFillColor(color);
    window.draw(text);
}

static void draw_text(
    sf::RenderWindow& window,
    const sf::Font& font,
    const std::string& content,
    unsigned int size,
    sf::Vector2f position,
    sf::Color color
)
{
    draw_text(window, font, to_sf(content), size, position, color);
}

static void draw_text(
    sf::RenderWindow& window,
    const sf::Font& font,
    const char* content,
    unsigned int size,
    sf::Vector2f position,
    sf::Color color
)
{
    draw_text(window, font, to_sf(content), size, position, color);
}

// ======================================================
// AI SEARCH METRICS HELPERS
// ======================================================

static std::string format_node_count(std::uint64_t value)
{
    std::string result = std::to_string(value);
    for (int position = static_cast<int>(result.size()) - 3;
         position > 0; position -= 3)
    {
        result.insert(static_cast<std::size_t>(position), ",");
    }
    return result;
}

static std::string format_ai_elapsed(double milliseconds)
{
    std::ostringstream output;
    output << std::fixed << std::setprecision(2) << milliseconds << " ms";
    return output.str();
}

static void draw_ai_metrics(
    sf::RenderWindow& window,
    const sf::Font& font,
    bool is_thinking,
    bool has_metrics,
    double elapsed_ms,
    std::uint64_t node_count
)
{
    // Bottom-right corner, below the existing control panel.
    constexpr float CARD_X = 800.0f;
    constexpr float CARD_Y = 654.0f;
    constexpr float CARD_W = 275.0f;
    constexpr float CARD_H = 88.0f;

    sf::RectangleShape card({CARD_W, CARD_H});
    card.setPosition({CARD_X, CARD_Y});
    card.setFillColor(PANEL_COLOR);
    card.setOutlineThickness(1.0f);
    card.setOutlineColor(PANEL_BORDER);
    window.draw(card);

    draw_text(
        window, font, Loc::tr("AI SEARCH", "THỐNG KÊ AI"),
        13, {CARD_X + 14.0f, CARD_Y + 7.0f}, CYAN_COLOR
    );

    if (is_thinking)
    {
        draw_text(
            window, font, Loc::tr("RUNNING", "ĐANG TÍNH"),
            11, {CARD_X + 199.0f, CARD_Y + 9.0f}, PURPLE_COLOR
        );
    }

    draw_text(
        window, font, "TIME",
        12, {CARD_X + 14.0f, CARD_Y + 31.0f}, MUTED_COLOR
    );
    draw_text(
        window, font,
        has_metrics ? format_ai_elapsed(elapsed_ms) : "--",
        15, {CARD_X + 83.0f, CARD_Y + 28.0f}, TEXT_COLOR
    );

    draw_text(
        window, font, "NODES",
        12, {CARD_X + 14.0f, CARD_Y + 57.0f}, MUTED_COLOR
    );
    draw_text(
        window, font,
        has_metrics ? format_node_count(node_count) : "--",
        15, {CARD_X + 83.0f, CARD_Y + 54.0f}, TEXT_COLOR
    );
}

// ======================================================
// 8. BUTTON HELPER
// ======================================================

static bool point_in_rect(
    int mouse_x,
    int mouse_y,
    float x,
    float y,
    float width,
    float height
)
{
    return mouse_x >= x &&
           mouse_x < x + width &&
           mouse_y >= y &&
           mouse_y < y + height;
}

static void draw_button(
    sf::RenderWindow& window,
    const sf::Font& font,
    const sf::String& label,
    float x,
    float y,
    float width,
    float height,
    sf::Color accent
)
{
    sf::RectangleShape button({width, height});
    button.setPosition({x, y});
    button.setFillColor(sf::Color(27, 39, 63));
    button.setOutlineThickness(1.8f);
    button.setOutlineColor(accent);
    window.draw(button);

    sf::Text text(font, label, 15);
    text.setFillColor(TEXT_COLOR);
    sf::FloatRect bounds = text.getLocalBounds();
    text.setOrigin({
        bounds.position.x + bounds.size.x / 2.0f,
        bounds.position.y + bounds.size.y / 2.0f
    });
    text.setPosition({
        x + width / 2.0f,
        y + height / 2.0f
    });
    window.draw(text);
}

static void draw_button(
    sf::RenderWindow& window,
    const sf::Font& font,
    const std::string& label,
    float x,
    float y,
    float width,
    float height,
    sf::Color accent
)
{
    draw_button(window, font, to_sf(label), x, y, width, height, accent);
}

static void draw_button(
    sf::RenderWindow& window,
    const sf::Font& font,
    const char* label,
    float x,
    float y,
    float width,
    float height,
    sf::Color accent
)
{
    draw_button(window, font, to_sf(label), x, y, width, height, accent);
}

// ======================================================
// 9. DRAW THE 15 x 15 BOARD
// ======================================================

static void draw_board(sf::RenderWindow& window)
{
    // Board shadow
    sf::RectangleShape shadow({
        BOARD_PIXEL_SIZE + 12.0f,
        BOARD_PIXEL_SIZE + 12.0f
    });
    shadow.setPosition({
        BOARD_X - 6.0f,
        BOARD_Y + 5.0f
    });
    shadow.setFillColor(sf::Color(5, 8, 17));
    window.draw(shadow);

    // Draw square cells
    for (int row = 0; row < BOARD_SIZE; row++)
    {
        for (int col = 0; col < BOARD_SIZE; col++)
        {
            sf::RectangleShape cell({
                CELL_SIZE - 1.0f,
                CELL_SIZE - 1.0f
            });
            cell.setPosition({
                BOARD_X + col * CELL_SIZE,
                BOARD_Y + row * CELL_SIZE
            });

            if ((row + col) % 2 == 0)
            {
                cell.setFillColor(CELL_COLOR_1);
            }
            else
            {
                cell.setFillColor(CELL_COLOR_2);
            }

            window.draw(cell);
        }
    }

    // Vertical grid lines
    for (int col = 0; col <= BOARD_SIZE; col++)
    {
        float x = BOARD_X + col * CELL_SIZE;
        sf::RectangleShape line({
            1.2f,
            BOARD_PIXEL_SIZE
        });
        line.setPosition({x - 0.6f, BOARD_Y});
        line.setFillColor(GRID_COLOR);
        window.draw(line);
    }

    // Horizontal grid lines
    for (int row = 0; row <= BOARD_SIZE; row++)
    {
        float y = BOARD_Y + row * CELL_SIZE;
        sf::RectangleShape line({
            BOARD_PIXEL_SIZE,
            1.2f
        });
        line.setPosition({BOARD_X, y - 0.6f});
        line.setFillColor(GRID_COLOR);
        window.draw(line);
    }

    // Outer border
    sf::RectangleShape border({
        BOARD_PIXEL_SIZE,
        BOARD_PIXEL_SIZE
    });
    border.setPosition({BOARD_X, BOARD_Y});
    border.setFillColor(sf::Color::Transparent);
    border.setOutlineThickness(2.0f);
    border.setOutlineColor(sf::Color(85, 112, 158));
    window.draw(border);
}

// ======================================================
// 10. DRAW PLAYER X
// ======================================================

static void draw_x(
    sf::RenderWindow& window,
    float center_x,
    float center_y
)
{
    const float length = 23.0f;
    const float thickness = 5.5f;
    const float radius = thickness / 2.0f;
    const float pi = 3.14159265f;

    for (int i = 0; i < 2; i++)
    {
        float angle = (i == 0) ? 45.0f : -45.0f;
        float radians = angle * pi / 180.0f;

        sf::RectangleShape stroke({
            length,
            thickness
        });
        stroke.setOrigin({
            length / 2.0f,
            thickness / 2.0f
        });
        stroke.setPosition({center_x, center_y});
        stroke.setRotation(sf::degrees(angle));
        stroke.setFillColor(CYAN_COLOR);
        window.draw(stroke);

        float dx = length / 2.0f * cos(radians);
        float dy = length / 2.0f * sin(radians);

        for (int sign = -1; sign <= 1; sign += 2)
        {
            sf::CircleShape cap(radius);
            cap.setOrigin({radius, radius});
            cap.setPosition({
                center_x + sign * dx,
                center_y + sign * dy
            });
            cap.setFillColor(CYAN_COLOR);
            window.draw(cap);
        }
    }
}

// ======================================================
// 11. DRAW PLAYER O
// ======================================================

static void draw_o(
    sf::RenderWindow& window,
    float center_x,
    float center_y
)
{
    sf::CircleShape ring(8.0f);
    ring.setOrigin({8.0f, 8.0f});
    ring.setPosition({center_x, center_y});
    ring.setFillColor(sf::Color::Transparent);
    ring.setOutlineThickness(5.0f);
    ring.setOutlineColor(PURPLE_COLOR);
    window.draw(ring);
}

// ======================================================
// 12. DRAW ALL PIECES (FROM CAROBOARD)
// ======================================================

static void draw_pieces(sf::RenderWindow& window)
{
    for (int row = 0; row < BOARD_SIZE; row++)
    {
        for (int col = 0; col < BOARD_SIZE; col++)
        {
            float center_x = BOARD_X + (col + 0.5f) * CELL_SIZE;
            float center_y = BOARD_Y + (row + 0.5f) * CELL_SIZE;

            char cell_value = caro_board.getCell(row, col);
            if (cell_value == 'X')
            {
                draw_x(window, center_x, center_y);
            }
            else if (cell_value == 'O')
            {
                draw_o(window, center_x, center_y);
            }
        }
    }
}

// ======================================================
// 12B. DRAW WINNING LINE
// ======================================================

static void draw_winning_line(sf::RenderWindow& window)
{
    if (!has_winning_line) return;

    float x1 = BOARD_X + (win_c1 + 0.5f) * CELL_SIZE;
    float y1 = BOARD_Y + (win_r1 + 0.5f) * CELL_SIZE;
    float x2 = BOARD_X + (win_c2 + 0.5f) * CELL_SIZE;
    float y2 = BOARD_Y + (win_r2 + 0.5f) * CELL_SIZE;

    float dx = x2 - x1;
    float dy = y2 - y1;
    float length = std::hypot(dx, dy);
    float angle = std::atan2(dy, dx) * 180.f / 3.14159265f;

    float extended_length = length + 24.0f;
    float center_x = (x1 + x2) / 2.0f;
    float center_y = (y1 + y2) / 2.0f;

    const float thickness = 8.0f;

    // Outer glow / border
    sf::RectangleShape glow_line({extended_length + 4.0f, thickness + 4.0f});
    glow_line.setOrigin({(extended_length + 4.0f) / 2.0f, (thickness + 4.0f) / 2.0f});
    glow_line.setPosition({center_x, center_y});
    glow_line.setRotation(sf::degrees(angle));
    glow_line.setFillColor(sf::Color(255, 120, 0, 200));
    window.draw(glow_line);

    // Inner bright line
    sf::RectangleShape line({extended_length, thickness});
    line.setOrigin({extended_length / 2.0f, thickness / 2.0f});
    line.setPosition({center_x, center_y});
    line.setRotation(sf::degrees(angle));
    line.setFillColor(sf::Color(255, 230, 40));
    window.draw(line);

    // Rounded caps
    float cap_radius = (thickness + 4.0f) / 2.0f;
    float cap_dx = (extended_length / 2.0f) * std::cos(angle * 3.14159265f / 180.f);
    float cap_dy = (extended_length / 2.0f) * std::sin(angle * 3.14159265f / 180.f);

    sf::CircleShape cap1(cap_radius);
    cap1.setOrigin({cap_radius, cap_radius});
    cap1.setPosition({center_x - cap_dx, center_y - cap_dy});
    cap1.setFillColor(sf::Color(255, 230, 40));
    window.draw(cap1);

    sf::CircleShape cap2(cap_radius);
    cap2.setOrigin({cap_radius, cap_radius});
    cap2.setPosition({center_x + cap_dx, center_y + cap_dy});
    cap2.setFillColor(sf::Color(255, 230, 40));
    window.draw(cap2);
}

// ======================================================
// 13. FORMAT GAME TIME
// ======================================================

static string format_time(int total_seconds)
{
    int minutes = total_seconds / 60;
    int seconds = total_seconds % 60;

    string min_text = (minutes < 10 ? "0" : "") + to_string(minutes);
    string sec_text = (seconds < 10 ? "0" : "") + to_string(seconds);

    return min_text + ":" + sec_text;
}

// ======================================================
// 14. SAVE / LOAD GAME (15 x 15)
// ======================================================

static int get_elapsed_seconds()
{
    if (game_over && final_elapsed_seconds > 0)
    {
        return final_elapsed_seconds;
    }

    return elapsed_time_offset_seconds + static_cast<int>(
        game_clock.getElapsedTime().asSeconds()
    );
}

static string save_filename_for_slot(int slot_number)
{
    string number = (slot_number < 10 ? "0" : "") + to_string(slot_number);
    return "save_game/caro_save_" + number + ".txt";
}

static bool file_exists(const string& path)
{
    ifstream file(path, ios::binary);
    return file.good();
}

static string filename_for_loading_slot(int slot_number)
{
    const string slot_filename = save_filename_for_slot(slot_number);
    if (file_exists(slot_filename))
    {
        return slot_filename;
    }

    // Fallback to legacy root files if any exist
    string number = (slot_number < 10 ? "0" : "") + to_string(slot_number);
    string root_filename = "caro_save_" + number + ".txt";
    if (file_exists(root_filename))
    {
        return root_filename;
    }

    if (slot_number == 1 && file_exists("savegame.txt"))
    {
        return "savegame.txt";
    }

    return slot_filename;
}

static bool slot_exists(int slot_number)
{
    string number = (slot_number < 10 ? "0" : "") + to_string(slot_number);
    return file_exists(save_filename_for_slot(slot_number)) ||
           file_exists("caro_save_" + number + ".txt") ||
           (slot_number == 1 && file_exists("savegame.txt"));
}

static bool read_save_metadata(
    const string& filename,
    int slot_number,
    GameUI::SaveSlotInfo& info)
{
    ifstream file(filename);
    if (!file.is_open())
    {
        return false;
    }

    string version;
    int saved_board_size = 0;
    char next_player = 'X';
    int moves_played = 0;
    int elapsed_seconds = 0;
    int mode_value = static_cast<int>(GameUI::GameMode::PvP);
    int difficulty_value = static_cast<int>(GameUI::Difficulty::Medium);

    if (!(file >> version >> saved_board_size >> next_player >> moves_played >> elapsed_seconds))
    {
        return false;
    }

    if (version != "CARO_SAVE_V1" &&
        version != "CARO_SAVE_V2" &&
        version != "CARO_SAVE_V3")
    {
        return false;
    }

    if (saved_board_size != BOARD_SIZE ||
        (next_player != 'X' && next_player != 'O') ||
        moves_played < 0 || moves_played > BOARD_SIZE * BOARD_SIZE ||
        elapsed_seconds < 0)
    {
        return false;
    }

    if (version == "CARO_SAVE_V2" || version == "CARO_SAVE_V3")
    {
        if (!(file >> mode_value >> difficulty_value))
        {
            return false;
        }

        if ((mode_value != static_cast<int>(GameUI::GameMode::PvP) &&
             mode_value != static_cast<int>(GameUI::GameMode::PvAI)) ||
            difficulty_value < static_cast<int>(GameUI::Difficulty::Easy) ||
            difficulty_value > static_cast<int>(GameUI::Difficulty::Hard))
        {
            return false;
        }
    }

    if (next_player != ((moves_played % 2 == 0) ? 'X' : 'O'))
    {
        return false;
    }

    info.slot_number = slot_number;
    info.moves_played = moves_played;
    info.elapsed_seconds = elapsed_seconds;
    info.next_player = next_player;
    info.mode = static_cast<GameUI::GameMode>(mode_value);
    info.difficulty = static_cast<GameUI::Difficulty>(difficulty_value);
    return true;
}

static bool save_game_to_file(const string& filename, int elapsed_seconds)
{
    std::error_code ec;
    std::filesystem::create_directories("save_game", ec);

    ofstream file(filename, ios::trunc);
    if (!file.is_open())
    {
        return false;
    }

    file << "CARO_SAVE_V3\n";
    file << BOARD_SIZE << '\n';
    file << caro_board.CheckTurn() << '\n';
    file << caro_board.getCount() << '\n';
    file << elapsed_seconds << '\n';
    file << static_cast<int>(current_game_mode) << '\n';
    file << static_cast<int>(current_difficulty) << '\n';

    for (int row = 0; row < BOARD_SIZE; ++row)
    {
        for (int col = 0; col < BOARD_SIZE; ++col)
        {
            char piece = caro_board.getCell(row, col);
            file << (piece == ' ' ? '.' : piece);
        }
        file << '\n';
    }

    file << (move_history_available ? 1 : 0) << '\n';
    file << (move_history_available ? move_history.size() : 0) << '\n';
    if (move_history_available)
    {
        for (const Move& move : move_history)
        {
            file << move.row << ' ' << move.col << ' ' << move.player << '\n';
        }
    }

    file.close();
    return !file.fail();
}

static bool save_current_game(int elapsed_seconds, int& saved_slot, bool& replaced_oldest)
{
    saved_slot = 0;
    replaced_oldest = false;

    for (int slot = 1; slot <= 10; ++slot)
    {
        if (!slot_exists(slot))
        {
            saved_slot = slot;
            break;
        }
    }

    if (saved_slot == 0)
    {
        replaced_oldest = true;
        saved_slot = 1;
        auto oldest_time = filesystem::file_time_type::max();

        for (int slot = 1; slot <= 10; ++slot)
        {
            string path = filename_for_loading_slot(slot);
            error_code error;
            const auto modified = filesystem::last_write_time(path, error);
            if (!error && modified < oldest_time)
            {
                oldest_time = modified;
                saved_slot = slot;
            }
        }
    }

    return save_game_to_file(save_filename_for_slot(saved_slot), elapsed_seconds);
}

static bool load_game_from_file(const string& filename)
{
    ifstream file(filename);
    if (!file.is_open())
    {
        return false;
    }

    string version;
    int loaded_board_size = 0;
    char loaded_current_player = 'X';
    int loaded_move_count = 0;
    int loaded_elapsed_seconds = 0;
    int loaded_mode = static_cast<int>(GameUI::GameMode::PvP);
    int loaded_difficulty = static_cast<int>(GameUI::Difficulty::Medium);

    if (!(file >> version >> loaded_board_size >> loaded_current_player
               >> loaded_move_count >> loaded_elapsed_seconds))
    {
        return false;
    }

    const bool is_v3 = (version == "CARO_SAVE_V3");
    const bool is_v2 = (version == "CARO_SAVE_V2");
    const bool is_v1 = (version == "CARO_SAVE_V1");
    if (!is_v1 && !is_v2 && !is_v3)
    {
        return false;
    }

    if (loaded_board_size != BOARD_SIZE ||
        (loaded_current_player != 'X' && loaded_current_player != 'O') ||
        loaded_move_count < 0 || loaded_move_count > BOARD_SIZE * BOARD_SIZE ||
        loaded_elapsed_seconds < 0)
    {
        return false;
    }

    if (is_v2 || is_v3)
    {
        if (!(file >> loaded_mode >> loaded_difficulty) ||
            (loaded_mode != static_cast<int>(GameUI::GameMode::PvP) &&
             loaded_mode != static_cast<int>(GameUI::GameMode::PvAI)) ||
            loaded_difficulty < static_cast<int>(GameUI::Difficulty::Easy) ||
            loaded_difficulty > static_cast<int>(GameUI::Difficulty::Hard))
        {
            return false;
        }
    }

    char loaded_board[BOARD_SIZE][BOARD_SIZE] = {};
    int pieces_on_board = 0;
    for (int row = 0; row < BOARD_SIZE; ++row)
    {
        string row_text;
        if (!(file >> row_text) || static_cast<int>(row_text.size()) != BOARD_SIZE)
        {
            return false;
        }

        for (int col = 0; col < BOARD_SIZE; ++col)
        {
            const char value = row_text[static_cast<size_t>(col)];
            if (value == '.')
            {
                loaded_board[row][col] = ' ';
            }
            else if (value == 'X' || value == 'O')
            {
                loaded_board[row][col] = value;
                ++pieces_on_board;
            }
            else
            {
                return false;
            }
        }
    }

    if (pieces_on_board != loaded_move_count)
    {
        return false;
    }

    Vector<Move> loaded_history;
    bool history_is_available = true;

    if (is_v2 || is_v3)
    {
        int history_available_flag = 0;
        size_t history_count = 0;
        if (!(file >> history_available_flag >> history_count) ||
            (history_available_flag != 0 && history_available_flag != 1))
        {
            return false;
        }

        history_is_available = (history_available_flag == 1);
        if ((history_is_available && history_count != static_cast<size_t>(loaded_move_count)) ||
            (!history_is_available && history_count != 0))
        {
            return false;
        }

        if (history_is_available)
        {
            char replayed_board[BOARD_SIZE][BOARD_SIZE] = {};
            for (size_t i = 0; i < history_count; ++i)
            {
                int row = -1;
                int col = -1;
                char player = 0;
                if (!(file >> row >> col >> player) ||
                    row < 0 || row >= BOARD_SIZE ||
                    col < 0 || col >= BOARD_SIZE ||
                    (player != 'X' && player != 'O') ||
                    replayed_board[row][col] != 0)
                {
                    return false;
                }

                const char expected_player = (i % 2 == 0) ? 'X' : 'O';
                if (player != expected_player || loaded_board[row][col] != player)
                {
                    return false;
                }

                replayed_board[row][col] = player;
                loaded_history.push_back({row, col, player});
            }

            for (int row = 0; row < BOARD_SIZE; ++row)
            {
                for (int col = 0; col < BOARD_SIZE; ++col)
                {
                    char expected_char = replayed_board[row][col] == 0 ? ' ' : replayed_board[row][col];
                    if (expected_char != loaded_board[row][col])
                    {
                        return false;
                    }
                }
            }
        }
    }
    else
    {
        history_is_available = false;
    }

    const char expected_current_player = (loaded_move_count % 2 == 0) ? 'X' : 'O';
    if (loaded_current_player != expected_current_player)
    {
        return false;
    }

    // Apply state to backend CaroBoard
    caro_board.resetBoard();
    if (history_is_available)
    {
        for (const Move& move : loaded_history)
        {
            caro_board.MakeMove(move.row, move.col);
        }
    }
    else
    {
        for (int row = 0; row < BOARD_SIZE; ++row)
        {
            for (int col = 0; col < BOARD_SIZE; ++col)
            {
                if (loaded_board[row][col] != ' ')
                {
                    caro_board.setCell(row, col, loaded_board[row][col]);
                }
            }
        }
    }

    ai_thinking = false;
    last_ai_search_ms = 0.0;
    last_ai_nodes = 0;
    has_ai_metrics = false;
    has_winning_line = false;
    win_show_dialog = false;
    final_elapsed_seconds = 0;
    move_history = loaded_history;
    move_history_available = history_is_available;
    current_game_mode = static_cast<GameUI::GameMode>(loaded_mode);
    current_difficulty = static_cast<GameUI::Difficulty>(loaded_difficulty);
    game_over = false;
    winning_player = 0;
    show_exit_dialog = false;
    show_save_dialog = false;
    elapsed_time_offset_seconds = loaded_elapsed_seconds;
    game_clock.restart();

    return true;
}

// ======================================================
// 15. UNDO LAST MOVE
// ======================================================

static void undo_move()
{
    if (ai_thinking)
    {
        return;
    }

    if (!move_history_available || move_history.empty())
    {
        return;
    }

    if (current_game_mode == GameUI::GameMode::PvAI)
    {
        // PvAI mode: undo AI's move and player's move
        if (!move_history.empty() && move_history.back().player == 'O')
        {
            Move ai_move = move_history.back();
            move_history.pop_back();
            caro_board.UndoMove(ai_move.row, ai_move.col);
        }

        if (!move_history.empty() && move_history.back().player == 'X')
        {
            Move player_move = move_history.back();
            move_history.pop_back();
            caro_board.UndoMove(player_move.row, player_move.col);
        }

        game_over = false;
        winning_player = 0;
        has_winning_line = false;
        win_show_dialog = false;
    }
    else
    {
        // PvP mode: undo 1 move
        Move last_move = move_history.back();
        move_history.pop_back();
        caro_board.UndoMove(last_move.row, last_move.col);

        game_over = false;
        winning_player = 0;
        has_winning_line = false;
        win_show_dialog = false;
    }
}

// ======================================================
// 16. RESET CURRENT GAME
// ======================================================

static void reset_game()
{
    ai_thinking = false;
    last_ai_search_ms = 0.0;
    last_ai_nodes = 0;
    has_ai_metrics = false;
    caro_board.resetBoard();
    move_history.clear();
    move_history_available = true;
    game_over = false;
    winning_player = 0;
    has_winning_line = false;
    win_show_dialog = false;
    final_elapsed_seconds = 0;
    elapsed_time_offset_seconds = 0;
}

// ======================================================
// 16B. RESULT DIALOG STRINGS
// ======================================================

static sf::String get_result_title()
{
    if (winning_player == 0)
    {
        return Loc::tr("DRAW GAME!", "VÁN CỜ HÒA!");
    }

    if (current_game_mode == GameUI::GameMode::PvAI)
    {
        return (winning_player == 'O')
            ? Loc::tr("AI WINS!", "AI CHIẾN THẮNG!")
            : Loc::tr("YOU WIN!", "BẠN ĐÃ THẮNG!");
    }

    if (winning_player == 'X')
    {
        return Loc::tr("PLAYER X WINS!", "NGƯỜI CHƠI X THẮNG!");
    }

    return Loc::tr("PLAYER O WINS!", "NGƯỜI CHƠI O THẮNG!");
}

// ======================================================
// 17. HANDLE GAME INPUT
// ======================================================

static void handle_game_click(
    int mouse_x,
    int mouse_y,
    sf::Music& music,
    bool music_available,
    bool& music_on,
    bool& show_exit_dialog
)
{
    // SAVE GAME
    if (point_in_rect(
            mouse_x, mouse_y,
            SAVE_X, SAVE_Y, BUTTON_W, BUTTON_H))
    {
        oldest_save_was_replaced = false;
        if (save_current_game(get_elapsed_seconds(), last_saved_slot, oldest_save_was_replaced))
        {
            show_save_dialog = true;
        }
        return;
    }

    // UNDO MOVE
    if (point_in_rect(
            mouse_x, mouse_y,
            UNDO_X, UNDO_Y, BUTTON_W, BUTTON_H))
    {
        undo_move();
        return;
    }

    // MUSIC ON / OFF
    if (point_in_rect(
            mouse_x, mouse_y,
            MUSIC_X, MUSIC_Y, BUTTON_W, BUTTON_H))
    {
        if (!music_available)
        {
            return;
        }

        music_on = !music_on;
        if (music_on)
        {
            music.play();
        }
        else
        {
            music.pause();
        }

        GameUI::save_settings();
        return;
    }

    // EXIT BUTTON
    if (point_in_rect(
            mouse_x, mouse_y,
            EXIT_X, EXIT_Y, BUTTON_W, BUTTON_H))
    {
        show_exit_dialog = true;
        return;
    }

    // Do not accept board clicks while AI is calculating or after game is over
    if (ai_thinking || game_over)
    {
        return;
    }

    // Ignore clicks outside the 15x15 board
    if (mouse_x < BOARD_X ||
        mouse_y < BOARD_Y ||
        mouse_x >= BOARD_X + BOARD_PIXEL_SIZE ||
        mouse_y >= BOARD_Y + BOARD_PIXEL_SIZE)
    {
        return;
    }

    // Convert mouse coordinates into cell index
    int col = static_cast<int>((mouse_x - BOARD_X) / CELL_SIZE);
    int row = static_cast<int>((mouse_y - BOARD_Y) / CELL_SIZE);

    if (row < 0 || row >= BOARD_SIZE || col < 0 || col >= BOARD_SIZE)
    {
        return;
    }

    // Cell already occupied
    if (caro_board.getCell(row, col) != ' ')
    {
        return;
    }

    // Player move (Player X in PvAI or current turn in PvP)
    char played_player = caro_board.CheckTurn();
    caro_board.MakeMove(row, col);

    if (move_history_available)
    {
        move_history.push_back({row, col, played_player});
    }

    // Check winner using backend CaroBoard logic
    int win_status = caro_board.CheckWin(row, col);
    if (win_status != 0)
    {
        game_over = true;
        winning_player = (win_status == 1 ? 'X' : 'O');
        final_elapsed_seconds = get_elapsed_seconds();
        if (caro_board.GetWinningLine(row, col, win_r1, win_c1, win_r2, win_c2))
        {
            has_winning_line = true;
            win_show_dialog = false;
            win_dialog_timer.restart();
        }
        else
        {
            has_winning_line = false;
            win_show_dialog = true;
        }
        return;
    }

    // Check draw
    if (caro_board.getCount() >= BOARD_SIZE * BOARD_SIZE)
    {
        game_over = true;
        winning_player = 0;
        has_winning_line = false;
        win_show_dialog = true;
        final_elapsed_seconds = get_elapsed_seconds();
        return;
    }

    // ASYNC AI MOVE LOGIC (Only in PvAI mode)
    if (current_game_mode == GameUI::GameMode::PvAI)
    {
        ai_thinking = true;

        int depth = 4;
        switch (current_difficulty)
        {
        case GameUI::Difficulty::Easy:
            depth = 2;
            break;
        case GameUI::Difficulty::Medium:
            depth = 4;
            break;
        case GameUI::Difficulty::Hard:
            depth = 6;
            break;
        }

        CaroBoard board_snapshot = caro_board;
        AI_ResetSearchMetrics();
        last_ai_search_ms = 0.0;
        last_ai_nodes = 0;
        has_ai_metrics = true;
        ai_search_started_at = std::chrono::steady_clock::now();

        ai_future = std::async(std::launch::async, [board_snapshot, depth]() mutable {
            AI_Player worker_ai;
            worker_ai.setMaxDepth(depth);
            return worker_ai.FindMove(board_snapshot);
        });
    }
}

// ======================================================
// 18. DRAW INFORMATION PANEL (STATUS BOX REMOVED)
// ======================================================

static void draw_info_panel(
    sf::RenderWindow& window,
    const sf::Font& font,
    int elapsed_seconds,
    bool music_on
)
{
    // Main panel
    sf::RectangleShape panel({455.0f, 500.0f});
    panel.setPosition({600.0f, 110.0f});
    panel.setFillColor(PANEL_COLOR);
    panel.setOutlineThickness(1.0f);
    panel.setOutlineColor(PANEL_BORDER);
    window.draw(panel);

    // Panel title
    draw_text(
        window, font, Loc::tr("GAME CONTROL", "BẢNG ĐIỀU KHIỂN"),
        24, {625.0f, 128.0f}, CYAN_COLOR
    );

    // Separator
    sf::RectangleShape separator({393.0f, 1.0f});
    separator.setPosition({625.0f, 165.0f});
    separator.setFillColor(PANEL_BORDER);
    window.draw(separator);

    // Game timer card
    sf::RectangleShape timer_card({393.0f, 78.0f});
    timer_card.setPosition({625.0f, 185.0f});
    timer_card.setFillColor(sf::Color(24, 36, 59));
    timer_card.setOutlineThickness(1.0f);
    timer_card.setOutlineColor(PANEL_BORDER);
    window.draw(timer_card);

    draw_text(
        window, font, Loc::tr("GAME TIME", "THỜI GIAN"),
        13, {642.0f, 196.0f}, MUTED_COLOR
    );

    draw_text(
        window, font, format_time(elapsed_seconds),
        27, {642.0f, 216.0f}, TEXT_COLOR
    );

    // Current turn card
    draw_text(
        window, font, Loc::tr("CURRENT TURN", "LƯỢT ĐI"),
        13, {625.0f, 282.0f}, MUTED_COLOR
    );

    char turn = caro_board.CheckTurn();
    sf::Color player_color = (turn == 'X') ? CYAN_COLOR : PURPLE_COLOR;

    sf::RectangleShape player_card({393.0f, 60.0f});
    player_card.setPosition({625.0f, 305.0f});
    player_card.setFillColor(sf::Color(25, 37, 60));
    player_card.setOutlineThickness(1.5f);
    player_card.setOutlineColor(player_color);
    window.draw(player_card);

    sf::String turn_label;
    if (current_game_mode == GameUI::GameMode::PvAI)
    {
        if (ai_thinking)
        {
            turn_label = Loc::tr("AI THINKING (O)...", "AI ĐANG NGHĨ (O)...");
        }
        else
        {
            turn_label = (turn == 'X')
                ? Loc::tr("YOUR TURN (X)", "LƯỢT CỦA BẠN (X)")
                : Loc::tr("AI TURN (O)", "LƯỢT CỦA AI (O)");
        }
    }
    else
    {
        turn_label = (turn == 'X')
            ? Loc::tr("PLAYER X", "NGƯỜI CHƠI X")
            : Loc::tr("PLAYER O", "NGƯỜI CHƠI O");
    }

    draw_text(
        window, font, turn_label,
        21, {644.0f, 319.0f}, player_color
    );

    // Number of moves
    draw_text(
        window, font, Loc::tr("MOVES PLAYED", "SỐ NƯỚC ĐI"),
        13, {625.0f, 388.0f}, MUTED_COLOR
    );

    draw_text(
        window, font, to_string(caro_board.getCount()),
        24, {625.0f, 408.0f}, TEXT_COLOR
    );

    // SAVE GAME
    draw_button(
        window, font, Loc::tr("SAVE GAME", "LƯU VÁN"),
        SAVE_X, SAVE_Y, BUTTON_W, BUTTON_H,
        CYAN_COLOR
    );

    // UNDO MOVE
    draw_button(
        window, font, Loc::tr("UNDO MOVE", "ĐI LẠI"),
        UNDO_X, UNDO_Y, BUTTON_W, BUTTON_H,
        PURPLE_COLOR
    );

    // MUSIC ON / OFF
    sf::String music_label = music_on
        ? Loc::tr("MUSIC: ON", "NHẠC: BẬT")
        : Loc::tr("MUSIC: OFF", "NHẠC: TẮT");

    draw_button(
        window, font, music_label,
        MUSIC_X, MUSIC_Y, BUTTON_W, BUTTON_H,
        music_on ? PURPLE_COLOR : CYAN_COLOR
    );

    // EXIT button
    draw_button(
        window, font, Loc::tr("EXIT", "THOÁT"),
        EXIT_X, EXIT_Y, BUTTON_W, BUTTON_H,
        EXIT_RED
    );
}

// ======================================================
// 19. DRAW EXIT CONFIRMATION DIALOG
// ======================================================

static void draw_exit_dialog(
    sf::RenderWindow& window,
    const sf::Font& font
)
{
    sf::RectangleShape overlay({
        static_cast<float>(WINDOW_WIDTH),
        static_cast<float>(WINDOW_HEIGHT)
    });
    overlay.setFillColor(sf::Color(0, 0, 0, 190));
    window.draw(overlay);

    sf::RectangleShape dialog({DIALOG_W, DIALOG_H});
    dialog.setPosition({DIALOG_X, DIALOG_Y});
    dialog.setFillColor(PANEL_COLOR);
    dialog.setOutlineThickness(2.0f);
    dialog.setOutlineColor(EXIT_RED);
    window.draw(dialog);

    draw_text(
        window, font, Loc::tr("EXIT GAME?", "THOÁT VÁN ĐẤU?"),
        26,
        {DIALOG_X + 30.0f, DIALOG_Y + 22.0f},
        EXIT_RED
    );

    draw_text(
        window, font,
        Loc::tr("Are you sure you want to exit without saving?", "Bạn có chắc chắn muốn thoát khi chưa lưu?"),
        16,
        {DIALOG_X + 30.0f, DIALOG_Y + 78.0f},
        TEXT_COLOR
    );

    draw_text(
        window, font,
        Loc::tr("Your unsaved progress will be lost.", "Tiến trình ván đấu chưa lưu sẽ bị mất."),
        14,
        {DIALOG_X + 30.0f, DIALOG_Y + 108.0f},
        MUTED_COLOR
    );

    draw_button(
        window, font, Loc::tr("CANCEL", "HỦY"),
        CANCEL_X, CANCEL_Y,
        CANCEL_W, CANCEL_H,
        CYAN_COLOR
    );

    draw_button(
        window, font, Loc::tr("EXIT WITHOUT SAVING", "THOÁT KHÔNG LƯU"),
        CONFIRM_X, CONFIRM_Y,
        CONFIRM_W, CONFIRM_H,
        EXIT_RED
    );
}

// ======================================================
// 19A. DRAW SAVE SUCCESS DIALOG
// ======================================================

static void draw_save_dialog(sf::RenderWindow& window, const sf::Font& font)
{
    sf::RectangleShape overlay({
        static_cast<float>(WINDOW_WIDTH),
        static_cast<float>(WINDOW_HEIGHT)
    });
    overlay.setFillColor(sf::Color(0, 0, 0, 195));
    window.draw(overlay);

    sf::RectangleShape dialog({SAVE_DIALOG_W, SAVE_DIALOG_H});
    dialog.setPosition({SAVE_DIALOG_X, SAVE_DIALOG_Y});
    dialog.setFillColor(PANEL_COLOR);
    dialog.setOutlineThickness(2.0f);
    dialog.setOutlineColor(CYAN_COLOR);
    window.draw(dialog);

    draw_text(
        window, font, Loc::tr("GAME SAVED SUCCESSFULLY!", "LƯU VÁN ĐẤU THÀNH CÔNG!"),
        24, {SAVE_DIALOG_X + 30.0f, SAVE_DIALOG_Y + 25.0f}, CYAN_COLOR
    );
    draw_text(
        window, font, Loc::tr("Would you like to continue playing?", "Bạn có muốn tiếp tục chơi không?"),
        17, {SAVE_DIALOG_X + 30.0f, SAVE_DIALOG_Y + 82.0f}, TEXT_COLOR
    );

    string slot_str = to_string(last_saved_slot);
    if (last_saved_slot < 10) slot_str = "0" + slot_str;

    draw_text(
        window, font,
        Loc::tr("Saved to Slot " + slot_str + ".", "Đã lưu vào Ô " + slot_str + "."),
        15, {SAVE_DIALOG_X + 30.0f, SAVE_DIALOG_Y + 121.0f}, MUTED_COLOR
    );

    if (oldest_save_was_replaced)
    {
        draw_text(
            window, font,
            Loc::tr("All 10 slots were full. The oldest save was replaced.", "Đã đầy 10 ô lưu. Ván cũ nhất đã được thay thế."),
            12, {SAVE_DIALOG_X + 30.0f, SAVE_DIALOG_Y + 151.0f}, EXIT_RED
        );
    }

    draw_button(
        window, font, Loc::tr("CONTINUE", "TIẾP TỤC"),
        SAVE_CONTINUE_X, SAVE_CONTINUE_Y,
        SAVE_CONTINUE_W, SAVE_CONTINUE_H,
        CYAN_COLOR
    );
    draw_button(
        window, font, Loc::tr("EXIT", "THOÁT"),
        SAVE_EXIT_X, SAVE_EXIT_Y,
        SAVE_EXIT_W, SAVE_EXIT_H,
        EXIT_RED
    );
}

// ======================================================
// 19B. DRAW WIN / DRAW RESULT DIALOG (REDESIGNED)
// ======================================================

static void draw_result_dialog(
    sf::RenderWindow& window,
    const sf::Font& font
)
{
    sf::RectangleShape overlay({
        static_cast<float>(WINDOW_WIDTH),
        static_cast<float>(WINDOW_HEIGHT)
    });
    overlay.setFillColor(sf::Color(0, 0, 0, 195));
    window.draw(overlay);

    sf::RectangleShape dialog({RESULT_DIALOG_W, RESULT_DIALOG_H});
    dialog.setPosition({RESULT_DIALOG_X, RESULT_DIALOG_Y});
    dialog.setFillColor(PANEL_COLOR);
    dialog.setOutlineThickness(2.0f);
    dialog.setOutlineColor(winning_player == 0 ? PURPLE_COLOR : CYAN_COLOR);
    window.draw(dialog);

    // Title
    draw_text(
        window, font, get_result_title(),
        28, {RESULT_DIALOG_X + 32.0f, RESULT_DIALOG_Y + 26.0f},
        winning_player == 0 ? PURPLE_COLOR : CYAN_COLOR
    );

    // Card showing Match Stats: Moves and Total Time
    sf::RectangleShape stats_card({RESULT_DIALOG_W - 64.0f, 95.0f});
    stats_card.setPosition({RESULT_DIALOG_X + 32.0f, RESULT_DIALOG_Y + 80.0f});
    stats_card.setFillColor(sf::Color(25, 37, 60));
    stats_card.setOutlineThickness(1.0f);
    stats_card.setOutlineColor(PANEL_BORDER);
    window.draw(stats_card);

    // Moves played
    draw_text(
        window, font, Loc::tr("MOVES PLAYED", "SỐ NƯỚC ĐI"),
        13, {RESULT_DIALOG_X + 50.0f, RESULT_DIALOG_Y + 95.0f}, MUTED_COLOR
    );
    draw_text(
        window, font, to_string(caro_board.getCount()),
        26, {RESULT_DIALOG_X + 50.0f, RESULT_DIALOG_Y + 122.0f}, TEXT_COLOR
    );

    // Separator between Moves and Time
    sf::RectangleShape sep({1.0f, 60.0f});
    sep.setPosition({RESULT_DIALOG_X + 300.0f, RESULT_DIALOG_Y + 98.0f});
    sep.setFillColor(PANEL_BORDER);
    window.draw(sep);

    // Total time
    draw_text(
        window, font, Loc::tr("TOTAL TIME", "TỔNG THỜI GIAN"),
        13, {RESULT_DIALOG_X + 330.0f, RESULT_DIALOG_Y + 95.0f}, MUTED_COLOR
    );
    draw_text(
        window, font, format_time(final_elapsed_seconds > 0 ? final_elapsed_seconds : get_elapsed_seconds()),
        26, {RESULT_DIALOG_X + 330.0f, RESULT_DIALOG_Y + 122.0f}, CYAN_COLOR
    );

    // Buttons
    draw_button(
        window, font, Loc::tr("PLAY AGAIN", "CHƠI LẠI"),
        PLAY_AGAIN_X, PLAY_AGAIN_Y,
        PLAY_AGAIN_W, PLAY_AGAIN_H,
        CYAN_COLOR
    );

    draw_button(
        window, font, Loc::tr("RETURN TO HOME", "VỀ MENU CHÍNH"),
        RESULT_HOME_X, RESULT_HOME_Y,
        RESULT_HOME_W, RESULT_HOME_H,
        PURPLE_COLOR
    );
}

// ======================================================
// CLASS GameUI IMPLEMENTATION
// ======================================================

void GameUI::initialize()
{
    current_game_mode = GameMode::PvP;
    current_difficulty = Difficulty::Medium;

    music_available = music.openFromFile("assets/music/background.ogg");
    music_on = false;

    if (music_available)
    {
        music.setLooping(true);
        music.setVolume(music_volume);
    }

    load_settings();

    reset_game();
    show_exit_dialog = false;
    show_save_dialog = false;
    game_clock.restart();
}

bool GameUI::is_music_available()
{
    return music_available;
}

bool GameUI::is_music_enabled()
{
    return music_on;
}

void GameUI::set_music_enabled(bool enabled)
{
    if (!music_available)
    {
        music_on = false;
        return;
    }

    music_on = enabled;
    if (music_on)
    {
        music.play();
    }
    else
    {
        music.pause();
    }
}

float GameUI::get_music_volume()
{
    return music_volume;
}

void GameUI::set_music_volume(float volume)
{
    if (volume < 0.0f)
    {
        volume = 0.0f;
    }
    else if (volume > 100.0f)
    {
        volume = 100.0f;
    }

    music_volume = volume;
    if (music_available)
    {
        music.setVolume(music_volume);
    }
}

void GameUI::start_new_game()
{
    reset_game();
    show_exit_dialog = false;
    show_save_dialog = false;
    elapsed_time_offset_seconds = 0;
    game_clock.restart();
}

bool GameUI::load_game(int slot_number)
{
    if (slot_number < 1 || slot_number > 10)
    {
        return false;
    }
    return load_game_from_file(filename_for_loading_slot(slot_number));
}

Vector<GameUI::SaveSlotInfo> GameUI::list_saved_games()
{
    Vector<SaveSlotInfo> saves;
    for (int slot = 1; slot <= 10; ++slot)
    {
        if (!slot_exists(slot))
        {
            continue;
        }

        const string path = filename_for_loading_slot(slot);
        SaveSlotInfo info;
        if (read_save_metadata(path, slot, info))
        {
            saves.push_back(info);
        }
    }
    return saves;
}

std::string GameUI::get_status_message()
{
    return "";
}

void GameUI::set_game_mode(GameMode mode)
{
    current_game_mode = mode;
}

void GameUI::set_difficulty(Difficulty difficulty)
{
    current_difficulty = difficulty;
}

GameUI::GameMode GameUI::get_game_mode()
{
    return current_game_mode;
}

GameUI::Difficulty GameUI::get_difficulty()
{
    return current_difficulty;
}

bool GameUI::is_ai_thinking()
{
    return ai_thinking;
}

Language GameUI::get_language()
{
    return Loc::get_language();
}

void GameUI::set_language(Language lang)
{
    Loc::set_language(lang);
}

bool GameUI::load_settings()
{
    const string filepath = "setting/settings.txt";
    ifstream file(filepath);
    if (!file.is_open())
    {
        save_settings();
        return false;
    }

    string line;
    while (getline(file, line))
    {
        if (line.empty() || line[0] == '#' || line[0] == ';')
        {
            continue;
        }

        auto eq_pos = line.find('=');
        if (eq_pos == string::npos)
        {
            continue;
        }

        string key = line.substr(0, eq_pos);
        string val = line.substr(eq_pos + 1);

        auto trim = [](string& s) {
            size_t start = s.find_first_not_of(" \t\r\n");
            size_t end = s.find_last_not_of(" \t\r\n");
            if (start == string::npos) s = "";
            else s = s.substr(start, end - start + 1);
        };
        trim(key);
        trim(val);

        if (key == "language")
        {
            if (val == "Vietnamese" || val == "vi" || val == "VI")
            {
                Loc::set_language(Language::Vietnamese);
            }
            else if (val == "English" || val == "en" || val == "EN")
            {
                Loc::set_language(Language::English);
            }
        }
        else if (key == "music_enabled")
        {
            bool enabled = (val == "1" || val == "true" || val == "TRUE" || val == "ON" || val == "on");
            set_music_enabled(enabled);
        }
        else if (key == "music_volume")
        {
            try
            {
                float vol = stof(val);
                set_music_volume(vol);
            }
            catch (...)
            {
            }
        }
    }

    return true;
}

bool GameUI::save_settings()
{
    std::error_code ec;
    std::filesystem::create_directories("setting", ec);

    const string filepath = "setting/settings.txt";
    ofstream file(filepath, ios::trunc);
    if (!file.is_open())
    {
        return false;
    }

    file << "# Caro Chess Settings\n";
    file << "language=" << (Loc::get_language() == Language::Vietnamese ? "Vietnamese" : "English") << "\n";
    file << "music_enabled=" << (music_on ? "1" : "0") << "\n";
    file << "music_volume=" << static_cast<int>(std::lround(music_volume)) << "\n";

    file.close();
    return !file.fail();
}

void GameUI::update()
{
    // Delay before showing result dialog when winning line is visible
    if (game_over && !win_show_dialog && has_winning_line)
    {
        if (win_dialog_timer.getElapsedTime().asSeconds() >= 1.2f)
        {
            win_show_dialog = true;
        }
    }

    // Check if background AI calculation has finished
    if (ai_thinking)
    {
        if (ai_future.wait_for(std::chrono::milliseconds(0)) == std::future_status::ready)
        {
            Pair<int, int> ai_move = ai_future.get();
            last_ai_search_ms = AI_GetLastElapsedMilliseconds();
            last_ai_nodes = AI_GetCurrentNodeCount();
            has_ai_metrics = true;
            ai_thinking = false;

            if (ai_move.first >= 0 && ai_move.first < BOARD_SIZE &&
                ai_move.second >= 0 && ai_move.second < BOARD_SIZE &&
                caro_board.getCell(ai_move.first, ai_move.second) == ' ')
            {
                caro_board.MakeMove(ai_move.first, ai_move.second);

                if (move_history_available)
                {
                    move_history.push_back({ai_move.first, ai_move.second, 'O'});
                }

                int ai_win = caro_board.CheckWin(ai_move.first, ai_move.second);
                if (ai_win == 2)
                {
                    game_over = true;
                    winning_player = 'O';
                    final_elapsed_seconds = get_elapsed_seconds();
                    if (caro_board.GetWinningLine(ai_move.first, ai_move.second, win_r1, win_c1, win_r2, win_c2))
                    {
                        has_winning_line = true;
                        win_show_dialog = false;
                        win_dialog_timer.restart();
                    }
                    else
                    {
                        has_winning_line = false;
                        win_show_dialog = true;
                    }
                    return;
                }

                if (caro_board.getCount() >= BOARD_SIZE * BOARD_SIZE)
                {
                    game_over = true;
                    winning_player = 0;
                    has_winning_line = false;
                    win_show_dialog = true;
                    final_elapsed_seconds = get_elapsed_seconds();
                    return;
                }
            }
            else
            {
                game_over = true;
                winning_player = 0;
                has_winning_line = false;
                win_show_dialog = true;
                final_elapsed_seconds = get_elapsed_seconds();
            }
        }
    }
}

bool GameUI::handle_mouse_click(int mouse_x, int mouse_y)
{
    if (show_save_dialog)
    {
        if (point_in_rect(
                mouse_x, mouse_y,
                SAVE_CONTINUE_X, SAVE_CONTINUE_Y,
                SAVE_CONTINUE_W, SAVE_CONTINUE_H))
        {
            show_save_dialog = false;
            return false;
        }

        if (point_in_rect(
                mouse_x, mouse_y,
                SAVE_EXIT_X, SAVE_EXIT_Y,
                SAVE_EXIT_W, SAVE_EXIT_H))
        {
            show_save_dialog = false;
            reset_game();
            game_clock.restart();
            return true;
        }
        return false;
    }

    if (show_exit_dialog)
    {
        if (point_in_rect(
                mouse_x, mouse_y,
                CANCEL_X, CANCEL_Y,
                CANCEL_W, CANCEL_H))
        {
            show_exit_dialog = false;
            return false;
        }

        if (point_in_rect(
                mouse_x, mouse_y,
                CONFIRM_X, CONFIRM_Y,
                CONFIRM_W, CONFIRM_H))
        {
            show_exit_dialog = false;
            show_save_dialog = false;
            reset_game();
            game_clock.restart();
            return true;
        }

        return false;
    }

    if (game_over && win_show_dialog)
    {
        if (point_in_rect(
                mouse_x, mouse_y,
                PLAY_AGAIN_X, PLAY_AGAIN_Y,
                PLAY_AGAIN_W, PLAY_AGAIN_H))
        {
            start_new_game();
            return false;
        }

        if (point_in_rect(
                mouse_x, mouse_y,
                RESULT_HOME_X, RESULT_HOME_Y,
                RESULT_HOME_W, RESULT_HOME_H))
        {
            reset_game();
            show_exit_dialog = false;
            game_clock.restart();
            return true;
        }

        return false;
    }

    handle_game_click(
        mouse_x,
        mouse_y,
        music,
        music_available,
        music_on,
        show_exit_dialog
    );

    return false;
}

void GameUI::draw(sf::RenderWindow& window, const sf::Font& font)
{
    const int elapsed_seconds = get_elapsed_seconds();

    window.clear(BG_COLOR);

    draw_text(
        window, font, Loc::tr("CARO CHESS", "CỜ CARO"),
        30, {BOARD_X, 24.0f}, CYAN_COLOR
    );

    draw_text(
        window, font, Loc::tr("STANDARD 15 x 15", "BÀN CỜ CHUẨN 15 x 15"),
        13, {BOARD_X + 2.0f, 70.0f}, MUTED_COLOR
    );

    if (current_game_mode == GameMode::PvAI)
    {
        sf::String difficulty_label = Loc::tr("MEDIUM", "VỪA");
        if (current_difficulty == Difficulty::Easy)
        {
            difficulty_label = Loc::tr("EASY", "DỄ");
        }
        else if (current_difficulty == Difficulty::Hard)
        {
            difficulty_label = Loc::tr("HARD", "KHÓ");
        }

        draw_text(
            window, font, Loc::tr("PLAYER vs AI  |  ", "NGƯỜI ĐẤU MÁY  |  ") + difficulty_label,
            12, {BOARD_X + 260.0f, 70.0f}, MUTED_COLOR
        );
    }
    else
    {
        draw_text(
            window, font, Loc::tr("PLAYER vs PLAYER", "NGƯỜI ĐẤU NGƯỜI"),
            12, {BOARD_X + 260.0f, 70.0f}, MUTED_COLOR
        );
    }

    draw_board(window);
    draw_pieces(window);

    // Draw winning line if someone won
    if (has_winning_line)
    {
        draw_winning_line(window);
    }

    // Draw right control panel (status box removed)
    draw_info_panel(
        window,
        font,
        elapsed_seconds,
        music_on
    );

    if (current_game_mode == GameMode::PvAI)
    {
        double displayed_ai_ms = last_ai_search_ms;
        std::uint64_t displayed_ai_nodes = last_ai_nodes;

        if (ai_thinking)
        {
            displayed_ai_ms = std::chrono::duration<double, std::milli>(
                std::chrono::steady_clock::now() - ai_search_started_at).count();
            displayed_ai_nodes = AI_GetCurrentNodeCount();
        }

        draw_ai_metrics(
            window,
            font,
            ai_thinking,
            has_ai_metrics,
            displayed_ai_ms,
            displayed_ai_nodes
        );
    }

    // Modals
    if (show_save_dialog)
    {
        draw_save_dialog(window, font);
    }
    else if (game_over && win_show_dialog)
    {
        draw_result_dialog(window, font);
    }
    else if (show_exit_dialog)
    {
        draw_exit_dialog(window, font);
    }

    window.display();
}
