#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
#include <vector>
#include <cmath>
#include <ctime>
#include <cstdlib>
#include <string>
#include <algorithm>
#include <cstdint>

// Bubble settings
const int BUBBLE_RADIUS = 18;
const int GRID_ROWS = 10;
const int GRID_COLS = 12;
const int BUBBLE_COLORS = 5;
const int WINDOW_WIDTH = GRID_COLS * BUBBLE_RADIUS * 2;
const int WINDOW_HEIGHT = 700;
const int MAX_BUBBLE_COLORS = 7;
const int MAX_START_ROWS = 8;

// Shooter settings
const float SHOOTER_Y = WINDOW_HEIGHT - 50;
const float SHOOTER_SPEED = 2.0f;
const float SHOOTER_MIN_ANGLE = 20.0f;
const float SHOOTER_MAX_ANGLE = 160.0f;

// Game states
enum class GameState { Start, Playing, Paused, GameOver, LevelTransition };
enum class AppPage { MainMenu, Instructions, Game };

// Bubble struct with animation
struct Bubble {
    sf::CircleShape shape;
    int color;
    bool active;
    float popAnim; // 1.0 = normal, 0.0 = gone
    Bubble(float x, float y, int color) : shape(BUBBLE_RADIUS), color(color), active(true), popAnim(1.0f) {
        shape.setOrigin(sf::Vector2f(BUBBLE_RADIUS, BUBBLE_RADIUS));
        shape.setPosition(sf::Vector2f(x, y));
        shape.setOutlineThickness(2);
        shape.setOutlineColor(sf::Color::Black);
        switch (color) {
            case 0: shape.setFillColor(sf::Color::Red); break;
            case 1: shape.setFillColor(sf::Color::Green); break;
            case 2: shape.setFillColor(sf::Color::Blue); break;
            case 3: shape.setFillColor(sf::Color::Yellow); break;
            case 4: shape.setFillColor(sf::Color(255, 105, 180)); break; // Pink
            case 5: shape.setFillColor(sf::Color(255, 140, 0)); break; // Orange
            case 6: shape.setFillColor(sf::Color(128, 0, 255)); break; // Purple
        }
    }
};

// Helper: get grid position
sf::Vector2f getGridPosition(int row, int col) {
    float x = BUBBLE_RADIUS + col * BUBBLE_RADIUS * 2 + (row % 2) * BUBBLE_RADIUS;
    float y = BUBBLE_RADIUS + row * BUBBLE_RADIUS * 2;
    return sf::Vector2f(x, y);
}

// Helper: distance
float dist(const sf::Vector2f& a, const sf::Vector2f& b) {
    return std::sqrt((a.x-b.x)*(a.x-b.x) + (a.y-b.y)*(a.y-b.y));
}

// Helper: draw rounded rectangle
void drawRoundedRect(sf::RenderWindow& window, sf::FloatRect rect, float radius, sf::Color fill, sf::Color outline, float outlineThickness) {
    sf::RectangleShape box(sf::Vector2f(rect.size.x-2*radius, rect.size.y));
    box.setPosition(sf::Vector2f(rect.position.x+radius, rect.position.y));
    box.setFillColor(fill);
    box.setOutlineColor(outline);
    box.setOutlineThickness(outlineThickness);
    window.draw(box);
    box.setSize(sf::Vector2f(rect.size.x, rect.size.y-2*radius));
    box.setPosition(sf::Vector2f(rect.position.x, rect.position.y+radius));
    window.draw(box);
    for (int i=0; i<4; ++i) {
        sf::CircleShape corner(radius);
        corner.setFillColor(fill);
        corner.setOutlineColor(outline);
        corner.setOutlineThickness(outlineThickness);
        float x = rect.position.x + ((i==1||i==2)?rect.size.x-radius:radius);
        float y = rect.position.y + ((i>=2)?rect.size.y-radius:radius);
        corner.setPosition(sf::Vector2f(x-radius, y-radius));
        window.draw(corner);
    }
}

