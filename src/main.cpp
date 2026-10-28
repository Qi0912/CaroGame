#include <iostream>
#include <algorithm>
#include <cmath>
#include <SFML/Graphics.hpp>
#include "GameUI.h"
#include "Localization.h"
#include <optional>
#include <string>
#include <vector>
#include <iomanip>
#include <sstream>

using namespace std;

struct Button
{
    sf::RectangleShape shape;
    string label_key;
};

// Check if mouse position is inside the button
bool is_mouse_over(const sf::RectangleShape& shape, sf::Vector2f mouse_pos)
{
    return shape.getGlobalBounds().contains(mouse_pos);
}

// Update Letterbox view to maintain 1100x760 aspect ratio
void update_letterbox_view(sf::RenderWindow& window)
{
    const float target_width = 1100.f;
    const float target_height = 760.f;
    const float target_aspect = target_width / target_height;

    const sf::Vector2u window_size = window.getSize();
    if (window_size.x == 0 || window_size.y == 0)
    {
        return;
    }

    const float window_aspect = static_cast<float>(window_size.x) / static_cast<float>(window_size.y);

    float viewport_x = 0.f;
    float viewport_y = 0.f;
    float viewport_w = 1.f;
    float viewport_h = 1.f;

    if (window_aspect > target_aspect)
    {
        viewport_w = target_aspect / window_aspect;
        viewport_x = (1.f - viewport_w) / 2.f;
    }
    else
    {
        viewport_h = window_aspect / target_aspect;
        viewport_y = (1.f - viewport_h) / 2.f;
    }

    sf::View view(sf::FloatRect({0.f, 0.f}, {target_width, target_height}));
    view.setViewport(sf::FloatRect({viewport_x, viewport_y}, {viewport_w, viewport_h}));
    window.setView(view);
}

// Layout coordinates for the New Game screen
const sf::FloatRect PVP_RECT({220.f, 205.f}, {300.f, 100.f});
const sf::FloatRect PVAI_RECT({580.f, 205.f}, {300.f, 100.f});
const sf::FloatRect EASY_RECT({277.f, 390.f}, {168.f, 54.f});
const sf::FloatRect MEDIUM_RECT({466.f, 390.f}, {168.f, 54.f});
const sf::FloatRect HARD_RECT({655.f, 390.f}, {168.f, 54.f});
const sf::FloatRect START_RECT({335.f, 520.f}, {205.f, 56.f});
const sf::FloatRect BACK_RECT({560.f, 520.f}, {205.f, 56.f});

// Layout coordinates for Load Game screen
const float LOAD_SLOT_X = 105.f;
const float LOAD_SLOT_Y = 145.f;
const float LOAD_SLOT_W = 890.f;
const float LOAD_SLOT_H = 39.f;
const float LOAD_SLOT_GAP = 45.f;
const sf::FloatRect LOAD_BACK_RECT({430.f, 660.f}, {240.f, 54.f});

// Options screen layout
const float OPTIONS_SLIDER_X = 340.f;
const float OPTIONS_SLIDER_Y = 275.f;
const float OPTIONS_SLIDER_W = 420.f;
const sf::FloatRect OPTIONS_SLIDER_HIT_RECT({315.f, 250.f}, {470.f, 55.f});
const sf::FloatRect OPTIONS_MUSIC_RECT({450.f, 325.f}, {200.f, 48.f});
const sf::FloatRect OPTIONS_LANG_EN_RECT({320.f, 440.f}, {210.f, 48.f});
const sf::FloatRect OPTIONS_LANG_VI_RECT({570.f, 440.f}, {210.f, 48.f});
const sf::FloatRect OPTIONS_BACK_RECT({450.f, 525.f}, {200.f, 50.f});
const float DEFAULT_MUSIC_VOLUME = 80.0f;

// About screen layout
const sf::FloatRect ABOUT_BACK_RECT({450.f, 640.f}, {200.f, 54.f});

float volume_from_mouse_x(float mouse_x)
{
    const float fraction = (mouse_x - OPTIONS_SLIDER_X) / OPTIONS_SLIDER_W;
    return std::clamp(fraction, 0.0f, 1.0f) * 100.0f;
}

bool contains(const sf::FloatRect& rect, sf::Vector2f position)
{
    return rect.contains(position);
}

void draw_centered_text(
    sf::RenderWindow& window,
    const sf::Font& font,
    const sf::String& value,
    unsigned int size,
    sf::Vector2f center,
    sf::Color color)
{
    sf::Text text(font, value, size);
    text.setFillColor(color);
    const sf::FloatRect bounds = text.getLocalBounds();
    text.setOrigin({
        bounds.position.x + bounds.size.x / 2.f,
        bounds.position.y + bounds.size.y / 2.f
    });
    text.setPosition(center);
    window.draw(text);
}

