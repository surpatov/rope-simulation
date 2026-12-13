#include "physics.hpp"
#include "config.hpp"

#include <algorithm>
#include <chrono>

PhysicsWorld::PhysicsWorld()
    : iterations_(Config::DEFAULT_ITERATIONS),
      segmentsPerRope_(Config::DEFAULT_SEGMENTS),
      candyMass_(Config::DEFAULT_CANDY_MASS),
      ropeLength_(Config::DEFAULT_ROPE_LENGTH) {
    resetScene();
}

void PhysicsWorld::resetScene() {
    particles_.clear();
    constraints_.clear();
    anchorIndices_.clear();
    stars_.clear();
    airCushions_.clear();
    candyIndex_ = -1; // еще не инициализирован груз

    const float cx = Config::WORLD_WIDTH * 0.5f; // центр по горизонтали

    // воздушные подушки
    airCushions_.push_back({{0.75f, 4.10f}, {1.0f, 0.0f}, 0.0f});
    airCushions_.push_back({{Config::WORLD_WIDTH - 0.75f, 4.00f}, {-1.0f, 0.0f}, 0.0f});
    airCushions_.push_back({{cx, 5.75f}, {0.0f, -1.0f}, 0.0f});

    // подвижное препятствие
    obstacle_.pos = {1.55f, 5.20f};
    obstacle_.radius = Config::OBSTACLE_RADIUS;

    if (freeEndMode_) {
        if (multiChainMode_) {
            // две веревки и от них еще одна со свободным концом
            addConnectedFreeChains(cx, ropeLength_, segmentsPerRope_);
        } else {
            // одна верёвка со свободным нижним концом
            addFreeRope({cx, 1.55f}, ropeLength_, segmentsPerRope_);
        }
    } else {
        // режим с грузом
        Particle candy;
        candy.pos = {cx, std::min(1.55f + ropeLength_, Config::FLOOR_Y - Config::CANDY_RADIUS - 0.2f)};
        candy.prevPos = candy.pos;
        candy.invMass = 1.0f / candyMass_;
        candy.radius = Config::CANDY_RADIUS;
        candy.pinned = false;
        particles_.push_back(candy);
        candyIndex_ = 0;

        if (multiChainMode_) {
            // две верёвки с грузом
            addRopeBetween({cx - 1.10f, 1.50f}, candyIndex_, segmentsPerRope_, ropeLength_);
            addRopeBetween({cx + 1.10f, 1.50f}, candyIndex_, segmentsPerRope_, ropeLength_);
        } else {
            // одна веревка с грузом
            addRopeBetween({cx, 1.55f}, candyIndex_, segmentsPerRope_, ropeLength_);
        }

        // добавляем звезды в сцену
        stars_.push_back({{0.60f, 1.55f}, false});
        stars_.push_back({{Config::WORLD_WIDTH - 0.60f, 1.55f}, false});
    }

    computeMetrics(0.0f);
}

void PhysicsWorld::addRopeBetween(const Vec2& anchorPos, int targetParticleIdx, int segments, float totalLength) {
	const Vec2 targetPos = particles_[targetParticleIdx].pos; // позиция подвижного конца верёвки (груза или свободного конца)
	const float segLen = totalLength / static_cast<float>(segments); // желаемая длина сегмента верёвки
	const float factor = 1.0f / static_cast<float>(segments); // доля от общей длины верёвки для плавного масштабирования

    // создание первой неподвижной точки типо как якорь
    Particle anchor;
    anchor.pos = anchorPos;
    anchor.prevPos = anchorPos;
    anchor.invMass = 0.0f;
    anchor.radius = Config::ANCHOR_RADIUS;
    anchor.pinned = true;

    int prevIdx = static_cast<int>(particles_.size());
    particles_.push_back(anchor);
    anchorIndices_.push_back(prevIdx);

    // остальные узлы верёвки и связи между ними
    for (int i = 1; i < segments; ++i) {
        float t = static_cast<float>(i) / static_cast<float>(segments);
        Vec2 pPos = anchorPos + (targetPos - anchorPos) * t;

        Particle node;
        node.pos = pPos;
        node.prevPos = pPos;
        node.invMass = 1.0f / Config::ROPE_NODE_MASS;
        node.radius = Config::ROPE_NODE_RADIUS;
        node.pinned = false;

        int currIdx = static_cast<int>(particles_.size());
        particles_.push_back(node);
        constraints_.push_back({prevIdx, currIdx, segLen, factor, true});
        prevIdx = currIdx;
    }

    // добавляем связь между последним сегментом и либо грузом, либо свободным концом
    constraints_.push_back({prevIdx, targetParticleIdx, segLen, factor, true});
}

