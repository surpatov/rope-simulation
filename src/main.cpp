#include <SFML/Graphics.hpp>
#include <algorithm>
#include <cmath>
#include <functional>
#include <iomanip>
#include <sstream>
#include <string>
#include <vector>

#include "config.hpp"
#include "physics.hpp"

namespace {

    // преобразование строки UTF-8 в sf::String для отображения кириллицы
    sf::String utf8(const std::string& str) {
        return sf::String::fromUtf8(str.begin(), str.end());
    }

    // перевод координат из метров в пиксели экрана и обратно
    sf::Vector2f toScreen(const Vec2& worldPos) {
        return { worldPos.x * Config::PIXELS_PER_METER,
                        worldPos.y * Config::PIXELS_PER_METER };
    }
    Vec2 toWorld(const sf::Vector2i& pixelPos) {
        return { pixelPos.x / Config::PIXELS_PER_METER,
                        pixelPos.y / Config::PIXELS_PER_METER };
    }

    // поиск системного шрифта с поддержкой кириллицы
    bool loadSystemFont(sf::Font& font) {
        const std::vector<std::string> candidates = {
                "C:/Windows/Fonts/arial.ttf",
                "C:/Windows/Fonts/segoeui.ttf",
                "C:/Windows/Fonts/tahoma.ttf",
                "/System/Library/Fonts/Supplemental/Arial.ttf",
                "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
                "/usr/share/fonts/TTF/DejaVuSans.ttf" };
        for (const auto& path : candidates) {
            if (font.loadFromFile(path)) {
                return true;
            }
        }
        return false;
    }

    // загрузка текстуры с проверкой нескольких возможных относительных путей
    bool loadTextureAsset(sf::Texture& tex, const std::string& filename) {
        const std::vector<std::string> prefixes = { "assets/", "../assets/", "../../assets/", "" };
        for (const auto& prefix : prefixes) {
            if (tex.loadFromFile(prefix + filename)) {
                tex.setSmooth(true);
                return true;
            }
        }
        return false;
    }

    // построение пятиконечной звезды
    sf::ConvexShape createStarShape(const Vec2& centerWorld, float outerRadiusPx) {
        constexpr int POINTS = 5;
        sf::ConvexShape star;
        star.setPointCount(POINTS * 2);

        float innerRadiusPx = outerRadiusPx * 0.45f;
        for (int i = 0; i < POINTS * 2; ++i) {
            float angle = -3.14159265f / 2.0f + i * (3.14159265f / POINTS);
            float r = (i % 2 == 0) ? outerRadiusPx : innerRadiusPx;
            star.setPoint(i, { std::cos(angle) * r, std::sin(angle) * r });
        }
        star.setPosition(toScreen(centerWorld));
        star.setFillColor(sf::Color(255, 215, 64));
        star.setOutlineColor(sf::Color(190, 140, 20));
        star.setOutlineThickness(2.0f);
        return star;
    }

    // отрисовка линии заданной толщины между двумя точками
    void drawThickLine(sf::RenderWindow& window, const sf::Vector2f& p1,
        const sf::Vector2f& p2, float thickness,
        const sf::Color& color) {
        sf::Vector2f dir = p2 - p1;
        float len = std::sqrt(dir.x * dir.x + dir.y * dir.y);
        if (len < 1e-4f) return;

        sf::RectangleShape line({ len, thickness });
        line.setOrigin(0.0f, thickness * 0.5f);
        line.setPosition(p1);
        line.setRotation(std::atan2(dir.y, dir.x) * 180.0f / 3.14159265f);
        line.setFillColor(color);
        window.draw(line);
    }

    // отрисовка воздушной подушки
    void drawAirCushion(sf::RenderWindow& window, const AirCushion& cushion,
        const sf::Texture& cushionTex, bool hasCushionTex) {
        sf::Vector2f center = toScreen(cushion.pos);
        float angleDeg =
            std::atan2(cushion.dir.y, cushion.dir.x) * 180.0f / 3.14159265f;
        float rPx = Config::CUSHION_RADIUS * Config::PIXELS_PER_METER;
        bool blowing = cushion.puffTimer > 0.0f;

        sf::Sprite sprite(cushionTex);
        sf::Vector2u texSize = cushionTex.getSize();
        float bodyRadiusTex = static_cast<float>(texSize.y) * 0.5f;
        sprite.setOrigin(bodyRadiusTex, bodyRadiusTex);
        sprite.setPosition(center);
        sprite.setRotation(angleDeg);

        float baseScale = (2.0f * rPx) / static_cast<float>(texSize.y);
        float scaleX = blowing ? baseScale * 0.86f : baseScale;
        float scaleY = blowing ? baseScale * 1.08f : baseScale;
        sprite.setScale(scaleX, scaleY);
        window.draw(sprite);

    }

