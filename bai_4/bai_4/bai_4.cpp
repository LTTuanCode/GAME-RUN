// == Thư Viện ==
#include <SFML/Graphics.hpp>
#include <iostream>
#include <string>
#include <sstream>
#include <vector>
#include <cstdlib>
#include <ctime>
#include <algorithm>

// == Lớp Animation == (giữ nguyên của bạn)
class Animation : public sf::Sprite {
private:
    sf::Vector2i m_frameNum, m_currentFrame, m_rectSize, m_rectUV;
    sf::IntRect  m_rect;
    float m_frameTime, m_currentTime;
public:
    Animation(sf::Texture& texture, sf::Vector2i frameNum, float frameTime) {
        m_frameNum = frameNum; m_frameTime = frameTime;
        this->setTexture(texture);
        m_currentFrame = sf::Vector2i(0, 0); m_currentTime = 0.f;
        CalculateRectSize(); CalculateRectUV(); ApplyRect();
        this->setOrigin(m_rectSize.x / 2.f, m_rectSize.y / 2.f);
    }
    void CalculateRectSize() {
        sf::Vector2i sz(this->getTexture()->getSize().x, this->getTexture()->getSize().y);
        m_rectSize.x = sz.x / m_frameNum.x; m_rectSize.y = sz.y / m_frameNum.y;
    }
    void CalculateRectUV() {
        m_rectUV.x = m_currentFrame.x * m_rectSize.x;
        m_rectUV.y = m_currentFrame.y * m_rectSize.y;
    }
    void ApplyRect() { m_rect = sf::IntRect(m_rectUV, m_rectSize); this->setTextureRect(m_rect); }
    void Update(float dt) {
        m_currentTime += dt;
        if (m_currentTime >= m_frameTime) {
            m_currentFrame.x = (m_currentFrame.x + 1) % m_frameNum.x;
            CalculateRectUV(); ApplyRect();
            m_currentTime -= m_frameTime;
        }
    }
    void ResetToFirstFrame() {
        m_currentFrame.x = 0; m_currentTime = 0.f;
        CalculateRectUV(); ApplyRect();
    }
};

// == Lớp Player == (giữ nguyên của bạn)
class Player : public Animation {
private:
    std::string m_name;
    float m_hp, m_maxHp;
public:
    Player(sf::Texture& texture, sf::Vector2i frameNum, float frameTime, std::string n, float mhp)
        : Animation(texture, frameNum, frameTime) {
        m_name = n; m_maxHp = mhp; m_hp = m_maxHp;
    }
    void takeDamage(float amount) { m_hp -= amount; if (m_hp < 0) m_hp = 0; }
    void resetHP() { m_hp = m_maxHp; } // ← thêm để reset khi chơi lại
    bool isDead() { return m_hp <= 0.f; } // ← thêm để kiểm tra chết
    float getHpPercentage() {
        if (m_maxHp <= 0.f) return 0.f;
        return m_hp / m_maxHp;
    }
};

// ==============================================================================
// == SỬA LỖI TẠI ĐÂY: Truyền thêm speedIncreaseTimer vào tham số của hàm Reset ==
// ==============================================================================
void ResetGame(Player& player, std::vector<sf::RectangleShape>& obstacles,
    float& velocityY, bool& isGrounded,
    float& obstacleSpeed, float& spawnTimer, float& gameTime, float& speedIncreaseTimer) { // ← Đã thêm tham số cuối cùng
    player.resetHP();
    player.setPosition(100.f, 400.f);
    player.setScale(3.f, 3.f);
    obstacles.clear();   // xóa hết vật cản
    velocityY = 0.f;
    isGrounded = true;
    obstacleSpeed = 250.f;
    spawnTimer = 0.f;
    gameTime = 0.f;

    speedIncreaseTimer = 0.f;
}