void PhysicsWorld::addFreeRope(const Vec2& anchorPos, float totalLength, int segments) {
	const float segLen = totalLength / static_cast<float>(segments); // желаемая длина сегмента верёвки
	const float factor = 1.0f / static_cast<float>(segments); // доля от общей длины верёвки для плавного масштабирования

    // создаем первую - неподвижную точку типа якоря
    Particle anchor;
    anchor.pos = anchorPos;
    anchor.prevPos = anchorPos;
    anchor.invMass = 0.0f;
    anchor.radius = Config::ANCHOR_RADIUS;
    anchor.pinned = true;

    int prevIdx = static_cast<int>(particles_.size());
    particles_.push_back(anchor);
    anchorIndices_.push_back(prevIdx);

    for (int i = 1; i <= segments; ++i) {
        Vec2 pPos = {anchorPos.x, anchorPos.y + segLen * i};
        Particle node;
        node.pos = pPos;
        node.prevPos = pPos;
        node.invMass = 1.0f / Config::ROPE_NODE_MASS;
        node.radius = Config::ROPE_NODE_RADIUS;
        node.pinned = false;

        int currIdx = static_cast<int>(particles_.size());
        particles_.push_back(node);
        constraints_.push_back({prevIdx, currIdx, segLen, factor, true});
        prevIdx = currIdx;
    }
}

void PhysicsWorld::addConnectedFreeChains(float cx, float totalLength, int segments) {
    const int branchSegs = std::max(10, segments / 2);
    const float branchLen = totalLength * 0.60f;
    const float branchFactor = 0.60f / static_cast<float>(branchSegs);
    const float segLen = branchLen / static_cast<float>(branchSegs);

	// создание центрального узла, к которому будут крепиться две верхние веревки и свисать третья
    Particle junction;
    junction.pos = {cx, 1.50f + branchLen * 0.85f};
    junction.prevPos = junction.pos;
    junction.invMass = 1.0f / (Config::ROPE_NODE_MASS * 2.0f);
    junction.radius = Config::ROPE_NODE_RADIUS * 1.5f;
    junction.pinned = false;

    int junctionIdx = static_cast<int>(particles_.size());
    particles_.push_back(junction);

    // две верхние веревки, соединяющиеся в центральном узле
    addRopeBetween({cx - 1.05f, 1.50f}, junctionIdx, branchSegs, branchLen);
    addRopeBetween({cx + 1.05f, 1.50f}, junctionIdx, branchSegs, branchLen);

	// третья веревка, свисающая вниз от центрального узла
    int prevIdx = junctionIdx;
    for (int i = 1; i <= branchSegs; ++i) {
        Vec2 pPos = {junction.pos.x, junction.pos.y + segLen * i};
        Particle node;
        node.pos = pPos;
        node.prevPos = pPos;
        node.invMass = 1.0f / Config::ROPE_NODE_MASS;
        node.radius = Config::ROPE_NODE_RADIUS;
        node.pinned = false;

        int currIdx = static_cast<int>(particles_.size());
        particles_.push_back(node);
        constraints_.push_back({prevIdx, currIdx, segLen, branchFactor, true});
        prevIdx = currIdx;
    }
}

void PhysicsWorld::step(float dt) {
    auto tStart = std::chrono::high_resolution_clock::now();

	// положение под действием гравитации и воздушных подушек
    integrateVerlet(dt);
    applyAirCushions(dt);

	// многократная коррекция ограничений и обработка столкновений (Position Based Dynamics)
    for (int i = 0; i < iterations_; ++i) {
        solveConstraints();
        resolveCollisions();
    }

	// сбор звезд при пересечении с частицами
    updateStars();

	// вычисление времени одного шага симуляции
    auto tEnd = std::chrono::high_resolution_clock::now();
    float stepMs = std::chrono::duration<float, std::milli>(tEnd - tStart).count();
    computeMetrics(stepMs);
}

