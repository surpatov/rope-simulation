#pragma once

#include <cmath>
#include <vector>

struct Vec2 {
    float x = 0.0f;
    float y = 0.0f;

    Vec2() = default;
    Vec2(float xVal, float yVal) : x(xVal), y(yVal) {}

    Vec2 operator+(const Vec2& other) const { return {x + other.x, y + other.y}; }
    Vec2 operator-(const Vec2& other) const { return {x - other.x, y - other.y}; }
    Vec2 operator*(float scalar) const { return {x * scalar, y * scalar}; }
    Vec2 operator/(float scalar) const { return {x / scalar, y / scalar}; }

    Vec2& operator+=(const Vec2& other) { x += other.x; y += other.y; return *this; }
    Vec2& operator-=(const Vec2& other) { x -= other.x; y -= other.y; return *this; }

    float lengthSq() const { return x * x + y * y; }
    float length() const { return std::sqrt(lengthSq()); }
    float dot(const Vec2& other) const { return x * other.x + y * other.y; }
};

// материальная точка (узел верёвки, точка крепления или груз)
struct Particle {
    Vec2 pos;
	Vec2 prevPos; // для интегрирования Верле -> предыдущая позиция
    float invMass = 1.0f; // обратная масса (0 для закреплённой точки)
    float radius = 0.03f;
    bool pinned = false;  // закреплена ли точка
};

// ограничение расстояния между двумя соседними точками верёвки
struct DistanceConstraint {
    // индексы двух связыннх частиц
    int p1 = 0;
    int p2 = 0;

	float restLength = 0.1f; // желаемая длина сегмента верёвки в метрах
    float lengthFactor = 1.0f; // доля от общей длины верёвки для плавного масштабирования
    bool active = true; // активна ли связь (false после разрезания)
};

// звезда которую можно собрать (типо награда)
struct Star {
    Vec2 pos;
    bool collected = false;
};

// подушка, которая воздухом сдувает объекты перед ней
struct AirCushion {
    Vec2 pos;
    Vec2 dir; // направление воздуха
    float puffTimer = 0.0f; // оставшееся время выдува
};

// подвижное препятствие
struct CircleObstacle {
    Vec2 pos;
    float radius = 0.42f;
};

// то что нужно по ТЗ измерить
struct Telemetry {
    float maxRelativeErrorPct = 0.0f; // максимальная относительная ошибка длины сегментов в процентах
	float stepTimeMs = 0.0f; // время расчёта одного шага симуляции в миллисекундах
    int starsCollected = 0;
    int totalStars = 0;
};

// класс физического мира
class PhysicsWorld {
public:
    PhysicsWorld();

    void resetScene();

    // один шаг симуляции длительностью dt
    void step(float dt);

    bool triggerAirCushionAt(const Vec2& point);

    void cutAlongSegment(const Vec2& a, const Vec2& b);

    // поиск и перемещение точки крепления верёвки
    int findAnchorNear(const Vec2& point, float maxDist) const;
    void moveAnchor(int particleIndex, const Vec2& newPos);

    // проверка попадания в подвижное препятствие и его перемещение
    bool isPointOnObstacle(const Vec2& point) const;
    void moveObstacle(const Vec2& newPos);

    // изменение параметров симуляции
    void setIterations(int iters);
    void setSegmentsPerRope(int segments);
    void setCandyMass(float mass);
    void setRopeLength(float lengthMeters);
    void setFreeEndMode(bool freeEnd);
    void setMultiChainMode(bool multiChain);

    int getIterations() const { return iterations_; }
    int getSegmentsPerRope() const { return segmentsPerRope_; }
    float getCandyMass() const { return candyMass_; }
    float getRopeLength() const { return ropeLength_; }
    bool isFreeEndMode() const { return freeEndMode_; }
    bool isMultiChainMode() const { return multiChainMode_; }
    int getCandyIndex() const { return candyIndex_; }

    const std::vector<Particle>& getParticles() const { return particles_; }
    const std::vector<DistanceConstraint>& getConstraints() const { return constraints_; }
    const std::vector<int>& getAnchorIndices() const { return anchorIndices_; }
    const std::vector<Star>& getStars() const { return stars_; }
    const std::vector<AirCushion>& getAirCushions() const { return airCushions_; }
    const CircleObstacle& getObstacle() const { return obstacle_; }
    const Telemetry& getTelemetry() const { return telemetry_; }

private:
    void addRopeBetween(const Vec2& anchorPos, int targetParticleIdx, int segments, float totalLength); // веревка между неподвижной точкой и подвижной
	void addFreeRope(const Vec2& anchorPos, float totalLength, int segments); // веревка с закрепленной точкой и свободным концом
	void addConnectedFreeChains(float cx, float totalLength, int segments); // две веревки к общему узлу и от него вниз еще одна со свободным концом
	void integrateVerlet(float dt); // интегрирование Верле для всех частиц
	void applyAirCushions(float dt); // применение воздушных подушек к частицам
	void solveConstraints(); // многократная итерационная коррекция ограничений (Position Based Dynamics)
    void resolveCollisions(); // обработка столкновений частиц с препятствиями
    void updateStars(); // сбор звезд при пересечении с частицами
    void computeMetrics(float stepTimeMs); // вычисление телеметрии

    // проверка пересечения двух отрезков (a-b и c-d)
    static bool segmentsIntersect(const Vec2& a, const Vec2& b, const Vec2& c, const Vec2& d);

    std::vector<Particle> particles_;
    std::vector<DistanceConstraint> constraints_;
    std::vector<int> anchorIndices_;
    std::vector<Star> stars_;
    std::vector<AirCushion> airCushions_;
    CircleObstacle obstacle_;

    int candyIndex_ = -1;
    int iterations_;
    int segmentsPerRope_;
    float candyMass_;
    float ropeLength_;
    bool freeEndMode_ = false;
    bool multiChainMode_ = false;

    Telemetry telemetry_;
};