void draw_centered_text(
    sf::RenderWindow& window,
    const sf::Font& font,
    const std::string& value,
    unsigned int size,
    sf::Vector2f center,
    sf::Color color)
{
    draw_centered_text(window, font, to_sf(value), size, center, color);
}

void draw_centered_text(
    sf::RenderWindow& window,
    const sf::Font& font,
    const char* value,
    unsigned int size,
    sf::Vector2f center,
    sf::Color color)
{
    draw_centered_text(window, font, to_sf(value), size, center, color);
}

void draw_left_text(
    sf::RenderWindow& window,
    const sf::Font& font,
    const sf::String& value,
    unsigned int size,
    sf::Vector2f position,
    sf::Color color)
{
    sf::Text text(font, value, size);
    text.setFillColor(color);
    text.setPosition(position);
    window.draw(text);
}

void draw_left_text(
    sf::RenderWindow& window,
    const sf::Font& font,
    const std::string& value,
    unsigned int size,
    sf::Vector2f position,
    sf::Color color)
{
    draw_left_text(window, font, to_sf(value), size, position, color);
}

void draw_left_text(
    sf::RenderWindow& window,
    const sf::Font& font,
    const char* value,
    unsigned int size,
    sf::Vector2f position,
    sf::Color color)
{
    draw_left_text(window, font, to_sf(value), size, position, color);
}

void draw_choice_button(
    sf::RenderWindow& window,
    const sf::Font& font,
    const sf::String& label,
    const sf::FloatRect& rect,
    sf::Vector2f mouse_pos,
    bool selected,
    bool enabled = true)
{
    sf::RectangleShape shape(rect.size);
    shape.setPosition(rect.position);

    if (!enabled)
    {
        shape.setFillColor(sf::Color(28, 36, 51));
        shape.setOutlineColor(sf::Color(61, 72, 92));
    }
    else if (selected)
    {
        shape.setFillColor(sf::Color(31, 72, 91));
        shape.setOutlineColor(sf::Color(55, 222, 255));
    }
    else if (contains(rect, mouse_pos))
    {
        shape.setFillColor(sf::Color(58, 78, 108));
        shape.setOutlineColor(sf::Color(145, 177, 218));
    }
    else
    {
        shape.setFillColor(sf::Color(35, 47, 68));
        shape.setOutlineColor(sf::Color(82, 104, 136));
    }

    shape.setOutlineThickness(selected ? 2.5f : 1.5f);
    window.draw(shape);

    const sf::Color text_color = enabled
        ? sf::Color(239, 245, 255)
        : sf::Color(105, 117, 137);
    draw_centered_text(
        window, font, label, 19,
        {rect.position.x + rect.size.x / 2.f,
         rect.position.y + rect.size.y / 2.f},
        text_color);
}

void draw_choice_button(
    sf::RenderWindow& window,
    const sf::Font& font,
    const std::string& label,
    const sf::FloatRect& rect,
    sf::Vector2f mouse_pos,
    bool selected,
    bool enabled = true)
{
    draw_choice_button(window, font, to_sf(label), rect, mouse_pos, selected, enabled);
}

void draw_choice_button(
    sf::RenderWindow& window,
    const sf::Font& font,
    const char* label,
    const sf::FloatRect& rect,
    sf::Vector2f mouse_pos,
    bool selected,
    bool enabled = true)
{
    draw_choice_button(window, font, to_sf(label), rect, mouse_pos, selected, enabled);
}