    // ползунок для изменения параметра
    struct Slider {
        std::string label;
        std::string unit;
        float x = 0.0f;
        float y = 0.0f;
        float width = 230.0f;
        float minVal = 0.0f;
        float maxVal = 1.0f;
        float value = 0.0f;
        bool isInt = false;
        int precision = 1;
        bool dragging = false;
        std::function<void(float)> onChange;

        float getNormalized() const {
            return std::clamp((value - minVal) / (maxVal - minVal), 0.0f, 1.0f);
        }

        bool hitTest(sf::Vector2f mouse) const {
            return mouse.x >= x - 10.0f && mouse.x <= x + width + 10.0f &&
                mouse.y >= y - 14.0f && mouse.y <= y + 14.0f;
        }

        void updateFromMouseX(float mouseX) {
            float t = std::clamp((mouseX - x) / width, 0.0f, 1.0f);
            float newVal = minVal + t * (maxVal - minVal);
            if (isInt) {
                newVal = std::round(newVal);
            }
            if (std::abs(newVal - value) > 1e-4f) {
                value = newVal;
                if (onChange) onChange(value);
            }
        }

        void draw(sf::RenderWindow& window, const sf::Font& font,
            bool hasFont) const {
            if (hasFont) {
                std::ostringstream ss;
                if (isInt) {
                    ss << label << ": " << static_cast<int>(std::round(value)) << unit;
                }
                else {
                    ss << label << ": " << std::fixed << std::setprecision(precision)
                        << value << unit;
                }
                sf::Text title(utf8(ss.str()), font, 14);
                title.setFillColor(sf::Color(35, 40, 50));
                title.setPosition(x, y - 26.0f);
                window.draw(title);
            }

            // фон ползунка
            sf::RectangleShape track({ width, 6.0f });
            track.setOrigin(0.0f, 3.0f);
            track.setPosition(x, y);
            track.setFillColor(sf::Color(205, 210, 218));
            window.draw(track);

            // активная заполненная полоса
            float fillW = width * getNormalized();
            sf::RectangleShape fill({ fillW, 6.0f });
            fill.setOrigin(0.0f, 3.0f);
            fill.setPosition(x, y);
            fill.setFillColor(sf::Color(55, 130, 225));
            window.draw(fill);

            // бегунок
            float knobR = dragging ? 9.5f : 8.0f;
            sf::CircleShape knob(knobR);
            knob.setOrigin(knobR, knobR);
            knob.setPosition(x + fillW, y);
            knob.setFillColor(dragging ? sf::Color(35, 100, 195)
                : sf::Color(255, 255, 255));
            knob.setOutlineColor(sf::Color(45, 115, 210));
            knob.setOutlineThickness(2.5f);
            window.draw(knob);
        }
    };

    // кнопка
    struct Button {
        std::string text;
        sf::FloatRect rect;
        bool active = false;
        std::function<void()> onClick;

        bool contains(sf::Vector2f p) const { return rect.contains(p); }

        void draw(sf::RenderWindow& window, const sf::Font& font,
            bool hasFont) const {
            sf::RectangleShape box({ rect.width, rect.height });
            box.setPosition(rect.left, rect.top);
            box.setFillColor(active ? sf::Color(55, 130, 225)
                : sf::Color(235, 238, 244));
            box.setOutlineColor(active ? sf::Color(35, 95, 180)
                : sf::Color(175, 182, 194));
            box.setOutlineThickness(1.5f);
            window.draw(box);

            if (hasFont) {
                sf::Text label(utf8(text), font, 14);
                label.setFillColor(active ? sf::Color::White : sf::Color(35, 40, 50));
                sf::FloatRect bounds = label.getLocalBounds();
                label.setPosition(
                    rect.left + (rect.width - bounds.width) * 0.5f - bounds.left,
                    rect.top + (rect.height - bounds.height) * 0.5f - bounds.top);
                window.draw(label);
            }
        }
    };

}