int main() {
    srand(static_cast<unsigned int>(time(0)));

    int length = 1920, width = 1080;

    // -- Biến game (giữ nguyên của bạn) --
    float speed = 300.f;
    float velocityY = 0.f;
    float gravity = 800.f;
    float jumpForce = -520.f;
    bool  isGrounded = true; 
    float groundY = 400.f;

    std::vector<sf::RectangleShape> obstacles;
    float obstacleSpeed = 250.f;
    float spawnTimer = 0.f;
    float spawnInterval = 2.0f;
    float gameTime = 0.f;
    float bestTime = 0.f; // Lưu thời gian chơi lâu nhất.
    sf::Clock clock;

    float speedIncreaseTimer = 0.f; // Bộ đếm chu kỳ 10 giây để tăng tốc

    // -- Cửa sổ --
    sf::RenderWindow window(sf::VideoMode(length, width), "Runner Game");
    window.setFramerateLimit(60);
    window.setKeyRepeatEnabled(false);

    // -- Texture & Player (giữ nguyên) --
    sf::Texture texture;
    if (!texture.loadFromFile("assets/Run.png")) { return 1; }

    Player player(texture, sf::Vector2i(8, 1), 0.09f, "Tuan", 10);
    player.setScale(3.f, 3.f);
    player.setPosition(100, groundY);

    // -- Hitbox --
    sf::RectangleShape hitbox(sf::Vector2f(40.f, 80.f));
    hitbox.setFillColor(sf::Color::Transparent);
    hitbox.setOutlineThickness(0.f);
    hitbox.setOrigin(20.f, 40.f);

    // -- HP Bar (sửa origin) --
    sf::RectangleShape hpBackground(sf::Vector2f(60.f, 8.f));
    hpBackground.setFillColor(sf::Color::Red);
    sf::RectangleShape hpBar(sf::Vector2f(60.f, 8.f));
    hpBar.setFillColor(sf::Color::Green);

    // -- Mặt đất --
    sf::RectangleShape ground(sf::Vector2f(length, 5.f));
    ground.setFillColor(sf::Color::White);
    ground.setPosition(0.f, groundY + 30.f);

    // -- Font --
    sf::Font font;
    if (!font.loadFromFile("assets/AdobeHeitiStd-Regular.otf")) { return 1; }

    // -- Text thời gian (giữ nguyên) --
    sf::RectangleShape timeBox(sf::Vector2f(250.f, 60.f));
    timeBox.setFillColor(sf::Color(0, 0, 0, 150));
    timeBox.setPosition(30.f, 35.f);
    sf::Text timeText;
    timeText.setFont(font);
    timeText.setCharacterSize(35);
    timeText.setFillColor(sf::Color::White);
    timeText.setStyle(sf::Text::Bold);
    timeText.setPosition(40.f, 40.f);

    // -- Text tốc độ vật cản --
    sf::RectangleShape speedBox(sf::Vector2f(210.f, 60.f));
    speedBox.setFillColor(sf::Color(0, 0, 0, 150));
    speedBox.setPosition(300.f, 35.f);
    sf::Text speedText;
    speedText.setFont(font);
    speedText.setCharacterSize(35);
    speedText.setFillColor(sf::Color::White);
    speedText.setStyle(sf::Text::Bold);
    speedText.setPosition(310.f, 40.f);

    // -- Cấu hình giao diện chữ cho màn hình Pause --
    sf::Text pauseTitle;
    pauseTitle.setFont(font);
    pauseTitle.setString(L"GAME PAUSED");
    pauseTitle.setCharacterSize(80);
    pauseTitle.setFillColor(sf::Color(255, 165, 0)); // Màu cam đặc trưng cho Pause
    pauseTitle.setStyle(sf::Text::Bold);
    pauseTitle.setPosition(620.f, 350.f);

    sf::Text pauseSub;
    pauseSub.setFont(font);
    pauseSub.setString(L"Nhan P de tiep tuc choi");
    pauseSub.setCharacterSize(40);
    pauseSub.setFillColor(sf::Color::White);
    pauseSub.setPosition(640.f, 500.f);

    // =============================================
    // == Text cho Menu & GameOver  ==
    // =============================================

    // -- Menu --
    sf::Text menuTitle;
    menuTitle.setFont(font);
    menuTitle.setString(L"RUNNER GAME");
    menuTitle.setCharacterSize(80);
    menuTitle.setFillColor(sf::Color::Yellow);
    menuTitle.setStyle(sf::Text::Bold);
    menuTitle.setPosition(600.f, 350.f);

    sf::Text menuSub;
    menuSub.setFont(font);
    menuSub.setString(L"Nhan ENTER de bat dau");
    menuSub.setCharacterSize(40);
    menuSub.setFillColor(sf::Color::White);
    menuSub.setPosition(650.f, 500.f);

    // -- GameOver --
    sf::Text gameOverTitle;
    gameOverTitle.setFont(font);
    gameOverTitle.setString(L"GAME OVER");
    gameOverTitle.setCharacterSize(80);
    gameOverTitle.setFillColor(sf::Color::Red);
    gameOverTitle.setStyle(sf::Text::Bold);
    gameOverTitle.setPosition(650.f, 350.f);

    sf::Text gameOverSub;
    gameOverSub.setFont(font);
    gameOverSub.setString(L"Nhan ENTER de choi lai");
    gameOverSub.setCharacterSize(40);
    gameOverSub.setFillColor(sf::Color::White);
    gameOverSub.setPosition(630.f, 500.f);

    sf::Text finalTimeText; // hiện thời gian sống được
    finalTimeText.setFont(font);
    finalTimeText.setCharacterSize(40);
    finalTimeText.setFillColor(sf::Color::Yellow);
    finalTimeText.setPosition(700.f, 600.f);

    // -- Thời gian kỷ lục --
    sf::Text bestTimeText;  // Để tạo font, cỡ chữ, màu sắc cho kỷ lục
    bestTimeText.setFont(font);
    bestTimeText.setCharacterSize(40);
    bestTimeText.setFillColor(sf::Color::Cyan); // Màu xanh lam cho nổi bật
    bestTimeText.setPosition(700.f, 660.f);     // Đặt ở tọa độ Y = 660 (ngay dưới thời gian lượt chơi)

    // =============================================
    // == Game State ==
    // =============================================
    enum class GameState { Menu, Playing, Paused, GameOver };
    GameState state = GameState::Menu;

    // -- Vòng lặp --
    while (window.isOpen()) {
        float deltaTime = clock.restart().asSeconds();

        // ── Sự kiện ──
        sf::Event event;
        while (window.pollEvent(event)) {
            if (event.type == sf::Event::Closed) window.close();

            if (event.type == sf::Event::KeyPressed) {

                // ==============================================================================
                // == Truyền thêm biến speedIncreaseTimer vào cuối hàm gọi Reset ==
                // ==============================================================================
                // Menu → Playing
                if (state == GameState::Menu &&
                    event.key.code == sf::Keyboard::Enter) {
                    ResetGame(player, obstacles, velocityY, isGrounded,
                        obstacleSpeed, spawnTimer, gameTime, speedIncreaseTimer); 
                    state = GameState::Playing;
                }

                // Paused → on/off
                if (event.key.code == sf::Keyboard::P) {
                    if (state == GameState::Playing) {
                        state = GameState::Paused; // Nếu đang chơi -> Chuyển sang Tạm dừng
                    }
                    else if (state == GameState::Paused) {
                        state = GameState::Playing; // Nếu đang tạm dừng -> Quay lại Chơi tiếp
                    }
                }

                // GameOver → Playing
                if (state == GameState::GameOver &&
                    event.key.code == sf::Keyboard::Enter) {
                    ResetGame(player, obstacles, velocityY, isGrounded,
                        obstacleSpeed, spawnTimer, gameTime, speedIncreaseTimer); // 
                    state = GameState::Playing;
                }
            }
        }

        // =============================================
        // == Chỉ update logic khi đang Playing ==
        // =============================================
        if (state == GameState::Playing) {

            // -- Thời gian --
            gameTime += deltaTime;
            int minutes = static_cast<int>(gameTime) / 60;
            int seconds = static_cast<int>(gameTime) % 60;
            std::stringstream ss;
            ss << "TIME: "
                << (minutes < 10 ? "0" : "") << minutes << ":"
                << (seconds < 10 ? "0" : "") << seconds;
            timeText.setString(ss.str());

            // -- Tốc độ tăng --
            std::stringstream td;
            td << "SPEED: "  << obstacleSpeed ;
            speedText.setString(td.str());

            // ============================================================
            // -- Tự động tăng tốc độ vật cản theo thời gian  --
            // ============================================================
            float totalIntervals = static_cast<int>(gameTime) / 10;
            obstacleSpeed = 250.f + (totalIntervals * 30.f);
            if (obstacleSpeed > 800.f) {
                obstacleSpeed = 800.f;
            }

            // -- Di chuyển --
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::D) && player.getPosition().x <= (length - 50.f)) {
                player.move(speed * deltaTime, 0.f);
                player.setScale(3.f, 3.f);
            }
            else if (sf::Keyboard::isKeyPressed(sf::Keyboard::A) && player.getPosition().x >= 30.f) {
                player.move(-speed * deltaTime, 0.f);
                player.setScale(-3.f, 3.f);
            }

            // -- Nhảy --
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::Space) && isGrounded) {
                velocityY = jumpForce;
                isGrounded = false;
            }

            // -- Vật lý --
            velocityY += gravity * deltaTime;
            player.move(0.f, velocityY * deltaTime);
            if (player.getPosition().y >= groundY) {
                player.setPosition(player.getPosition().x, groundY);
                velocityY = 0.f;
                isGrounded = true;
            }

            // -- Spawn vật cản --
            spawnTimer += deltaTime;
            if (spawnTimer >= spawnInterval) {
                spawnTimer = 0.f;
                float h;
                int roll = rand() % 3;
                if (roll == 0) h = 60.f;
                else if (roll == 1) h = 90.f;
                else                h = 130.f;
                sf::RectangleShape obs(sf::Vector2f(50.f, h));
                obs.setFillColor(sf::Color(220, 60, 60));
                obs.setPosition(length + 10.f, groundY + 30.f - h);
                obstacles.push_back(obs);
            }

            // -- Hitbox & Va chạm --
            hitbox.setPosition(player.getPosition());
            for (auto it = obstacles.begin(); it != obstacles.end(); ) {
                it->move(-obstacleSpeed * deltaTime, 0.f);
                if (hitbox.getGlobalBounds().intersects(it->getGlobalBounds())) {
                    player.takeDamage(10);
                    it = obstacles.erase(it);
                }
                else { ++it; }
            }

            // -- Xóa vật cản ra ngoài màn hình --
            obstacles.erase(
                std::remove_if(obstacles.begin(), obstacles.end(),
                    [](const sf::RectangleShape& o) { return o.getPosition().x < -60.f; }),
                obstacles.end()
            );

            // -- HP Bar (sửa: không dùng origin) --
            sf::Vector2f pos = player.getPosition();
            hpBackground.setPosition(pos.x - 30.f, pos.y - 70.f);
            hpBar.setPosition(pos.x - 30.f, pos.y - 70.f);
            hpBar.setSize(sf::Vector2f(60.f * player.getHpPercentage(), 8.f));

            // -- Animation --
            player.Update(deltaTime);

            // ── Kiểm tra chết → GameOver ──
            if (player.isDead()) {
                // Lưu thời gian để hiện ở màn GameOver
                int m = static_cast<int>(gameTime) / 60;
                int s = static_cast<int>(gameTime) % 60;
                std::stringstream fs;
                fs << "Thoi gian song: "
                    << (m < 10 ? "0" : "") << m << ":"
                    << (s < 10 ? "0" : "") << s;
                finalTimeText.setString(fs.str());

                //-- So sánh xem lượt này có phá kỷ lục cũ không --
                if (gameTime > bestTime) {
                    bestTime = gameTime; // Cập nhật kỷ lục mới
                }

                // -- Đổi số giây kỷ lục thành Phút:Giây để nạp vào chữ hiển thị --
                int b_m = static_cast<int>(bestTime) / 60;
                int b_s = static_cast<int>(bestTime) % 60;
                std::stringstream bs;
                bs << "Ky luc hien tai: "
                    << (b_m < 10 ? "0" : "") << b_m << ":"
                    << (b_s < 10 ? "0" : "") << b_s;
                bestTimeText.setString(bs.str());

                state = GameState::GameOver;
            }
        }

        // =============================================
        // == Vẽ theo từng State ==
        // =============================================
        window.clear(sf::Color(40, 40, 40));

        if (state == GameState::Menu) {
            // Vẽ nhân vật chạy ở menu cho sinh động
            window.draw(ground);
            window.draw(player);
            window.draw(menuTitle);
            window.draw(menuSub);
        }
        else if (state == GameState::Playing) {
            window.draw(ground);
            for (auto& obs : obstacles) window.draw(obs);
            window.draw(hitbox);
            window.draw(hpBackground);
            window.draw(hpBar);
            window.draw(player);
            window.draw(timeBox);
            window.draw(timeText);

            window.draw(speedBox);
            window.draw(speedText);
        }
        else if (state == GameState::Paused) {
            // Vẫn giữ lệnh vẽ thế giới (nhân vật, vật cản, thời gian) để tạo cảm giác đứng im tại chỗ
            window.draw(ground);
            for (auto& obs : obstacles) window.draw(obs);
            window.draw(hpBackground);
            window.draw(hpBar);
            window.draw(player);
            window.draw(timeBox);
            window.draw(timeText);

            // Vẽ đè chữ thông báo Tạm dừng lên trên cùng nền game cũ
            window.draw(pauseTitle);
            window.draw(pauseSub);
        }
        else if (state == GameState::GameOver) {
            window.draw(ground);
            window.draw(gameOverTitle);
            window.draw(gameOverSub);
            window.draw(finalTimeText);
            window.draw(bestTimeText);
        }

        window.display();
    }

    return 0;
}