void draw_new_game_screen(
    sf::RenderWindow& window,
    const sf::Font& font,
    GameUI::GameMode selected_mode,
    GameUI::Difficulty selected_difficulty)
{
    const sf::Vector2f mouse_pos = window.mapPixelToCoords(sf::Mouse::getPosition(window));

    window.clear(sf::Color(22, 30, 46));

    draw_centered_text(
        window, font, Loc::tr("NEW GAME", "TẠO VÁN MỚI"), 42,
        {550.f, 90.f}, sf::Color(255, 215, 130));
    draw_centered_text(
        window, font, Loc::tr("CHOOSE GAME MODE", "CHỌN CHẾ ĐỘ CHƠI"), 18,
        {550.f, 142.f}, sf::Color(200, 210, 225));

    draw_choice_button(
        window, font, Loc::tr("PLAYER vs PLAYER", "NGƯỜI ĐẤU NGƯỜI"), PVP_RECT, mouse_pos,
        selected_mode == GameUI::GameMode::PvP);
    draw_choice_button(
        window, font, Loc::tr("PLAYER vs AI", "NGƯỜI ĐẤU MÁY (AI)"), PVAI_RECT, mouse_pos,
        selected_mode == GameUI::GameMode::PvAI);

    draw_centered_text(
        window, font, Loc::tr("AI DIFFICULTY", "ĐỘ KHÓ AI"), 18,
        {550.f, 345.f}, sf::Color(200, 210, 225));

    const bool difficulty_enabled =
        selected_mode == GameUI::GameMode::PvAI;
    draw_choice_button(
        window, font, Loc::tr("EASY", "DỄ"), EASY_RECT, mouse_pos,
        selected_difficulty == GameUI::Difficulty::Easy,
        difficulty_enabled);
    draw_choice_button(
        window, font, Loc::tr("MEDIUM", "VỪA"), MEDIUM_RECT, mouse_pos,
        selected_difficulty == GameUI::Difficulty::Medium,
        difficulty_enabled);
    draw_choice_button(
        window, font, Loc::tr("HARD", "KHÓ"), HARD_RECT, mouse_pos,
        selected_difficulty == GameUI::Difficulty::Hard,
        difficulty_enabled);

    draw_choice_button(
        window, font, Loc::tr("START GAME", "BẮT ĐẦU"), START_RECT, mouse_pos, false);
    draw_choice_button(
        window, font, Loc::tr("BACK", "QUAY LẠI"), BACK_RECT, mouse_pos, false);

    window.display();
}

sf::FloatRect get_load_slot_rect(int slot_number)
{
    return sf::FloatRect(
        {LOAD_SLOT_X, LOAD_SLOT_Y + (slot_number - 1) * LOAD_SLOT_GAP},
        {LOAD_SLOT_W, LOAD_SLOT_H});
}

const GameUI::SaveSlotInfo* find_save_slot(
    const vector<GameUI::SaveSlotInfo>& saves,
    int slot_number)
{
    for (const auto& save : saves)
    {
        if (save.slot_number == slot_number)
        {
            return &save;
        }
    }
    return nullptr;
}

string format_saved_time(int seconds)
{
    const int minutes = seconds / 60;
    const int remainder = seconds % 60;
    ostringstream out;
    out << setfill('0') << setw(2) << minutes << ':'
        << setw(2) << remainder;
    return out.str();
}

sf::String save_mode_label(GameUI::GameMode mode)
{
    return mode == GameUI::GameMode::PvAI
        ? Loc::tr("PLAYER vs AI", "NGƯỜI vs AI")
        : Loc::tr("PLAYER vs PLAYER", "NGƯỜI vs NGƯỜI");
}

void draw_load_game_screen(
    sf::RenderWindow& window,
    const sf::Font& font,
    const vector<GameUI::SaveSlotInfo>& saves,
    const sf::String& screen_message)
{
    const sf::Vector2f mouse_pos = window.mapPixelToCoords(sf::Mouse::getPosition(window));

    window.clear(sf::Color(22, 30, 46));

    draw_centered_text(
        window, font, Loc::tr("LOAD GAME", "TẢI VÁN ĐẤU"), 40,
        {550.f, 55.f}, sf::Color(255, 215, 130));
    draw_centered_text(
        window, font, Loc::tr("SELECT A SAVED SLOT TO CONTINUE", "CHỌN Ô ĐÃ LƯU ĐỂ TIẾP TỤC CHƠI"), 16,
        {550.f, 102.f}, sf::Color(200, 210, 225));

    for (int slot = 1; slot <= 10; ++slot)
    {
        const sf::FloatRect rect = get_load_slot_rect(slot);
        const GameUI::SaveSlotInfo* info = find_save_slot(saves, slot);
        const bool has_save = (info != nullptr);
        const bool hovered = rect.contains(mouse_pos) && has_save;

        sf::RectangleShape row(rect.size);
        row.setPosition(rect.position);
        row.setFillColor(!has_save
            ? sf::Color(25, 32, 47)
            : (hovered ? sf::Color(48, 68, 96) : sf::Color(31, 44, 66)));
        row.setOutlineThickness(1.2f);
        row.setOutlineColor(has_save
            ? (hovered ? sf::Color(55, 222, 255) : sf::Color(82, 104, 136))
            : sf::Color(52, 61, 78));
        window.draw(row);

        string slot_number_text = (slot < 10 ? "0" : "") + to_string(slot);
        sf::String row_text = Loc::tr("SLOT ", "Ô ") + slot_number_text + "    " + Loc::tr("EMPTY SLOT", "Ô TRỐNG");
        sf::Color row_color(111, 124, 145);

        if (has_save)
        {
            row_text = Loc::tr("SLOT ", "Ô ") + slot_number_text +
                "    " + save_mode_label(info->mode) +
                "    " + Loc::tr("MOVES: ", "SỐ NƯỚC: ") + to_string(info->moves_played) +
                "    " + Loc::tr("NEXT: ", "LƯỢT: ") + string(1, info->next_player) +
                "    " + Loc::tr("TIME: ", "THỜI GIAN: ") + format_saved_time(info->elapsed_seconds);
            row_color = sf::Color(239, 245, 255);
        }

        sf::Text label(font, row_text, has_save ? 14 : 13);
        label.setFillColor(row_color);
        label.setPosition({rect.position.x + 16.f, rect.position.y + 10.f});
        window.draw(label);
    }

    draw_centered_text(
        window, font, screen_message, 14,
        {550.f, 615.f}, sf::Color(190, 202, 222));

    draw_choice_button(
        window, font, Loc::tr("BACK", "QUAY LẠI"), LOAD_BACK_RECT, mouse_pos, false);

    window.display();
}