// Helper: draw vertical gradient background
void drawGradient(sf::RenderWindow& window, sf::Color top, sf::Color bottom) {
    sf::VertexArray bg(sf::PrimitiveType::TriangleStrip, 4);
    bg[0].position = sf::Vector2f(0,0); bg[0].color = top;
    bg[1].position = sf::Vector2f(WINDOW_WIDTH,0); bg[1].color = top;
    bg[2].position = sf::Vector2f(0,WINDOW_HEIGHT); bg[2].color = bottom;
    bg[3].position = sf::Vector2f(WINDOW_WIDTH,WINDOW_HEIGHT); bg[3].color = bottom;
    window.draw(bg);
}

// Main
int main() {
    std::srand(static_cast<unsigned>(std::time(nullptr)));
    sf::RenderWindow window(sf::VideoMode(sf::Vector2u(WINDOW_WIDTH, WINDOW_HEIGHT)), "Bubble Shooter");
    window.setFramerateLimit(60);

    // Game variables
    int score = 0;
    int level = 1;
    // Start with fewer rows and colors for easier level 1
    int startRows = 3; // Level 1: 3 rows
    int numColors = 3; // Level 1: 3 colors
    sf::Font font;
    if (!font.openFromFile("arial.ttf")) {
        printf("Failed to load font!\n");
    }
    GameState state = GameState::Start;
    AppPage page = AppPage::MainMenu;
    int menuSelection = 0; // 0: Play, 1: Instructions, 2: Quit
    bool win = false;
    bool paused = false;
    float popAnimSpeed = 0.15f;
    float levelTransitionTimer = 0.0f;

    // Sounds
    sf::SoundBuffer popBuf, shootBuf, levelupBuf;
    if (!popBuf.loadFromFile("pop.wav")) {
        printf("Failed to load pop.wav!\n");
    }
    if (!shootBuf.loadFromFile("shoot.wav")) {
        printf("Failed to load shoot.wav!\n");
    }
    if (!levelupBuf.loadFromFile("levelup.wav")) {
        printf("Failed to load levelup.wav!\n");
    }
    sf::Sound popSound(popBuf), shootSound(shootBuf), levelupSound(levelupBuf);

    // Bubble grid
    std::vector<std::vector<Bubble*>> grid(GRID_ROWS, std::vector<Bubble*>(GRID_COLS, nullptr));
    auto resetGrid = [&]() {
        for (int row = 0; row < GRID_ROWS; ++row)
            for (int col = 0; col < GRID_COLS - (row % 2); ++col)
                if (grid[row][col]) { delete grid[row][col]; grid[row][col] = nullptr; }
        for (int row = 0; row < startRows; ++row) {
            for (int col = 0; col < GRID_COLS - (row % 2); ++col) {
                int color = std::rand() % numColors;
                sf::Vector2f pos = getGridPosition(row, col);
                grid[row][col] = new Bubble(pos.x, pos.y, color);
            }
        }
    };
    resetGrid();

    // Shooter
    float shooterAngle = 90.0f;
    float shooterTargetAngle = 90.0f;
    int nextColor = std::rand() % numColors;
    Bubble* shotBubble = nullptr;
    sf::Vector2f shotVelocity(0,0);
    bool shotAnim = false;

    // Main loop
    while (window.isOpen()) {
        while (auto event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>())
                window.close();

            // --- App Page Navigation ---
            if (page == AppPage::MainMenu && event->is<sf::Event::KeyPressed>()) {
                if (auto keyEvent = event->getIf<sf::Event::KeyPressed>()) {
                    if (keyEvent->code == sf::Keyboard::Key::Up) {
                        menuSelection = (menuSelection + 2) % 3;
                    } else if (keyEvent->code == sf::Keyboard::Key::Down) {
                        menuSelection = (menuSelection + 1) % 3;
                    } else if (keyEvent->code == sf::Keyboard::Key::Enter || keyEvent->code == sf::Keyboard::Key::Space) {
                        if (menuSelection == 0) { // Play
                            page = AppPage::Game;
                            state = GameState::Start;
                        } else if (menuSelection == 1) { // Instructions
                            page = AppPage::Instructions;
                        } else if (menuSelection == 2) { // Quit
                            window.close();
                        }
                    } else if (keyEvent->code == sf::Keyboard::Key::Escape) {
                        window.close();
                    }
                }
            } else if (page == AppPage::Instructions && event->is<sf::Event::KeyPressed>()) {
                if (auto keyEvent = event->getIf<sf::Event::KeyPressed>()) {
                    if (keyEvent->code == sf::Keyboard::Key::Escape || keyEvent->code == sf::Keyboard::Key::Backspace) {
                        page = AppPage::MainMenu;
                    }
                }
            } else if (page == AppPage::Game) {
                // --- Game Event Handling ---
                if (state == GameState::Playing && event->is<sf::Event::KeyPressed>()) {
                    if (auto keyEvent = event->getIf<sf::Event::KeyPressed>(); keyEvent && keyEvent->code == sf::Keyboard::Key::P) {
                        paused = !paused;
                        state = paused ? GameState::Paused : GameState::Playing;
                    }
                }
                if (state == GameState::Start && event->is<sf::Event::KeyPressed>()) {
                    if (auto keyEvent = event->getIf<sf::Event::KeyPressed>(); keyEvent && (keyEvent->code == sf::Keyboard::Key::Space || keyEvent->code == sf::Keyboard::Key::Enter)) {
                        state = GameState::Playing;
                    }
                    if (auto keyEvent = event->getIf<sf::Event::KeyPressed>(); keyEvent && keyEvent->code == sf::Keyboard::Key::Escape) {
                        page = AppPage::MainMenu;
                    }
                }
                if (state == GameState::GameOver && event->is<sf::Event::KeyPressed>()) {
                    if (auto keyEvent = event->getIf<sf::Event::KeyPressed>()) {
                        if (keyEvent->code == sf::Keyboard::Key::R) {
                            score = 0; level = 1; startRows = 5; numColors = BUBBLE_COLORS;
                            resetGrid();
                            state = GameState::Start;
                        } else if (keyEvent->code == sf::Keyboard::Key::Escape) {
                            page = AppPage::MainMenu;
                        }
                    }
                }
                if (state == GameState::Paused && event->is<sf::Event::KeyPressed>()) {
                    if (auto keyEvent = event->getIf<sf::Event::KeyPressed>(); keyEvent && keyEvent->code == sf::Keyboard::Key::P) {
                        paused = false;
                        state = GameState::Playing;
                    }
                }
            }
        }

        if (page == AppPage::Game && state == GameState::Playing && !paused) {
            // Controls (smooth angle, less sharp)
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Left)) {
                shooterTargetAngle -= SHOOTER_SPEED;
                if (shooterTargetAngle < SHOOTER_MIN_ANGLE) shooterTargetAngle = SHOOTER_MIN_ANGLE;
            }
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Right)) {
                shooterTargetAngle += SHOOTER_SPEED;
                if (shooterTargetAngle > SHOOTER_MAX_ANGLE) shooterTargetAngle = SHOOTER_MAX_ANGLE;
            }
            // Smoother interpolation
            shooterAngle += (shooterTargetAngle - shooterAngle) * 0.12f;
            if (std::abs(shooterTargetAngle - shooterAngle) < 0.1f) shooterAngle = shooterTargetAngle;

            if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Space) && !shotBubble && !shotAnim) {
                // Shoot
                shotBubble = new Bubble(WINDOW_WIDTH/2, SHOOTER_Y, nextColor);
                float rad = shooterAngle * 3.14159f / 180.0f;
                shotVelocity = sf::Vector2f(std::cos(rad), -std::sin(rad)) * 8.0f;
                nextColor = std::rand() % numColors;
                shootSound.play();
                shotAnim = true;
            }
        }

        // Move shot bubble
        if (shotBubble) {
            shotBubble->shape.move(shotVelocity);
            sf::Vector2f pos = shotBubble->shape.getPosition();
            // Bounce off walls
            if (pos.x < BUBBLE_RADIUS || pos.x > WINDOW_WIDTH - BUBBLE_RADIUS)
                shotVelocity.x = -shotVelocity.x;
            // Check collision with grid or top
            bool stuck = false;
            if (pos.y < BUBBLE_RADIUS) stuck = true;
            else {
                for (int row = 0; row < GRID_ROWS; ++row) {
                    for (int col = 0; col < GRID_COLS - (row % 2); ++col) {
                        if (grid[row][col] && dist(pos, grid[row][col]->shape.getPosition()) < BUBBLE_RADIUS*2-2) {
                            stuck = true;
                            break;
                        }
                    }
                    if (stuck) break;
                }
            }

            if (stuck) {
                // Snap to grid
                int bestRow = 0, bestCol = 0;
                float minDist = 1e9;
                for (int row = 0; row < GRID_ROWS; ++row) {
                    for (int col = 0; col < GRID_COLS - (row % 2); ++col) {
                        sf::Vector2f gridPos = getGridPosition(row, col);
                        float d = dist(pos, gridPos);
                        if (d < minDist && !grid[row][col]) {
                            minDist = d;
                            bestRow = row;
                            bestCol = col;
                        }
                    }
                }
                if (minDist < BUBBLE_RADIUS*2) {
                    grid[bestRow][bestCol] = shotBubble;
                    shotBubble->shape.setPosition(getGridPosition(bestRow, bestCol));
                } else {
                    // If no close spot, put at top
                    for (int col = 0; col < GRID_COLS; ++col) {
                        if (!grid[0][col]) {
                            grid[0][col] = shotBubble;
                            shotBubble->shape.setPosition(getGridPosition(0, col));
                            bestRow = 0;
                            bestCol = col;
                            break;
                        }
                    }
                }

                // --- Check for cluster matches (classic flood fill, any direction) ---
                int color = shotBubble->color;
                std::vector<std::pair<int,int>> toPop;
                std::vector<std::vector<bool>> visited(GRID_ROWS, std::vector<bool>(GRID_COLS, false));
                std::vector<std::pair<int,int>> stack;
                stack.push_back({bestRow, bestCol});
                while (!stack.empty()) {
                    auto [r, c] = stack.back(); stack.pop_back();
                    if (r < 0 || r >= GRID_ROWS || c < 0 || c >= GRID_COLS - (r % 2)) continue;
                    if (visited[r][c]) continue;
                    if (!grid[r][c] || grid[r][c]->color != color) continue;
                    visited[r][c] = true;
                    toPop.push_back({r, c});
                    // 6 directions for hex grid
                    int dr[6] = {-1,-1,0,0,1,1};
                    int dc_even[6] = {-1,0,-1,1,-1,0};
                    int dc_odd[6]  = {0,1,-1,1,0,1};
                    int* dc = (r%2==0) ? dc_even : dc_odd;
                    for (int d=0; d<6; ++d) {
                        int nr = r+dr[d], nc = c+dc[d];
                        stack.push_back({nr, nc});
                    }
                }
                if (toPop.size() >= 3) {
                    score += (int)toPop.size() * 10 * level;
                    for (auto [r, c] : toPop) {
                        if (grid[r][c]) {
                            grid[r][c]->popAnim = 0.99f; // Start pop animation
                        }
                    }
                    popSound.play();
                }
                shotAnim = false;
                shotBubble = nullptr;
            }
        }

        // Animate popping
        for (int row = 0; row < GRID_ROWS; ++row) {
            for (int col = 0; col < GRID_COLS - (row % 2); ++col) {
                if (grid[row][col] && grid[row][col]->popAnim < 1.0f) {
                    grid[row][col]->popAnim -= popAnimSpeed;
                    if (grid[row][col]->popAnim <= 0.0f) {
                        delete grid[row][col];
                        grid[row][col] = nullptr;
                    }
                }
            }
        }

        // Check for game over
        bool gameOver = false;
        for (int col = 0; col < GRID_COLS; ++col) {
            if (grid[GRID_ROWS-1][col]) gameOver = true;
        }

        // Check for win
        win = true;
        for (int row = 0; row < GRID_ROWS; ++row)
            for (int col = 0; col < GRID_COLS - (row % 2); ++col)
                if (grid[row][col]) win = false;
        if (win && state == GameState::Playing) {
            state = GameState::LevelTransition;
            levelupSound.play();
            levelTransitionTimer = 0.0f;
        }
        if (gameOver && state == GameState::Playing) {
            state = GameState::GameOver;
        }

        // Level up: ramp up difficulty more gradually
        if (state == GameState::LevelTransition) {
            levelTransitionTimer += 0.02f;
            if (levelTransitionTimer > 2.0f) {
                level++;
                // Increase rows and colors more slowly for a smoother difficulty curve
                startRows = std::min(MAX_START_ROWS, 3 + (level+1)/2); // +1 so level 2 = 4 rows, level 3 = 4, level 4 = 5, etc.
                numColors = std::min(MAX_BUBBLE_COLORS, 3 + (level-1)/2); // 3 colors at level 1, 3 at 2, 4 at 3, 4 at 4, 5 at 5, etc.
                resetGrid();
                state = GameState::Playing;
            }
        }

        // Draw
        window.clear();
        drawGradient(window, sf::Color(20,30,60), sf::Color(10,10,20));

        // Draw grid
        for (int row = 0; row < GRID_ROWS; ++row) {
            for (int col = 0; col < GRID_COLS - (row % 2); ++col) {
                if (grid[row][col]) {
                    float anim = grid[row][col]->popAnim;
                    grid[row][col]->shape.setScale(sf::Vector2f(anim, anim));
                    auto fill = grid[row][col]->shape.getFillColor();
                    grid[row][col]->shape.setFillColor(sf::Color(fill.r, fill.g, fill.b, static_cast<std::uint8_t>(255*anim)));
                    window.draw(grid[row][col]->shape);
                }
            }
        }

        // --- PAGE DRAWING ---
        if (page == AppPage::MainMenu) {
            drawGradient(window, sf::Color(20,30,60), sf::Color(10,10,20));
            // Removed rectangle background for cleaner UI
            sf::Text title(font, "Bubble Shooter", 54);
            title.setFillColor(sf::Color(135,206,250));
            title.setPosition(sf::Vector2f(WINDOW_WIDTH/2-160, WINDOW_HEIGHT/2-140));
            window.draw(title);
            std::vector<std::string> options = {"Play", "Instructions", "Quit"};
            for (int i = 0; i < 3; ++i) {
                sf::Text opt(font, options[i], 36);
                opt.setFillColor(i == menuSelection ? sf::Color(255,255,255) : sf::Color(135,206,250));
                opt.setStyle(i == menuSelection ? sf::Text::Bold : sf::Text::Regular);
                opt.setPosition(sf::Vector2f(WINDOW_WIDTH/2-80, WINDOW_HEIGHT/2-30 + i*60));
                window.draw(opt);
            }
            sf::Text hint(font, "Use UP/DOWN, ENTER to select", 22);
            hint.setFillColor(sf::Color(200,200,255));
            hint.setPosition(sf::Vector2f(WINDOW_WIDTH/2-120, WINDOW_HEIGHT/2+160));
            window.draw(hint);
        } else if (page == AppPage::Instructions) {
            drawGradient(window, sf::Color(20,30,60), sf::Color(10,10,20));
            // Use smaller corner radius and more padding
            const float boxWidth = 480;
            const float boxHeight = 360;
            const float boxRadius = 16;
            const float boxX = WINDOW_WIDTH/2 - boxWidth/2;
            const float boxY = WINDOW_HEIGHT/2 - boxHeight/2;
            drawRoundedRect(window, sf::FloatRect(sf::Vector2f(boxX, boxY), sf::Vector2f(boxWidth, boxHeight)), boxRadius, sf::Color(30,40,60,230), sf::Color(135,206,250), 4);
            // Title
            sf::Text title(font, "How to Play", 44);
            title.setFillColor(sf::Color(135,206,250));
            title.setStyle(sf::Text::Bold);
            title.setPosition(sf::Vector2f(boxX + 32, boxY + 18));
            window.draw(title);
            // Instructions text
            std::string instr =
                "- Aim with LEFT/RIGHT arrows (hold for smooth move)\n"
                "- Press SPACE to shoot\n"
                "- Match 3+ bubbles of the same color to pop\n"
                "- Clear all bubbles to win the level\n"
                "- Press P to pause, R to restart, ESC to quit\n"
                "\nPress ESC or BACKSPACE to return to menu.";
            sf::Text instrText(font, instr, 26);
            instrText.setFillColor(sf::Color(200,200,255));
            instrText.setPosition(sf::Vector2f(boxX + 28, boxY + 80));
            window.draw(instrText);
        } else if (page == AppPage::Game) {
            // --- GAME PAGE DRAWING ---
            // Draw shooter (sky blue border, drop shadow)
            sf::RectangleShape shooter(sf::Vector2f(6, 40));
            shooter.setOrigin(sf::Vector2f(3, 38));
            shooter.setPosition(sf::Vector2f(WINDOW_WIDTH/2, SHOOTER_Y));
            shooter.setRotation(sf::degrees(-shooterAngle+90));
            shooter.setFillColor(sf::Color(220, 220, 255));
            shooter.setOutlineThickness(4);
            shooter.setOutlineColor(sf::Color(135, 206, 250));
            // Shadow
            sf::RectangleShape shooterShadow = shooter;
            shooterShadow.move(sf::Vector2f(4, 4));
            shooterShadow.setFillColor(sf::Color(0,0,0,80));
            shooterShadow.setOutlineColor(sf::Color(0,0,0,60));
            window.draw(shooterShadow);
            window.draw(shooter);

            // Draw laser/aiming guide
            if (state == GameState::Playing || state == GameState::Start) {
                sf::Vector2f start(WINDOW_WIDTH/2, SHOOTER_Y - 38);
                float rad = shooterAngle * 3.14159f / 180.0f;
                sf::Vector2f dir(std::cos(rad), -std::sin(rad));
                sf::Vector2f pos = start;
                sf::Vector2f vel = dir * 1000.0f; // long enough
                int bounces = 0;
                std::vector<sf::Vector2f> points;
                points.push_back(pos);
                // Simulate bounces (walls only)
                while (bounces < 2) {
                    float t = 1.0f;
                    float nextX = (vel.x > 0) ? (WINDOW_WIDTH - BUBBLE_RADIUS - pos.x) / vel.x : (BUBBLE_RADIUS - pos.x) / vel.x;
                    float nextY = (vel.y < 0) ? (BUBBLE_RADIUS - pos.y) / vel.y : 1e6f;
                    if (nextX > 0 && nextX < t) t = nextX;
                    if (nextY > 0 && nextY < t) t = nextY;
                    pos += vel * t;
                    points.push_back(pos);
                    if (t == nextX) { vel.x = -vel.x; bounces++; }
                    else break;
                }
                sf::VertexArray laser(sf::PrimitiveType::LineStrip, points.size());
                for (size_t i = 0; i < points.size(); ++i) {
                    laser[i].position = points[i];
                    laser[i].color = sf::Color(255, 0, 0, 120);
                }
                window.draw(laser);
            }

        // Draw next bubble area (rounded, sky blue)
        drawRoundedRect(window, sf::FloatRect(sf::Vector2f(WINDOW_WIDTH-80, WINDOW_HEIGHT-80), sf::Vector2f(70, 70)), 18, sf::Color(30, 40, 60), sf::Color(135, 206, 250), 4);
        Bubble preview(WINDOW_WIDTH-45, WINDOW_HEIGHT-45, nextColor);
        window.draw(preview.shape);

        // Draw shot bubble
        if (shotBubble) window.draw(shotBubble->shape);

        // Draw score and level
        if (font.getInfo().family != "") {
            sf::Text scoreText(font, "Score: " + std::to_string(score), 28);
            scoreText.setFillColor(sf::Color(135, 206, 250));
            scoreText.setPosition(sf::Vector2f(20, 10));
            window.draw(scoreText);
            sf::Text levelText(font, "Level: " + std::to_string(level), 28);
            levelText.setFillColor(sf::Color(200, 200, 255));
            levelText.setPosition(sf::Vector2f(WINDOW_WIDTH-180, 10));
            window.draw(levelText);
        }

        // Draw overlays
        if (state == GameState::Start) {
            // Removed rectangle background for cleaner UI
            sf::Text title(font, "Bubble Shooter", 48);
            title.setFillColor(sf::Color(135,206,250));
            title.setPosition(sf::Vector2f(WINDOW_WIDTH/2-160, WINDOW_HEIGHT/2-110));
            window.draw(title);
            sf::Text instr(font, "Press SPACE to Play", 28);
            instr.setFillColor(sf::Color(200,200,255));
            instr.setPosition(sf::Vector2f(WINDOW_WIDTH/2-120, WINDOW_HEIGHT/2-40));
            window.draw(instr);
        }
        if (state == GameState::Paused) {
            // Removed rectangle background for cleaner UI
            sf::Text pausedText(font, "Paused", 40);
            pausedText.setFillColor(sf::Color(135,206,250));
            pausedText.setPosition(sf::Vector2f(WINDOW_WIDTH/2-70, WINDOW_HEIGHT/2-50));
            window.draw(pausedText);
            sf::Text instr(font, "Press P to Resume", 24);
            instr.setFillColor(sf::Color(200,200,255));
            instr.setPosition(sf::Vector2f(WINDOW_WIDTH/2-90, WINDOW_HEIGHT/2+10));
            window.draw(instr);
        }
        if (state == GameState::GameOver) {
            // Removed rectangle background for cleaner UI
            sf::Text overText(font, "Game Over", 48);
            overText.setFillColor(sf::Color::Cyan);
            overText.setPosition(sf::Vector2f(WINDOW_WIDTH/2-120, WINDOW_HEIGHT/2-110));
            window.draw(overText);
            sf::Text scoreText(font, "Score: " + std::to_string(score), 32);
            scoreText.setFillColor(sf::Color(135,206,250));
            scoreText.setPosition(sf::Vector2f(WINDOW_WIDTH/2-80, WINDOW_HEIGHT/2-40));
            window.draw(scoreText);
            sf::Text instr(font, "R: Restart   ESC: Quit", 24);
            instr.setFillColor(sf::Color(200,200,255));
            instr.setPosition(sf::Vector2f(WINDOW_WIDTH/2-110, WINDOW_HEIGHT/2+20));
            window.draw(instr);
        }
        if (state == GameState::LevelTransition) {
            // Removed rectangle background for cleaner UI
            sf::Text nextText(font, "Level " + std::to_string(level+1), 44);
            nextText.setFillColor(sf::Color(135,206,250));
            nextText.setPosition(sf::Vector2f(WINDOW_WIDTH/2-80, WINDOW_HEIGHT/2-60));
            window.draw(nextText);
            sf::Text instr(font, "Get Ready!", 28);
            instr.setFillColor(sf::Color(200,200,255));
            instr.setPosition(sf::Vector2f(WINDOW_WIDTH/2-60, WINDOW_HEIGHT/2));
            window.draw(instr);
        }
        // <-- Insert missing closing brace here to close 'if (page == AppPage::Game)' block
    }
    window.display();
    }

    // Cleanup
    for (int row = 0; row < GRID_ROWS; ++row)
        for (int col = 0; col < GRID_COLS - (row % 2); ++col)
            if (grid[row][col]) delete grid[row][col];
    return 0;
}