int main() {
    sf::ContextSettings settings;
    settings.antialiasingLevel = 4;

    sf::RenderWindow window(
        sf::VideoMode(Config::WINDOW_WIDTH, Config::WINDOW_HEIGHT),
        utf8("Симуляция верёвки"),
        sf::Style::Titlebar | sf::Style::Close, settings);
    window.setFramerateLimit(60);

    sf::Font font;
    bool hasFont = loadSystemFont(font);

    sf::Texture candyTex;
    bool hasCandyTex = loadTextureAsset(candyTex, "candy.png");

    sf::Texture cushionTex;
    bool hasCushionTex = loadTextureAsset(cushionTex, "cushion.png");

    PhysicsWorld world;
    int draggedAnchor = -1;
    bool draggingObstacle = false;
    bool cutting = false;
    Vec2 lastMouseWorld{ 0.0f, 0.0f };
    std::vector<sf::Vector2f> cutTrail;

    // панель с параметрами и режимами
    const float panelX = static_cast<float>(Config::SIM_WIDTH) + 24.0f;
    const float sliderW = static_cast<float>(Config::PANEL_WIDTH) - 48.0f;

    std::vector<Slider> sliders;
    sliders.push_back(
        { "Итерации PBD", "", panelX, 225.0f, sliderW,
          static_cast<float>(Config::MIN_ITERATIONS),
          static_cast<float>(Config::MAX_ITERATIONS),
          static_cast<float>(world.getIterations()), true, 0, false,
          [&](float v) { world.setIterations(static_cast<int>(std::round(v))); } });
    sliders.push_back({ "Масса груза", " кг", panelX, 293.0f, sliderW,
                                          Config::MIN_CANDY_MASS, Config::MAX_CANDY_MASS,
                                          world.getCandyMass(), false, 1, false,
                                          [&](float v) { world.setCandyMass(v); } });
    sliders.push_back({ "Сегменты верёвки", "", panelX, 361.0f, sliderW,
                                          static_cast<float>(Config::MIN_SEGMENTS),
                                          static_cast<float>(Config::MAX_SEGMENTS),
                                          static_cast<float>(world.getSegmentsPerRope()), true, 0,
                                          false, [&](float v) {
                                              world.setSegmentsPerRope(
                                                      static_cast<int>(std::round(v)));
                                          } });
    sliders.push_back({ "Длина верёвки", " м", panelX, 429.0f, sliderW,
                                          Config::MIN_ROPE_LENGTH, Config::MAX_ROPE_LENGTH,
                                          world.getRopeLength(), false, 2, false,
                                          [&](float v) { world.setRopeLength(v); } });

    std::vector<Button> buttons;
    buttons.push_back(
        { "Свободный конец", {panelX, 482.0f, sliderW, 38.0f}, false, [&]() {
              world.setFreeEndMode(!world.isFreeEndMode());
          } });
    buttons.push_back(
        { "Несколько цепочек", {panelX, 530.0f, sliderW, 38.0f}, false, [&]() {
              world.setMultiChainMode(!world.isMultiChainMode());
          } });
    buttons.push_back(
        { "Сбросить сцену", {panelX, 578.0f, sliderW, 38.0f}, false, [&]() {
              world.resetScene();
          } });

    sf::Clock clock;
    float accumulator = 0.0f;

    while (window.isOpen()) {
        sf::Event event{};
        while (window.pollEvent(event)) {
            if (event.type == sf::Event::Closed) {
                window.close();
            }
            else if (event.type == sf::Event::MouseButtonPressed &&
                event.mouseButton.button == sf::Mouse::Left) {
                sf::Vector2i mPx = sf::Mouse::getPosition(window);
                sf::Vector2f mF(static_cast<float>(mPx.x), static_cast<float>(mPx.y));

                if (mPx.x >= Config::SIM_WIDTH) {
                    // взаимодействие с правой панелью
                    bool handled = false;
                    for (auto& s : sliders) {
                        if (s.hitTest(mF)) {
                            s.dragging = true;
                            s.updateFromMouseX(mF.x);
                            handled = true;
                            break;
                        }
                    }
                    if (!handled) {
                        for (auto& b : buttons) {
                            if (b.contains(mF)) {
                                b.onClick();
                                break;
                            }
                        }
                    }
                }
                else {
                    // взаимодействие со сценой: подушки, точка крепления, препятствие или разрез
                    Vec2 mouseWorld = toWorld(mPx);
                    if (!world.triggerAirCushionAt(mouseWorld)) {
                        int anchor =
                            world.findAnchorNear(mouseWorld, Config::ANCHOR_RADIUS * 1.8f);
                        if (anchor >= 0) {
                            draggedAnchor = anchor;
                        }
                        else if (world.isPointOnObstacle(mouseWorld)) {
                            draggingObstacle = true;
                        }
                        else {
                            cutting = true;
                            lastMouseWorld = mouseWorld;
                            cutTrail.clear();
                            cutTrail.push_back(toScreen(mouseWorld));
                        }
                    }
                }
            }
            else if (event.type == sf::Event::MouseButtonReleased &&
                event.mouseButton.button == sf::Mouse::Left) {
                draggedAnchor = -1;
                draggingObstacle = false;
                cutting = false;
                cutTrail.clear();
                for (auto& s : sliders) s.dragging = false;
            }
            else if (event.type == sf::Event::MouseMoved) {
                sf::Vector2i mPx = sf::Mouse::getPosition(window);
                if (draggedAnchor >= 0) {
                    world.moveAnchor(draggedAnchor, toWorld(mPx));
                }
                else if (draggingObstacle) {
                    world.moveObstacle(toWorld(mPx));
                }
                else if (cutting && mPx.x < Config::SIM_WIDTH) {
                    Vec2 mouseWorld = toWorld(mPx);
                    world.cutAlongSegment(lastMouseWorld, mouseWorld);
                    lastMouseWorld = mouseWorld;
                    cutTrail.push_back(toScreen(mouseWorld));
                    if (cutTrail.size() > 14) {
                        cutTrail.erase(cutTrail.begin());
                    }
                }
                for (auto& s : sliders) {
                    if (s.dragging) {
                        s.updateFromMouseX(static_cast<float>(mPx.x));
                    }
                }
            }
        }

        // подсветка активных режимов
        buttons[0].active = world.isFreeEndMode();
        buttons[1].active = world.isMultiChainMode();

        // обновление физики с фиксированным шагом по времени
        float frameDt = std::min(clock.restart().asSeconds(), 0.05f);
        accumulator += frameDt;
        while (accumulator >= Config::FIXED_DT) {
            world.step(Config::FIXED_DT);
            accumulator -= Config::FIXED_DT;
        }

        // отрисовка сцены
        window.clear(sf::Color(242, 236, 224));

        // плоский пол
        sf::RectangleShape floor(
            { static_cast<float>(Config::SIM_WIDTH),
              Config::WINDOW_HEIGHT - Config::FLOOR_Y * Config::PIXELS_PER_METER });
        floor.setPosition(0.0f, Config::FLOOR_Y * Config::PIXELS_PER_METER);
        floor.setFillColor(sf::Color(186, 168, 144));
        window.draw(floor);

        // подвижное препятствие
        {
            const auto& obs = world.getObstacle();
            float rPx = obs.radius * Config::PIXELS_PER_METER;
            sf::Vector2f center = toScreen(obs.pos);

            sf::CircleShape obsShape(rPx);
            obsShape.setOrigin(rPx, rPx);
            obsShape.setPosition(center);
            obsShape.setFillColor(draggingObstacle ? sf::Color(135, 145, 160)
                : sf::Color(158, 166, 178));
            obsShape.setOutlineColor(sf::Color(86, 94, 108));
            obsShape.setOutlineThickness(3.5f);
            window.draw(obsShape);
        }

        // звезды
        for (const auto& star : world.getStars()) {
            if (!star.collected) {
                window.draw(createStarShape(
                    star.pos, Config::STAR_RADIUS * Config::PIXELS_PER_METER));
            }
        }

        // воздушные подушки
        for (const auto& cushion : world.getAirCushions()) {
            drawAirCushion(window, cushion, cushionTex, hasCushionTex);
        }

        // верёвка
        const auto& particles = world.getParticles();
        const sf::Color ropeColor(92, 64, 46);
        for (const auto& c : world.getConstraints()) {
            if (!c.active) continue;
            drawThickLine(window, toScreen(particles[c.p1].pos),
                toScreen(particles[c.p2].pos), 4.0f, ropeColor);
        }

        // точки крепления верёвки
        for (int idx : world.getAnchorIndices()) {
            float rPx = Config::ANCHOR_RADIUS * Config::PIXELS_PER_METER;
            sf::CircleShape pin(rPx);
            pin.setOrigin(rPx, rPx);
            pin.setPosition(toScreen(particles[idx].pos));
            pin.setFillColor(sf::Color(70, 140, 210));
            pin.setOutlineColor(sf::Color(35, 75, 125));
            pin.setOutlineThickness(3.0f);
            window.draw(pin);
        }

		// конфета (груз)
        int candyIdx = world.getCandyIndex();
        if (candyIdx >= 0) {
            const auto& candy = particles[candyIdx];
            float rPx = candy.radius * Config::PIXELS_PER_METER;
            sf::Vector2f center = toScreen(candy.pos);

            if (hasCandyTex) {
                sf::Sprite sprite(candyTex);
                sf::Vector2u texSize = candyTex.getSize();
                sprite.setOrigin(static_cast<float>(texSize.x) * 0.5f,
                    static_cast<float>(texSize.y) * 0.5f);
                sprite.setPosition(center);
                float scaleX = (2.0f * rPx) / static_cast<float>(texSize.x);
                float scaleY = (2.0f * rPx) / static_cast<float>(texSize.y);
                sprite.setScale(scaleX, scaleY);
                window.draw(sprite);
            }
            else {
                sf::CircleShape body(rPx);
                body.setOrigin(rPx, rPx);
                body.setPosition(center);
                body.setFillColor(sf::Color(225, 110, 45));
                body.setOutlineColor(sf::Color(145, 55, 20));
                body.setOutlineThickness(3.0f);
                window.draw(body);
            }
        }

        // след разреза мышкой
        if (cutting && cutTrail.size() >= 2) {
            for (size_t i = 1; i < cutTrail.size(); ++i) {
                drawThickLine(window, cutTrail[i - 1], cutTrail[i], 2.5f,
                    sf::Color(220, 50, 50, 180));
            }
        }

        // правая панель управления
        sf::RectangleShape panelBg({ static_cast<float>(Config::PANEL_WIDTH),
                                                                static_cast<float>(Config::WINDOW_HEIGHT) });
        panelBg.setPosition(static_cast<float>(Config::SIM_WIDTH), 0.0f);
        panelBg.setFillColor(sf::Color(248, 249, 252));
        window.draw(panelBg);

        sf::RectangleShape divider(
            { 2.0f, static_cast<float>(Config::WINDOW_HEIGHT) });
        divider.setPosition(static_cast<float>(Config::SIM_WIDTH), 0.0f);
        divider.setFillColor(sf::Color(200, 206, 216));
        window.draw(divider);

        if (hasFont) {
            sf::Text header(utf8("Параметры симуляции"), font, 17);
            header.setStyle(sf::Text::Bold);
            header.setFillColor(sf::Color(30, 35, 45));
            header.setPosition(panelX, 16.0f);
            window.draw(header);

            const auto& tel = world.getTelemetry();
            sf::RectangleShape statsBox({ sliderW, 120.0f });
            statsBox.setPosition(panelX, 48.0f);
            statsBox.setFillColor(sf::Color(238, 241, 247));
            statsBox.setOutlineColor(sf::Color(205, 212, 224));
            statsBox.setOutlineThickness(1.0f);
            window.draw(statsBox);

            std::ostringstream stats;
            stats << std::fixed << std::setprecision(2) << "Режим: "
                << (world.isFreeEndMode() ? "Свободный конец" : "С грузом") << "\n"
                << "Цепочки: " << (world.isMultiChainMode() ? "Несколько" : "Одна")
                << "\n"
                << "Макс. ошибка длины: " << tel.maxRelativeErrorPct << " %\n"
                << "Время шага: " << tel.stepTimeMs << " мс\n";
            if (!world.isFreeEndMode()) {
                stats << "Звёзды: " << tel.starsCollected << " / " << tel.totalStars;
                if (tel.starsCollected == tel.totalStars && tel.totalStars > 0) {
                    stats << " (Собраны)";
                }
            }
            else {
                stats << "Звёзды: —";
            }

            sf::Text statsText(utf8(stats.str()), font, 13);
            statsText.setFillColor(sf::Color(35, 40, 50));
            statsText.setLineSpacing(1.25f);
            statsText.setPosition(panelX + 10.0f, 56.0f);
            window.draw(statsText);
        }

        for (const auto& s : sliders) {
            s.draw(window, font, hasFont);
        }
        for (const auto& b : buttons) {
            b.draw(window, font, hasFont);
        }

        window.display();
    }

    return 0;
}