void draw_options_screen(
    sf::RenderWindow& window,
    const sf::Font& font,
    float music_volume,
    bool music_enabled,
    bool music_available)
{
    const sf::Vector2f mouse_pos = window.mapPixelToCoords(sf::Mouse::getPosition(window));

    window.clear(sf::Color(22, 30, 46));

    draw_centered_text(
        window, font, Loc::tr("OPTIONS", "CÀI ĐẶT"), 40,
        {550.f, 65.f}, sf::Color(255, 215, 130));
    draw_centered_text(
        window, font, Loc::tr("AUDIO & LANGUAGE SETTINGS", "CÀI ĐẶT ÂM THANH & NGÔN NGỮ"), 16,
        {550.f, 115.f}, sf::Color(200, 210, 225));

    sf::RectangleShape panel({740.f, 440.f});
    panel.setPosition({180.f, 150.f});
    panel.setFillColor(sf::Color(18, 27, 47));
    panel.setOutlineThickness(1.5f);
    panel.setOutlineColor(sf::Color(48, 65, 96));
    window.draw(panel);

    // Section 1: Music
    draw_centered_text(
        window, font, Loc::tr("BACKGROUND MUSIC", "NHẠC NỀN"), 21,
        {550.f, 190.f}, sf::Color(55, 222, 255));
    draw_centered_text(
        window, font, Loc::tr("VOLUME", "ÂM LƯỢNG"), 15,
        {290.f, 240.f}, sf::Color(200, 210, 225));
    draw_centered_text(
        window, font, to_string(static_cast<int>(std::lround(music_volume))) + "%", 22,
        {810.f, 240.f}, sf::Color(255, 215, 130));

    sf::RectangleShape slider_track({OPTIONS_SLIDER_W, 8.f});
    slider_track.setPosition({OPTIONS_SLIDER_X, OPTIONS_SLIDER_Y});
    slider_track.setFillColor(sf::Color(52, 65, 88));
    window.draw(slider_track);

    sf::RectangleShape slider_fill({
        OPTIONS_SLIDER_W * music_volume / 100.0f, 8.f});
    slider_fill.setPosition({OPTIONS_SLIDER_X, OPTIONS_SLIDER_Y});
    slider_fill.setFillColor(sf::Color(55, 222, 255));
    window.draw(slider_fill);

    sf::CircleShape slider_knob(12.f);
    slider_knob.setOrigin({12.f, 12.f});
    slider_knob.setPosition({
        OPTIONS_SLIDER_X + OPTIONS_SLIDER_W * music_volume / 100.0f,
        OPTIONS_SLIDER_Y + 4.f});
    slider_knob.setFillColor(sf::Color::White);
    slider_knob.setOutlineThickness(2.f);
    slider_knob.setOutlineColor(sf::Color(55, 222, 255));
    window.draw(slider_knob);

    draw_choice_button(
        window, font, music_available
            ? (music_enabled ? Loc::tr("MUSIC: ON", "NHẠC: BẬT") : Loc::tr("MUSIC: OFF", "NHẠC: TẮT"))
            : Loc::tr("NO MUSIC FILE", "KHÔNG CÓ TỆP NHẠC"),
        OPTIONS_MUSIC_RECT, mouse_pos, music_enabled, music_available);

    // Section 2: Language
    draw_centered_text(
        window, font, Loc::tr("LANGUAGE / NGÔN NGỮ", "NGÔN NGỮ / LANGUAGE"), 21,
        {550.f, 400.f}, sf::Color(55, 222, 255));

    bool is_en = (Loc::get_language() == Language::English);
    bool is_vi = (Loc::get_language() == Language::Vietnamese);

    draw_choice_button(
        window, font, "ENGLISH", OPTIONS_LANG_EN_RECT, mouse_pos, is_en);
    draw_choice_button(
        window, font, to_sf("TIẾNG VIỆT"), OPTIONS_LANG_VI_RECT, mouse_pos, is_vi);

    draw_choice_button(
        window, font, Loc::tr("BACK", "QUAY LẠI"), OPTIONS_BACK_RECT, mouse_pos, false);

    window.display();
}