void PhysicsWorld::integrateVerlet(float dt) {
	const Vec2 gravityAccel(0.0f, Config::GRAVITY); // вектор гравитационного ускорения

    for (auto& p : particles_) {
		if (p.pinned) continue; // если точка закреплена, то не обновляем её положение

		Vec2 velocity = (p.pos - p.prevPos) * Config::AIR_DAMPING; // текущая скорость с учётом затухания в воздухе
        p.prevPos = p.pos;
        p.pos += velocity + gravityAccel * dt * dt;
    }
}

void PhysicsWorld::applyAirCushions(float dt) {
    for (auto& cushion : airCushions_) {
		if (cushion.puffTimer <= 0.0f) continue; // если подушка не активна, то пропускаем
		cushion.puffTimer = std::max(0.0f, cushion.puffTimer - dt); // уменьшаем таймер подушки

		Vec2 perp(-cushion.dir.y, cushion.dir.x); // вектор перпендикулярный направлению струи воздуха

        for (size_t i = 0; i < particles_.size(); ++i) {
            auto& p = particles_[i];
            if (p.pinned) continue; // если точка закреплена, то пропускаем

			Vec2 rel = p.pos - cushion.pos; // вектор от подушки к частице
			float along = rel.dot(cushion.dir); // насколько далеко частица находится вдоль направления струи воздуха
			float lateral = std::abs(rel.dot(perp)); // насколько далеко частица находится вбок от направления струи воздуха

            if (along > 0.0f && along < Config::WIND_RANGE && lateral < Config::WIND_HALF_WIDTH) { // если частица попала в поток
				float falloff = 1.0f - (along / Config::WIND_RANGE); // чем дальше частица, тем меньше сила воздействия
                float lateralFactor = 1.0f - (lateral / Config::WIND_HALF_WIDTH) * 0.5f; // чем дальше вбок, тем меньше сила воздействия
                float areaScale = (static_cast<int>(i) == candyIndex_) ? 1.0f : 0.08f; // масштаб силы для конфеты и остальных частиц
				float forceMag = Config::WIND_FORCE * falloff * lateralFactor * areaScale; // сила воздействия на частицу

                Vec2 accel = cushion.dir * (forceMag * p.invMass); // ускорение частицы под действием силы
                p.pos += accel * dt * dt;
            }
        }
    }
}

void PhysicsWorld::solveConstraints() {
    for (const auto& c : constraints_) {
        if (!c.active) continue;

        Particle& p1 = particles_[c.p1];
        Particle& p2 = particles_[c.p2];

        Vec2 delta = p2.pos - p1.pos;
        float dist = delta.length(); // длина сегмента
        if (dist < 1e-6f) continue;

        float w1 = p1.pinned ? 0.0f : p1.invMass;
        float w2 = p2.pinned ? 0.0f : p2.invMass;
        float wSum = w1 + w2;
        if (wSum < 1e-6f) continue;

		// вычисляем насколько нужно сдвинуть точки, чтобы длина сегмента стала равной желаемой длине
        float diff = (dist - c.restLength) / dist;
        Vec2 correction = delta * diff;

        // корректируем позиции точек с учетом массы и закрепленности (в пропорциях, обратных массам)
        // если масса точки нулевая, то коррекция не применяется к ней
        if (!p1.pinned) p1.pos += correction * (w1 / wSum);
        if (!p2.pinned) p2.pos -= correction * (w2 / wSum);
    }
}

