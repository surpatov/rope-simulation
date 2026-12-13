#pragma once

namespace Config {
    // Квадратное окно: слева сцена (520 px), справа панель параметров (280 px)
    constexpr int SIM_WIDTH = 520;
    constexpr int PANEL_WIDTH = 280;
    constexpr int WINDOW_WIDTH = SIM_WIDTH + PANEL_WIDTH; // 800
    constexpr int WINDOW_HEIGHT = 800;

    // Масштаб перевода физических метров в пиксели экрана
    constexpr float PIXELS_PER_METER = 100.0f;
    constexpr float WORLD_WIDTH = SIM_WIDTH / PIXELS_PER_METER;
    constexpr float WORLD_HEIGHT = WINDOW_HEIGHT / PIXELS_PER_METER;
    constexpr float FLOOR_Y = 7.65f; // уровень плоского пола (м)

    // Физические константы (в системе СИ)
    constexpr float GRAVITY = 9.81f; // ускорение свободного падения (м/с^2)
    constexpr float FIXED_DT = 1.0f / 60.0f; // фиксированный шаг по времени (с)
    constexpr float AIR_DAMPING = 0.996f; // затухание колебаний в воздухе
    constexpr float FLOOR_RESTITUTION = 0.35f; // коэффициент упругости при ударе о пол
    constexpr float FLOOR_FRICTION = 0.85f; // затухание горизонтальной скорости на полу

    // Параметры верёвки и груза
    constexpr int DEFAULT_SEGMENTS = 25;
    constexpr int MIN_SEGMENTS = 20;
    constexpr int MAX_SEGMENTS = 100;

    constexpr int DEFAULT_ITERATIONS = 15;
    constexpr int MIN_ITERATIONS = 1;
    constexpr int MAX_ITERATIONS = 60;

    constexpr float DEFAULT_ROPE_LENGTH = 2.45f; // длина верёвки по умолчанию (м)
    constexpr float MIN_ROPE_LENGTH = 1.00f;
    constexpr float MAX_ROPE_LENGTH = 4.20f;

    constexpr float ROPE_NODE_MASS = 0.05f; // масса одного узла верёвки (кг)
    constexpr float DEFAULT_CANDY_MASS = 1.5f; // масса груза по умолчанию (кг)
    constexpr float MIN_CANDY_MASS = 0.2f;
    constexpr float MAX_CANDY_MASS = 10.0f;

    // Геометрические радиусы объектов (м)
    constexpr float CANDY_RADIUS = 0.26f;
    constexpr float ROPE_NODE_RADIUS = 0.03f;
    constexpr float ANCHOR_RADIUS = 0.14f;
    constexpr float STAR_RADIUS = 0.20f;

    // Круговое препятствие (усложнение по ТЗ)
    constexpr float OBSTACLE_RADIUS = 0.42f; // радиус препятствия (м)
    constexpr float OBSTACLE_RESTITUTION = 0.35f; // упругость отскока от препятствия
    constexpr float OBSTACLE_FRICTION = 0.90f; // тангенциальное трение о препятствие

    // Параметры воздушных подушек
    constexpr float CUSHION_RADIUS = 0.35f; // радиус подушки (м)
    constexpr float WIND_RANGE = 3.8f; // дальность действия струи воздуха (м)
    constexpr float WIND_HALF_WIDTH = 0.75f; // полуширина потока воздуха (м)
    constexpr float WIND_FORCE = 55.0f; // сила потока воздуха (Н)
    constexpr float WIND_PUFF_DURATION = 0.22f; // длительность одного выдува (с)
}