void draw_about_screen(
    sf::RenderWindow& window,
    const sf::Font& font)
{
    const sf::Vector2f mouse_pos = window.mapPixelToCoords(sf::Mouse::getPosition(window));

    window.clear(sf::Color(22, 30, 46));

    // Title
    draw_centered_text(
        window, font, Loc::tr("ABOUT", "GIỚI THIỆU"), 38,
        {550.f, 60.f}, sf::Color(255, 215, 130));

    // Main Card Panel
    const sf::Vector2f panel_pos = {120.f, 105.f};
    const sf::Vector2f panel_size = {860.f, 505.f};

    sf::RectangleShape panel(panel_size);
    panel.setPosition(panel_pos);
    panel.setFillColor(sf::Color(18, 27, 47));
    panel.setOutlineThickness(1.5f);
    panel.setOutlineColor(sf::Color(45, 75, 115));
    window.draw(panel);

    const float content_x = 160.f;
    const float separator_w = 780.f;

    auto draw_separator = [&](float y) {
        sf::RectangleShape line({separator_w, 1.5f});
        line.setPosition({content_x, y});
        line.setFillColor(sf::Color(38, 62, 94));
        window.draw(line);
    };

    // ----------------------------------------------------
    // Section 1: Project Information / Thông tin đề tài
    // ----------------------------------------------------
    draw_left_text(
        window, font, Loc::tr("PROJECT INFORMATION", "THÔNG TIN DỰ ÁN"), 17,
        {content_x, 122.f}, sf::Color(55, 222, 255));
    draw_separator(147.f);

    draw_left_text(
        window, font,
        Loc::tr("Topic: PBL 2 - Caro AI using Negamax & Alpha-Beta Pruning",
                "Đề tài: Đồ án PBL 2 - Cờ Caro sử dụng thuật toán Negamax & cắt tỉa Alpha-Beta"),
        14, {content_x, 157.f}, sf::Color(238, 244, 255));

    draw_left_text(
        window, font,
        Loc::tr("Institution: Da Nang University of Science and Technology (DUT)",
                "Đơn vị: Trường Đại học Bách Khoa - Đại học Đà Nẵng (DUT)"),
        13, {content_x, 181.f}, sf::Color(170, 185, 210));

    draw_left_text(
        window, font,
        Loc::tr("Students: Dinh Van Quoc Dat (25T_DT1)  &  Tran Van Quy (25T_KHDL)",
                "Sinh viên: Đinh Văn Quốc Đạt (25T_DT1)  &  Trần Văn Quý (25T_KHDL)"),
        13, {content_x, 205.f}, sf::Color(170, 185, 210));

    // ----------------------------------------------------
    // Section 2: AI Architecture / Kiến trúc & Thuật toán AI
    // ----------------------------------------------------
    draw_left_text(
        window, font, Loc::tr("AI ARCHITECTURE & ALGORITHM", "KIẾN TRÚC & THUẬT TOÁN AI"), 17,
        {content_x, 245.f}, sf::Color(55, 222, 255));
    draw_separator(270.f);

    draw_left_text(
        window, font,
        Loc::tr("• Core Search: Negamax with Alpha-Beta Pruning (-Beta, -Alpha)",
                "• Thuật toán cốt lõi: Negamax kết hợp cắt tỉa nhánh Alpha-Beta"),
        14, {content_x, 280.f}, sf::Color(238, 244, 255));

    draw_left_text(
        window, font,
        Loc::tr("• State Evaluation: Heuristic scoring for 5-in-a-row, open/blocked 4, 3, 2 patterns",
                "• Hàm đánh giá: Heuristic lượng giá chuỗi 5, 4, 3, 2 (mở & bị chặn hai đầu)"),
        13, {content_x, 304.f}, sf::Color(170, 185, 210));

    draw_left_text(
        window, font,
        Loc::tr("• State Caching: Zobrist Hashing transposition table & Killer Move heuristics",
                "• Bộ nhớ trạng thái: Bảng chuyển vị Zobrist Hashing & cơ chế Killer Moves"),
        13, {content_x, 328.f}, sf::Color(170, 185, 210));

    draw_left_text(
        window, font,
        Loc::tr("• Time Management: Iterative Deepening search with 2.9s deadline protection",
                "• Quản lý thời gian: Tìm kiếm sâu dần (Iterative Deepening) giới hạn 2.9s"),
        13, {content_x, 352.f}, sf::Color(170, 185, 210));

    // ----------------------------------------------------
    // Section 3: Rules of Caro / Luật chơi cờ Caro
    // ----------------------------------------------------
    draw_left_text(
        window, font, Loc::tr("RULES OF CARO", "LUẬT CHƠI CỜ CARO"), 17,
        {content_x, 392.f}, sf::Color(55, 222, 255));
    draw_separator(417.f);

    draw_left_text(
        window, font,
        Loc::tr("• Standard 15x15 board. Player X goes first, Player O goes second.",
                "• Bàn cờ chuẩn 15x15. Người chơi X đi trước, Người chơi O đi sau."),
        14, {content_x, 427.f}, sf::Color(238, 244, 255));

    draw_left_text(
        window, font,
        Loc::tr("• Victory: The first player to form 5 consecutive stones (row, col, diagonal) wins.",
                "• Điều kiện thắng: Bên nào tạo được 5 quân liên tiếp (ngang, dọc, chéo) trước sẽ thắng."),
        13, {content_x, 451.f}, sf::Color(170, 185, 210));

    draw_left_text(
        window, font,
        Loc::tr("• Draw: The game ends in a draw if all 225 cells are occupied with no winner.",
                "• Hòa cờ: Khi đánh kín 225 ô trên bàn cờ mà không có bên nào giành chiến thắng."),
        13, {content_x, 475.f}, sf::Color(170, 185, 210));

    // Back Button
    draw_choice_button(
        window, font, Loc::tr("BACK", "QUAY LẠI"), ABOUT_BACK_RECT, mouse_pos, false);

    window.display();
}