void PhysicsWorld::resolveCollisions() {
    for (auto& p : particles_) {
        if (p.pinned) continue;

        Vec2 vel = p.pos - p.prevPos;

		// коллизия с подвижным препятствием
        Vec2 toP = p.pos - obstacle_.pos;
        float distSq = toP.lengthSq();
        float minDist = obstacle_.radius + p.radius;
		if (distSq < minDist * minDist) { // если частица проникла в препятствие, то корректируем её положение и скорость
            float dist = std::sqrt(distSq);
            Vec2 normal = (dist > 1e-5f) ? (toP / dist) : Vec2(0.0f, -1.0f);
            p.pos = obstacle_.pos + normal * minDist;

			// разделяем скорость на нормальную и касательную компоненты, применяем трение и коэффициент восстановления
            float vDotN = vel.dot(normal);
            if (vDotN < 0.0f) {
                Vec2 vNormal = normal * vDotN;
                Vec2 vTangent = vel - vNormal;
                Vec2 newVel = vTangent * Config::OBSTACLE_FRICTION - vNormal * Config::OBSTACLE_RESTITUTION;
                p.prevPos = p.pos - newVel;
                vel = newVel;
            }
        }

        // коллизия с полом
        if (p.pos.y + p.radius > Config::FLOOR_Y) {
            p.pos.y = Config::FLOOR_Y - p.radius;
            p.prevPos.y = p.pos.y + vel.y * Config::FLOOR_RESTITUTION;
            p.prevPos.x = p.pos.x - vel.x * Config::FLOOR_FRICTION;
        }

		// коллизия с боковыми стенками и потолком
        if (p.pos.y - p.radius < 0.0f) {
            p.pos.y = p.radius;
            p.prevPos.y = p.pos.y + vel.y * Config::FLOOR_RESTITUTION;
        }

        if (p.pos.x - p.radius < 0.0f) {
            p.pos.x = p.radius;
            p.prevPos.x = p.pos.x + vel.x * Config::FLOOR_RESTITUTION;
        } else if (p.pos.x + p.radius > Config::WORLD_WIDTH) {
            p.pos.x = Config::WORLD_WIDTH - p.radius;
            p.prevPos.x = p.pos.x + vel.x * Config::FLOOR_RESTITUTION;
        }
    }
}

void PhysicsWorld::updateStars() {
    if (candyIndex_ < 0) return;

    const Vec2& candyPos = particles_[candyIndex_].pos;
    const float collectDist = Config::CANDY_RADIUS + Config::STAR_RADIUS;
    const float collectDistSq = collectDist * collectDist;

    for (auto& star : stars_) {
        if (!star.collected && (star.pos - candyPos).lengthSq() <= collectDistSq) {
            star.collected = true;
        }
    }
}

void PhysicsWorld::computeMetrics(float stepTimeMs) {
    float maxErr = 0.0f;

	// вычисляем максимальную относительную ошибку длины сегментов верёвки
    for (const auto& c : constraints_) {
        if (!c.active || c.restLength < 1e-6f) continue;
        float dist = (particles_[c.p2].pos - particles_[c.p1].pos).length();
        float relErr = std::abs(dist - c.restLength) / c.restLength * 100.0f;
        if (relErr > maxErr) maxErr = relErr;
    }

    int collected = 0;
    for (const auto& s : stars_) {
        if (s.collected) ++collected;
    }

    telemetry_.maxRelativeErrorPct = maxErr;
    telemetry_.stepTimeMs = stepTimeMs;
    telemetry_.starsCollected = collected;
    telemetry_.totalStars = static_cast<int>(stars_.size());
}

bool PhysicsWorld::triggerAirCushionAt(const Vec2& point) {
	const float hitRadius = Config::CUSHION_RADIUS * 1.25f; // задаем радиус попадания чуть больше визуального размера подушки

    for (auto& cushion : airCushions_) {
        if ((cushion.pos - point).lengthSq() <= hitRadius * hitRadius) {
            cushion.puffTimer = Config::WIND_PUFF_DURATION; // если нажали на подушку, то обновляем таймер выдува
            return true;
        }
    }
    return false;
}

void PhysicsWorld::cutAlongSegment(const Vec2& a, const Vec2& b) {
    for (auto& c : constraints_) {
        if (!c.active) continue;
        if (segmentsIntersect(a, b, particles_[c.p1].pos, particles_[c.p2].pos)) {
			c.active = false; // если отрезок пересекает сегмент верёвки, то деактивируем соединение
        }
    }
}