int main()
{
    // 1. Create window
    sf::RenderWindow window(
        sf::VideoMode({1100u, 760u}),
        "Caro AI - Strategy Game"
    );

    window.setFramerateLimit(60);
    update_letterbox_view(window);

    // 2. Load font
    sf::Font font;
    if (!font.openFromFile("assets/fonts/DejaVuSans.ttf"))
    {
        cout << "Unable to load font: assets/fonts/DejaVuSans.ttf" << endl;
        return -1;
    }

    // 3. Menu Buttons definitions
    const float button_width = 300.f;
    const float button_height = 58.f;
    const float start_x = 400.f;
    const float start_y = 220.f;
    const float gap = 18.f;

    vector<Button> buttons;
    vector<string> button_keys = {
        "NEW_GAME",
        "LOAD_GAME",
        "OPTIONS",
        "ABOUT",
        "EXIT"
    };

    for (int i = 0; i < static_cast<int>(button_keys.size()); i++)
    {
        Button button;
        button.label_key = button_keys[i];
        button.shape.setSize({button_width, button_height});
        button.shape.setPosition({start_x, start_y + i * (button_height + gap)});
        button.shape.setFillColor(sf::Color(43, 57, 78));
        button.shape.setOutlineThickness(2.f);
        button.shape.setOutlineColor(sf::Color(95, 120, 150));
        buttons.push_back(button);
    }

    enum class AppScreen { Home, NewGame, LoadGame, Options, About, Game };
    AppScreen current_screen = AppScreen::Home;
    GameUI::GameMode selected_mode = GameUI::GameMode::PvAI;
    GameUI::Difficulty selected_difficulty = GameUI::Difficulty::Medium;
    vector<GameUI::SaveSlotInfo> saved_games;
    float music_volume = DEFAULT_MUSIC_VOLUME;
    bool dragging_volume_slider = false;

    // Initialize GameUI (automatically loads settings from setting/settings.txt)
    GameUI::initialize();
    music_volume = GameUI::get_music_volume();

    // 5. Main loop
    while (window.isOpen())
    {
        // Per-frame game updates (e.g. async AI response, winning line delay)
        if (current_screen == AppScreen::Game)
        {
            GameUI::update();
        }

        // Event processing
        while (const optional event = window.pollEvent())
        {
            if (event->is<sf::Event::Closed>())
            {
                GameUI::save_settings();
                window.close();
            }

            if (event->is<sf::Event::Resized>())
            {
                update_letterbox_view(window);
            }

            if (const auto* moved_event = event->getIf<sf::Event::MouseMoved>())
            {
                if (current_screen == AppScreen::Options && dragging_volume_slider)
                {
                    const sf::Vector2f world_pos = window.mapPixelToCoords(moved_event->position);
                    music_volume = volume_from_mouse_x(world_pos.x);
                    GameUI::set_music_volume(music_volume);
                }
            }

            if (const auto* released_event = event->getIf<sf::Event::MouseButtonReleased>())
            {
                if (released_event->button == sf::Mouse::Button::Left &&
                    current_screen == AppScreen::Options && dragging_volume_slider)
                {
                    const sf::Vector2f world_pos = window.mapPixelToCoords(released_event->position);
                    music_volume = volume_from_mouse_x(world_pos.x);
                    GameUI::set_music_volume(music_volume);
                    GameUI::save_settings();
                    dragging_volume_slider = false;
                }
            }

            // Mouse button press
            if (const auto* mouse_event = event->getIf<sf::Event::MouseButtonPressed>())
            {
                if (mouse_event->button == sf::Mouse::Button::Left)
                {
                    const sf::Vector2f mouse_pos = window.mapPixelToCoords(mouse_event->position);
                    const int mouse_x = static_cast<int>(std::round(mouse_pos.x));
                    const int mouse_y = static_cast<int>(std::round(mouse_pos.y));
                    const sf::Vector2f click_pos = mouse_pos;

                    if (current_screen == AppScreen::Home)
                    {
                        for (const Button& button : buttons)
                        {
                            if (!is_mouse_over(button.shape, mouse_pos))
                            {
                                continue;
                            }

                            if (button.label_key == "NEW_GAME")
                            {
                                current_screen = AppScreen::NewGame;
                            }
                            else if (button.label_key == "LOAD_GAME")
                            {
                                saved_games = GameUI::list_saved_games();
                                current_screen = AppScreen::LoadGame;
                            }
                            else if (button.label_key == "OPTIONS")
                            {
                                current_screen = AppScreen::Options;
                            }
                            else if (button.label_key == "ABOUT")
                            {
                                current_screen = AppScreen::About;
                            }
                            else if (button.label_key == "EXIT")
                            {
                                GameUI::save_settings();
                                window.close();
                            }
                            break;
                        }
                    }
                    else if (current_screen == AppScreen::NewGame)
                    {
                        if (PVP_RECT.contains(click_pos))
                        {
                            selected_mode = GameUI::GameMode::PvP;
                        }
                        else if (PVAI_RECT.contains(click_pos))
                        {
                            selected_mode = GameUI::GameMode::PvAI;
                        }
                        else if (selected_mode == GameUI::GameMode::PvAI &&
                                 EASY_RECT.contains(click_pos))
                        {
                            selected_difficulty = GameUI::Difficulty::Easy;
                        }
                        else if (selected_mode == GameUI::GameMode::PvAI &&
                                 MEDIUM_RECT.contains(click_pos))
                        {
                            selected_difficulty = GameUI::Difficulty::Medium;
                        }
                        else if (selected_mode == GameUI::GameMode::PvAI &&
                                 HARD_RECT.contains(click_pos))
                        {
                            selected_difficulty = GameUI::Difficulty::Hard;
                        }
                        else if (START_RECT.contains(click_pos))
                        {
                            GameUI::set_game_mode(selected_mode);
                            GameUI::set_difficulty(selected_difficulty);
                            GameUI::start_new_game();
                            current_screen = AppScreen::Game;
                        }
                        else if (BACK_RECT.contains(click_pos))
                        {
                            current_screen = AppScreen::Home;
                        }
                    }
                    else if (current_screen == AppScreen::LoadGame)
                    {
                        if (LOAD_BACK_RECT.contains(click_pos))
                        {
                            current_screen = AppScreen::Home;
                        }
                        else
                        {
                            for (int slot = 1; slot <= 10; ++slot)
                            {
                                if (!get_load_slot_rect(slot).contains(click_pos))
                                {
                                    continue;
                                }

                                if (find_save_slot(saved_games, slot) == nullptr)
                                {
                                    break;
                                }

                                if (GameUI::load_game(slot))
                                {
                                    current_screen = AppScreen::Game;
                                }
                                break;
                            }
                        }
                    }
                    else if (current_screen == AppScreen::Options)
                    {
                        if (OPTIONS_BACK_RECT.contains(click_pos))
                        {
                            dragging_volume_slider = false;
                            current_screen = AppScreen::Home;
                        }
                        else if (OPTIONS_MUSIC_RECT.contains(click_pos))
                        {
                            if (GameUI::is_music_available())
                            {
                                GameUI::set_music_enabled(!GameUI::is_music_enabled());
                                GameUI::save_settings();
                            }
                        }
                        else if (OPTIONS_LANG_EN_RECT.contains(click_pos))
                        {
                            Loc::set_language(Language::English);
                            GameUI::save_settings();
                        }
                        else if (OPTIONS_LANG_VI_RECT.contains(click_pos))
                        {
                            Loc::set_language(Language::Vietnamese);
                            GameUI::save_settings();
                        }
                        else if (OPTIONS_SLIDER_HIT_RECT.contains(click_pos))
                        {
                            dragging_volume_slider = true;
                            music_volume = volume_from_mouse_x(mouse_pos.x);
                            GameUI::set_music_volume(music_volume);
                            GameUI::save_settings();
                        }
                    }
                    else if (current_screen == AppScreen::About)
                    {
                        if (ABOUT_BACK_RECT.contains(click_pos))
                        {
                            current_screen = AppScreen::Home;
                        }
                    }
                    else if (current_screen == AppScreen::Game)
                    {
                        if (GameUI::handle_mouse_click(mouse_x, mouse_y))
                        {
                            current_screen = AppScreen::Home;
                        }
                    }
                }
            }
        }

        // Screen rendering
        if (current_screen == AppScreen::Game)
        {
            GameUI::draw(window, font);
            continue;
        }

        if (current_screen == AppScreen::NewGame)
        {
            draw_new_game_screen(window, font, selected_mode, selected_difficulty);
            continue;
        }

        if (current_screen == AppScreen::LoadGame)
        {
            sf::String load_screen_msg = saved_games.empty()
                ? Loc::tr("No saved games found.", "Không tìm thấy ván cờ đã lưu.")
                : Loc::tr("Select a saved slot to load.", "Chọn ô đã lưu để nạp ván cờ.");
            draw_load_game_screen(window, font, saved_games, load_screen_msg);
            continue;
        }

        if (current_screen == AppScreen::Options)
        {
            draw_options_screen(
                window, font, music_volume,
                GameUI::is_music_enabled(),
                GameUI::is_music_available());
            continue;
        }

        if (current_screen == AppScreen::About)
        {
            draw_about_screen(window, font);
            continue;
        }

        // Render Home screen
        sf::Vector2f mouse_pos = window.mapPixelToCoords(sf::Mouse::getPosition(window));

        window.clear(sf::Color(22, 30, 46));

        draw_centered_text(
            window, font, Loc::tr("CARO CHESS", "CỜ CARO"), 55,
            {550.f, 125.f}, sf::Color(255, 215, 130));

        for (const Button& button : buttons)
        {
            sf::RectangleShape button_shape = button.shape;
            if (is_mouse_over(button.shape, mouse_pos))
            {
                button_shape.setFillColor(sf::Color(65, 95, 130));
            }

            window.draw(button_shape);

            sf::String label_text;
            if (button.label_key == "NEW_GAME") label_text = Loc::tr("NEW GAME", "VÁN MỚI");
            else if (button.label_key == "LOAD_GAME") label_text = Loc::tr("LOAD GAME", "TẢI VÁN");
            else if (button.label_key == "OPTIONS") label_text = Loc::tr("OPTIONS", "CÀI ĐẶT");
            else if (button.label_key == "ABOUT") label_text = Loc::tr("ABOUT", "GIỚI THIỆU");
            else if (button.label_key == "EXIT") label_text = Loc::tr("EXIT", "THOÁT");

            sf::Text label(font, label_text, 22);
            label.setFillColor(sf::Color::White);
            sf::FloatRect bounds = label.getLocalBounds();
            label.setOrigin({
                bounds.position.x + bounds.size.x / 2.f,
                bounds.position.y + bounds.size.y / 2.f
            });

            sf::Vector2f button_pos = button.shape.getPosition();
            sf::Vector2f button_size = button.shape.getSize();
            label.setPosition({
                button_pos.x + button_size.x / 2.f,
                button_pos.y + button_size.y / 2.f
            });

            window.draw(label);
        }

        window.display();
    }

    return 0;
}