int PhysicsWorld::findAnchorNear(const Vec2& point, float maxDist) const { // ищем ближайший якорь к точку клика мыши
    float bestDistSq = maxDist * maxDist;
    int bestIdx = -1;
    for (int idx : anchorIndices_) {
        float dSq = (particles_[idx].pos - point).lengthSq();
        if (dSq <= bestDistSq) {
            bestDistSq = dSq;
            bestIdx = idx;
        }
    }
    return bestIdx;
}

void PhysicsWorld::moveAnchor(int particleIndex, const Vec2& newPos) {
    if (particleIndex < 0 || particleIndex >= static_cast<int>(particles_.size())) return;
    if (!particles_[particleIndex].pinned) return;

    Vec2 clamped{
        std::clamp(newPos.x, Config::ANCHOR_RADIUS, Config::WORLD_WIDTH - Config::ANCHOR_RADIUS),
        std::clamp(newPos.y, Config::ANCHOR_RADIUS, Config::FLOOR_Y - Config::ANCHOR_RADIUS)
    };
    particles_[particleIndex].pos = clamped;
    particles_[particleIndex].prevPos = clamped;
}

bool PhysicsWorld::isPointOnObstacle(const Vec2& point) const {
    float r = obstacle_.radius * 1.1f;
    return (point - obstacle_.pos).lengthSq() <= r * r;
}

void PhysicsWorld::moveObstacle(const Vec2& newPos) {
    obstacle_.pos.x = std::clamp(newPos.x, obstacle_.radius, Config::WORLD_WIDTH - obstacle_.radius);
    obstacle_.pos.y = std::clamp(newPos.y, obstacle_.radius, Config::FLOOR_Y - obstacle_.radius);
}

void PhysicsWorld::setIterations(int iters) {
    iterations_ = std::clamp(iters, Config::MIN_ITERATIONS, Config::MAX_ITERATIONS);
}

void PhysicsWorld::setSegmentsPerRope(int segments) {
    int clamped = std::clamp(segments, Config::MIN_SEGMENTS, Config::MAX_SEGMENTS);
    if (clamped != segmentsPerRope_) {
        segmentsPerRope_ = clamped;
        resetScene();
    }
}

void PhysicsWorld::setCandyMass(float mass) {
    candyMass_ = std::clamp(mass, Config::MIN_CANDY_MASS, Config::MAX_CANDY_MASS);
    if (candyIndex_ >= 0) {
        particles_[candyIndex_].invMass = 1.0f / candyMass_;
    }
}

void PhysicsWorld::setRopeLength(float lengthMeters) {
    ropeLength_ = std::clamp(lengthMeters, Config::MIN_ROPE_LENGTH, Config::MAX_ROPE_LENGTH);
    // плавно обновляем целевую длину каждого сегмента без сброса сцены
    for (auto& c : constraints_) {
        c.restLength = ropeLength_ * c.lengthFactor;
    }
}

void PhysicsWorld::setFreeEndMode(bool freeEnd) {
    if (freeEndMode_ != freeEnd) {
        freeEndMode_ = freeEnd;
        resetScene();
    }
}

void PhysicsWorld::setMultiChainMode(bool multiChain) {
    if (multiChainMode_ != multiChain) {
        multiChainMode_ = multiChain;
        resetScene();
    }
}

bool PhysicsWorld::segmentsIntersect(const Vec2& a, const Vec2& b, const Vec2& c, const Vec2& d) {
	auto cross = [](const Vec2& u, const Vec2& v) { return u.x * v.y - u.y * v.x; }; // векторное произведение 2D векторов
    Vec2 r = b - a;
    Vec2 s = d - c;
	float denom = cross(r, s); // векторное произведение направлений отрезков
	if (std::abs(denom) < 1e-7f) return false; // если отрезки параллельны, то пересечения нет

	Vec2 ca = c - a; // вектор от начала первого отрезка к началу второго
	float t = cross(ca, s) / denom; // параметр t для первого отрезка (a-b)
	float u = cross(ca, r) / denom; // параметр u для второго отрезка (c-d)
	return (t >= 0.0f && t <= 1.0f && u >= 0.0f && u <= 1.0f); // если t и u в пределах [0,1], то отрезки пересекаются
}
