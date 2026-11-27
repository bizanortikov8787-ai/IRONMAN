// Комета-7. Сюжет «Первый костюм» и открытый город. Вся логика и графика игры.
#pragma once
#include <cmath>
#include <cwchar>
#include <cstdlib>
#include <string>
#include <vector>
#include <algorithm>

// Эти две функции даёт main.cpp
void drawText(float x, float y, const wchar_t* s);
float textWidth(const wchar_t* s);

enum { K_TAB = 9, K_ENTER = 13, K_SHIFT = 16, K_SPACE = 32, K_MOUSE = 1 };
struct Input { bool down[256] = {}, hit[256] = {}; float mx = 0, my = 0, wheel = 0, cx = 0, cy = 0; };

const float PI = 3.14159265f;
struct V { float x, y, z; };
inline V operator+(V a, V b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline V operator-(V a, V b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline V operator*(V a, float k) { return {a.x * k, a.y * k, a.z * k}; }
inline float len(V a) { return std::sqrt(a.x * a.x + a.y * a.y + a.z * a.z); }
inline float clamp01(float t) { return t < 0 ? 0 : t > 1 ? 1 : t; }
inline float smooth(float t) { t = clamp01(t); return t * t * (3 - 2 * t); }
inline float rnd(float a, float b) { return a + (b - a) * (std::rand() / (float)RAND_MAX); }
struct Col { float r, g, b; };
const Col WHITE{.89f, .93f, .98f}, MINT{.30f, .91f, .76f}, DARK{.09f, .15f, .25f}, STEEL{.34f, .40f, .50f},
    CYAN{.49f, .95f, 1.f}, SKIN{.94f, .74f, .56f}, HOODIE{.85f, .48f, .20f}, JEANS{.17f, .21f, .31f},
    HAIR{.25f, .16f, .10f}, GOLD{1.f, .83f, .36f}, RED{.91f, .27f, .43f};

inline Col lerpC(Col a, Col b, float t) { return {a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t}; }
inline Col& ambient() { static Col c{1, 1, 1}; return c; }   // цвет освещения: день, ночь, погода

// Куб с простым освещением граней; glow = светится сам
inline void box(float x, float y, float z, float w, float h, float d, Col c, bool glow = false) {
    float a = x - w / 2, b = x + w / 2, e = y - h / 2, f = y + h / 2, g = z - d / 2, k = z + d / 2;
    Col l = glow ? Col{1, 1, 1} : ambient();
    auto s = [&](float m) { if (glow) m = 1; glColor3f(c.r * m * l.r, c.g * m * l.g, c.b * m * l.b); };
    glBegin(GL_QUADS);
    s(1.0f);  glVertex3f(a, f, g); glVertex3f(a, f, k); glVertex3f(b, f, k); glVertex3f(b, f, g);
    s(.45f);  glVertex3f(a, e, g); glVertex3f(b, e, g); glVertex3f(b, e, k); glVertex3f(a, e, k);
    s(.85f);  glVertex3f(a, e, k); glVertex3f(b, e, k); glVertex3f(b, f, k); glVertex3f(a, f, k);
    s(.62f);  glVertex3f(a, e, g); glVertex3f(a, f, g); glVertex3f(b, f, g); glVertex3f(b, e, g);
    s(.74f);  glVertex3f(b, e, g); glVertex3f(b, f, g); glVertex3f(b, f, k); glVertex3f(b, e, k);
    s(.55f);  glVertex3f(a, e, g); glVertex3f(a, e, k); glVertex3f(a, f, k); glVertex3f(a, f, g);
    glEnd();
}

struct Pose { float armL = 0, armR = 0, spreadL = 0, spreadR = 0, legL = 0, legR = 0, lean = 0, bob = 0, head = 0, wings = 0, kneeL = 0, kneeR = 0, elbowL = 0, elbowR = 0, twist = 0, roll = 0; };
inline Pose mix(Pose a, Pose b, float t) {
    float* p = &a.armL; float* q = &b.armL;
    for (int i = 0; i < (int)(sizeof(Pose) / sizeof(float)); i++) p[i] += (q[i] - p[i]) * t;
    return a;
}

inline Pose heroLanding() {
    Pose p; p.bob = -.42f; p.lean = 40; p.legL = -125; p.kneeL = 85; p.legR = -35; p.kneeR = 90;
    p.armR = -50; p.spreadR = 4; p.armL = 15; p.spreadL = 38; p.head = -35; p.wings = 1; return p;
}

struct Building { float x, z, w, d, h; Col c; bool hq; };
struct Part { float t = 0, hp = 100; bool want = false; };       // деталь костюма
struct Npc { V p; float yaw, walk, talk; Col shirt; int path; };
const wchar_t* const PART_NAME[6] = {L"Шлем", L"Корпус", L"Левая рука", L"Правая рука", L"Левая нога", L"Правая нога"};
struct Spark { V p, v; float t; Col c; };
struct Shot { V p, v; float t; bool enemy; };
struct Drone { V p, home; int hp; float cd, ph, flash; };

enum Stage { TITLE, INTRO, PARTS, RETURN, SUITUP, RINGS, FIGHT, BOSS, WIN, LOSE, FREE };

struct Game {
    Stage stage = TITLE, retry = FIGHT;
    V pos{0, 0, 6}, vel{0, 0, 0};
    float yaw = PI, camYaw = PI, camPitch = .25f, time = 0, st = 0, walk = 0, cool = 0, aim = 0, hurt = 0, shake = 0;
    int hp = 100, line = 0, ring = 0;
    bool owned = false, paused = false, flying = false, quit = false, ui = false;
    Part gear[6]; float callT = -1;                              // шлем, корпус, руки, ноги
    int inside = -1, mission = 0, done = 0, coins = 0, target = 1, weather = 0;
    V doorBack{0, 0, 0}, catPos{0, 0, 0}; std::vector<Npc> npcs;
    float day = .3f, weatherT = 70, msgT = 0, flash = 0, lastYaw = PI; std::wstring msg;
    int screenW = 1280, screenH = 720;
    float curX = 0, curY = 0;
    Col skyColor{.07f, .11f, .22f}; V camEye{0, 0, 0};
    Pose pose;
    float lookX = 0, lookY = 0, zoom = 1, zoomNow = 1, camDist = 7.5f;
    float landT = 0, charge = 0, boost = 0, ringT = 0; bool heroLand = false, climbing = false; V ringPos{0, 0, 0};
    std::vector<Building> city; std::vector<Spark> sparks; std::vector<Shot> shots; std::vector<Drone> drones;
    V parts[3] = {{38, 1, 2}, {-2, 1, -40}, {-38, 1, 20}};
    bool got[3] = {false, false, false};
    V rings[6] = {{0, 12, -18}, {20, 18, -36}, {40, 26, -10}, {18, 32, 24}, {-22, 24, 30}, {-30, 14, -4}};

    Game() {
        std::srand(7);
        city.push_back({0, 23, 12, 10, 14, {.82f, .86f, .93f}, true});       // штаб рядом с площадкой
        for (int i = -4; i <= 4; i++) for (int j = -4; j <= 4; j++) {
            if (std::abs(i) + std::abs(j) < 2 || (i == 0 || j == 0)) continue;
            Col c[] = {{.29f, .33f, .47f}, {.36f, .31f, .49f}, {.25f, .38f, .46f}, {.42f, .35f, .41f}};
            city.push_back({i * 18.f, j * 18.f, rnd(6, 9), rnd(6, 9), rnd(5, 20), c[std::rand() % 4], false});
        }
        Col shirts[] = {{.9f, .35f, .55f}, {.3f, .75f, .45f}, {.95f, .75f, .25f}, {.45f, .55f, .95f}, {.8f, .8f, .85f}};
        for (int i = 0; i < 16; i++) npcs.push_back({{0, 0, 0}, 0, 0, 0, shirts[i % 5], i});
    }
    void go(Stage s) { stage = s; st = 0; line = 0; shots.clear(); }
    void say(const std::wstring& s, float t = 4) { msg = s; msgT = t; }
    bool wears(int i) const { return gear[i].want && gear[i].t >= 1 && callT < 0; }
    bool works(int i) const { return wears(i) && gear[i].hp > 0; }
    bool anyArmor() const { for (auto& g : gear) if (g.want) return true; return false; }
    bool canFly() const { return works(1) && works(4) && works(5); }
    bool canShoot() const { return works(3) || works(2); }
    void equipAll() { owned = true; callT = -1; for (auto& g : gear) { g.want = true; g.t = 1; g.hp = 100; } }
    void callSuit() {
        if (!owned || callT >= 0) return;
        if (inside >= 0) { say(L"Костюм не пролетит в дом. Выйди на улицу."); return; }
        if (flying || vel.y != 0) { say(L"Сначала встань на землю."); return; }
        bool all = true; for (auto& g : gear) all = all && g.want;
        if (all) return;
        callT = 0; for (auto& g : gear) { g.want = true; g.t = 0; } say(L"Костюм летит к тебе!", 2);
    }
    void removeSuit() { if (!anyArmor()) return; callT = -1; for (auto& g : gear) { if (g.want && g.t <= 0) g.t = .01f; g.want = false; } flying = false; boost = 0; charge = 0; say(L"Костюм улетает на базу.", 2); }
    void togglePart(int i) {
        if (!owned || callT >= 0) return;
        if (!gear[i].want && inside >= 0) { say(L"Деталь не пролетит в дом. Выйди на улицу."); return; }
        gear[i].want = !gear[i].want;
        say(std::wstring(PART_NAME[i]) + (gear[i].want ? L": летит к тебе" : L": улетает на базу"), 2);
        if (!canFly()) flying = false;
    }
    void damagePart() {
        std::vector<int> on; for (int i = 0; i < 6; i++) if (works(i)) on.push_back(i);
        if (on.empty()) return;
        int i = on[std::rand() % on.size()]; gear[i].hp = std::max(0.f, gear[i].hp - rnd(12, 28));
        if (gear[i].hp <= 0) { say(std::wstring(PART_NAME[i]) + L": сломано! Почини на базе клавишей T."); if (!canFly()) flying = false; }
    }
    V doorOf(const Building& b) const { return {b.x, 0, b.z - b.d / 2 - 1.2f}; }
    float panelY() const { return screenH * .5f - 130; }
    // Прямоугольник детали на схеме слева: x, y, ширина, высота
    void partRect(int i, float& x, float& y, float& w, float& h) const {
        const float r[6][4] = {{62, 0, 44, 40}, {52, 44, 64, 76}, {122, 44, 26, 76}, {20, 44, 26, 76}, {86, 124, 30, 90}, {52, 124, 30, 90}};
        x = 20 + r[i][0]; y = panelY() + r[i][1]; w = r[i][2]; h = r[i][3];
    }
    bool wantsMouse() const { return !paused && !ui && stage != TITLE && stage != INTRO && stage != WIN && stage != LOSE; }

    // Жители гуляют вокруг кварталов
    void walkNpcs(float dt) {
        for (auto& n : npcs) {
            n.talk = std::max(0.f, n.talk - dt);
            if (n.talk > 0) { n.yaw = std::atan2(pos.x - n.p.x, pos.z - n.p.z); n.walk = 0; continue; }
            float cx = ((n.path % 4) * 2 - 3) * 18.f + 9, cz = ((n.path / 4) * 2 - 3) * 18.f + 9, side = 36;
            float d = std::fmod(time * (1.6f + n.path % 3 * .4f) + n.path * 31, side * 4);
            int e = (int)(d / side); float k = d - e * side - side / 2, half = side / 2;
            V q = e == 0 ? V{k, 0, -half} : e == 1 ? V{half, 0, k} : e == 2 ? V{-k, 0, half} : V{-half, 0, -k};
            V next{std::max(-84.f, std::min(84.f, cx + q.x)), 0, std::max(-84.f, std::min(84.f, cz + q.z))};
            n.yaw = e == 0 ? PI / 2 : e == 1 ? 0 : e == 2 ? -PI / 2 : PI; n.p = next; n.walk += dt * 6;
        }
    }
    const wchar_t* chatter(int i) const {
        const wchar_t* t[] = {L"Привет! Видел, кто-то летает над крышами?", L"В штабе у площадки дают задания.", L"Скорее бы кончился дождь...",
            L"Я живу тут рядом. Заходи в любой дом!", L"Ночью город особенно красивый.", L"Если костюм сломается, чини его на базе."};
        return t[i % 6];
    }
    void startMission() {
        mission = done % 3 + 1; target = 1 + std::rand() % ((int)city.size() - 1);
        if (mission == 1) say(L"Капитан: отнеси посылку жильцу дома под жёлтым лучом.", 6);
        if (mission == 2) { spawnDrones(5, false); say(L"Капитан: над городом 5 дронов. Сбей их!", 6); }
        if (mission == 3) { Building& b = city[target]; catPos = {b.x, b.h + .3f, b.z}; say(L"Капитан: кот застрял на крыше под жёлтым лучом. Спаси его!", 6); }
    }
    void finishMission(const wchar_t* text) { mission = 0; done++; coins += 100; say(std::wstring(text) + L"  +100 монет", 5); burst(pos + V{0, 3, 0}, GOLD, 80, 10); }

    // Клавиша E: двери, люди, задания
    void interact() {
        if (inside >= 0) {
            if (pos.z < -4.8f && std::fabs(pos.x) < 2) { inside = -1; pos = doorBack; yaw = camYaw = PI; vel = {0, 0, 0}; return; }
            if (len(pos - V{1.5f, 0, 3}) < 3.2f) {
                if (city[inside].hq) {
                    if (!owned) say(L"Капитан: сначала собери костюм, тогда будут задания.");
                    else if (stage != FREE) say(L"Капитан: сначала победи рой, потом приходи за заданиями.");
                    else if (!mission) startMission(); else say(L"Капитан: ты ещё не закончил прошлое задание.");
                } else if (mission == 1 && inside == target) finishMission(L"Жилец: спасибо за посылку!");
                else say(std::wstring(L"Жилец: ") + chatter(inside));
            }
            return;
        }
        if (mission == 3 && len(pos - catPos) < 3.5f) { finishMission(L"Кот спасён!"); return; }
        for (int i = 0; i < (int)city.size(); i++) {
            V d = doorOf(city[i]);
            if (pos.y < 1 && std::fabs(pos.x - d.x) < 2.2f && std::fabs(pos.z - d.z) < 1.8f) {
                inside = i; doorBack = {d.x, 0, d.z - .3f}; pos = {0, 0, -5}; vel = {0, 0, 0}; yaw = camYaw = 0; camPitch = .4f; flying = false; boost = charge = 0; callT = callT >= 0 ? -1 : callT;
                for (auto& g : gear) g.t = g.want ? 1.f : 0.f;
                say(city[i].hq ? L"Штаб. Подойди к капитану и нажми E." : L"Ты в гостях. E у жильца: поговорить.", 3); return;
            }
        }
        for (auto& n : npcs) if (len(n.p - pos) < 3) { n.talk = 4; say(std::wstring(L"Житель: ") + chatter(n.path)); return; }
    }
    void burst(V p, Col c, int n, float force = 9) {
        for (int i = 0; i < n; i++) sparks.push_back({p, {rnd(-force, force), rnd(-force * .5f, force), rnd(-force, force)}, rnd(.3f, .9f), c});
    }
    void spawnDrones(int n, bool boss) {
        drones.clear();
        for (int i = 0; i < n; i++) {
            float a = i * 2 * PI / n;
            V h = boss ? V{0, 22, -28} : V{std::cos(a) * 26, 12.f + (i % 3) * 5, std::sin(a) * 26};
            drones.push_back({h + V{0, 30, 0}, h, boss ? 60 : 3, rnd(2, 4), a, 0});
        }
    }
    const Building* inside_(float x, float z) const {
        for (auto& b : city) if (std::fabs(x - b.x) < b.w / 2 + .7f && std::fabs(z - b.z) < b.d / 2 + .7f) return &b;
        return nullptr;
    }

    // Диалоги: пары «кто говорит, что говорит»
    std::vector<std::pair<const wchar_t*, const wchar_t*>> talk() const {
        if (stage == INTRO) return {
            {L"Искра", L"Макс, проснись! Над городом чужие дроны."},
            {L"Макс", L"Дедушкин костюм... «Комета». Он же разобран!"},
            {L"Искра", L"Три детали разбросало по городу: ядро, крылья и шлем."},
            {L"Макс", L"Значит, соберу. Показывай, где они."}};
        if (stage == WIN) return {
            {L"Искра", L"Матка роя уничтожена. Город спасён!"},
            {L"Макс", L"Это ведь не всё, да?"},
            {L"Искра", L"Сигнал шёл с Луны. Продолжение в главе 2."}};
        return {};
    }

    void update(float dt, Input& in) {
        if (in.hit[27] && stage != TITLE) paused = !paused;
        if (paused) { if (in.hit['Q']) quit = true; return; }
        time += dt; st += dt; ringT = std::max(0.f, ringT - dt); msgT = std::max(0.f, msgT - dt);
        day = std::fmod(day + dt / 240, 1.f);                 // сутки длятся 4 минуты
        if (in.hit['V'] || (weatherT -= dt) <= 0) { weather = (weather + 1) % 4; weatherT = 70; const wchar_t* w[] = {L"ясно", L"дождь", L"снег", L"туман"}; say(std::wstring(L"Погода: ") + w[weather], 2); }
        flash = std::max(0.f, flash - dt * 3); if (weather == 1 && std::rand() % 600 == 0) flash = .6f;
        walkNpcs(dt);
        // Колесо мыши, два пальца на тачпаде или Z/X приближают камеру
        zoom *= std::exp(-in.wheel * .08f + ((float)in.down['X'] - (float)in.down['Z']) * dt * 1.2f);
        zoom = std::max(.45f, std::min(2.4f, zoom));
        zoomNow += (zoom - zoomNow) * clamp01(dt * 8);
        float wantDist = inside >= 0 ? 8.f : stage == SUITUP ? 8.5f - smooth((st - 5.5f) / 1.5f) * 1.5f : stage == INTRO || stage == WIN || stage == TITLE ? 7.5f : flying ? 11.f : 9.f;
        camDist += (wantDist - camDist) * clamp01(dt * 3);
        for (auto& s : sparks) { s.t -= dt; s.v.y -= 12 * dt; s.p = s.p + s.v * dt; }
        sparks.erase(std::remove_if(sparks.begin(), sparks.end(), [](const Spark& s) { return s.t <= 0; }), sparks.end());
        hurt = std::max(0.f, hurt - dt); shake = std::max(0.f, shake - dt * 2);
        if (stage == TITLE) {
            camYaw = PI + std::sin(time * .3f) * .6f; animate(dt, 0);
            if (in.hit[K_ENTER]) { go(INTRO); camYaw = PI; }
            if (in.hit['G']) { equipAll(); go(FREE); camYaw = PI; say(L"Свободный режим. Задания ждут в штабе позади тебя.", 6); }
            return;
        }
        if (stage == INTRO || stage == WIN) {
            animate(dt, 0);
            if (in.hit[K_ENTER] || in.hit[K_SPACE]) {
                if (++line >= (int)talk().size()) { if (stage == INTRO) go(PARTS); else { go(FREE); say(L"Город открыт! Загляни в штаб за заданиями.", 6); } }
            }
            return;
        }
        if (stage == LOSE) {
            if (in.hit[K_ENTER]) { hp = 100; pos = {0, 0, 6}; vel = {0, 0, 0}; flying = false; equipAll(); go(retry); if (retry != FREE) spawnDrones(retry == BOSS ? 1 : 6, retry == BOSS); else { drones.clear(); mission = 0; } }
            return;
        }
        if (stage == SUITUP) { suitScene(dt); return; }

        if (owned) {
            if (in.hit[K_TAB]) ui = !ui;
            if (in.hit['Q']) callSuit();
            if (in.hit['N']) removeSuit();
            for (int i = 0; i < 6; i++) {
                float x, y, w, h; partRect(i, x, y, w, h);
                if (in.hit['1' + i] || (ui && in.hit[K_MOUSE] && in.cx >= x && in.cx <= x + w && in.cy >= y && in.cy <= y + h)) togglePart(i);
            }
            if (in.hit['T']) {
                if (inside == 0 || (inside < 0 && len(pos) < 8)) { for (auto& g : gear) g.hp = 100; hp = 100; burst(pos + V{0, 2, 0}, MINT, 90, 8); say(L"Костюм починен.", 3); }
                else say(L"Чинить можно только на базе: на площадке или в штабе.");
            }
        }
        for (auto& g : gear) if (callT < 0) g.t = clamp01(g.t + (g.want ? dt / 1.1f : -dt / .9f));
        if (callT >= 0 && (callT += dt) > 3.5f) { callT = -1; for (auto& g : gear) g.t = 1; burst(pos + V{0, 2, 0}, CYAN, 70, 8); shake = .4f; }
        curX = in.cx; curY = in.cy;
        if (ui) { in.mx = in.my = 0; }
        lookX += in.mx; lookY += in.my;
        float part = clamp01(dt * 14), tx = lookX * part, ty = lookY * part; lookX -= tx; lookY -= ty;
        camYaw -= tx * .003f; camPitch = std::max(-.9f, std::min(1.1f, camPitch + ty * .0025f));
        landT = std::max(0.f, landT - dt); boost = std::max(0.f, boost - dt);
        bool locked = (heroLand && landT > .2f) || charge > 0 || callT >= 0;
        float f = (float)in.down['W'] - (float)in.down['S'], r = (float)in.down['D'] - (float)in.down['A'];
        float n = std::max(1.f, std::sqrt(f * f + r * r)), sn = std::sin(camYaw), cs = std::cos(camYaw);
        V dir{(sn * f - cs * r) / n, 0, (cs * f + sn * r) / n};
        if (locked) { f = r = 0; dir = {0, 0, 0}; }
        // Сверхвзлёт: сначала присед и заряд, потом рывок вверх
        bool onFloor = vel.y == 0 && !flying;
        if (canFly() && inside < 0 && in.hit['R'] && onFloor && charge <= 0) { charge = .6f; landT = 0; }
        if (charge > 0) {
            charge -= dt; shake = std::max(shake, .25f * (1 - charge / .6f));
            float a = time * 17; sparks.push_back({pos + V{std::cos(a) * 2, .1f, std::sin(a) * 2}, {-std::cos(a) * 4, 3, -std::sin(a) * 4}, .4f, CYAN});
            if (charge <= 0) { charge = 0; flying = true; boost = .8f; vel.y = 55; shake = 1; ringT = .6f; ringPos = pos; burst(pos, CYAN, 140, 16); }
        }
        if (in.hit['F'] && owned && !canFly() && !locked) say(L"Для полёта нужны целые корпус и обе ноги.");
        if (canFly() && inside < 0 && in.hit['F'] && !locked) { flying = !flying; if (flying) { vel.y = 10; burst(pos, CYAN, 30, 6); } else boost = 0; }
        float speed = flying ? (in.down[K_SHIFT] ? 34.f : 18.f) : (in.down[K_SHIFT] ? 13.f : 6.5f);
        float k = clamp01(dt * (flying ? 3.f : 7.f));
        vel.x += (dir.x * speed - vel.x) * k; vel.z += (dir.z * speed - vel.z) * k;
        if (flying) {
            if (boost > 0) vel.y -= 25 * dt;
            else { float want = in.down['C'] ? -24.f : in.down[K_SPACE] ? 14.f : 0.f; vel.y += (want - vel.y) * clamp01(dt * 4); }
        } else { vel.y = std::max(-45.f, vel.y - (vel.y > 0 ? 28.f : 42.f) * dt); }
        bool wall = false; float floor = 0;
        if (inside >= 0) {
            pos.x = std::max(-6.3f, std::min(6.3f, pos.x + vel.x * dt)); pos.z = std::max(-6.3f, std::min(6.3f, pos.z + vel.z * dt)); climbing = false;
        } else {
            float nx = std::max(-85.f, std::min(85.f, pos.x + vel.x * dt)), nz = std::max(-85.f, std::min(85.f, pos.z + vel.z * dt));
            const Building* b = inside_(nx, pos.z); if (!b || pos.y >= b->h - .05f) pos.x = nx; else { vel.x = 0; wall = true; }
            b = inside_(pos.x, nz); if (!b || pos.y >= b->h - .05f) pos.z = nz; else { vel.z = 0; wall = true; }
            climbing = wall && !flying && !locked && in.down[K_SPACE] && (f || r);
            if (climbing) vel.y = 8;
            b = inside_(pos.x, pos.z); floor = b && pos.y >= b->h - .5f ? b->h : 0;
        }
        float fall = vel.y;
        pos.y = std::min(90.f, pos.y + vel.y * dt);
        if (pos.y <= floor) {
            pos.y = floor; vel.y = 0;
            if (works(4) && works(5) && fall < -15) { heroLand = true; landT = .85f; shake = .9f; ringT = .6f; ringPos = pos; vel.x = vel.z = 0; flying = false; burst(pos, CYAN, 90, 13); burst(pos, STEEL, 40, 9); }
            else if (fall < -6) { heroLand = false; landT = .16f; burst(pos, STEEL, 10, 4); }
            if (flying && fall < -2) flying = false;
            if (!flying && !locked && in.down[K_SPACE]) { vel.y = 11.5f; landT = 0; }
        }
        bool grounded = pos.y <= floor + .05f;
        if (aim > 0 || f || r) {
            float to = aim > 0 ? camYaw : std::atan2(dir.x, dir.z);
            yaw += std::remainder(to - yaw, 2 * PI) * clamp01(dt * (aim > 0 ? 22.f : 9.f));
        }
        float hs = std::sqrt(vel.x * vel.x + vel.z * vel.z);
        if (grounded) walk += hs * dt * 1.15f;
        cool -= dt; aim -= dt;
        if (canShoot() && !ui && inside < 0 && !locked && in.down[K_MOUSE] && cool <= 0) fire();
        animate(dt, grounded ? hs : -1, pos.y - floor);
        if (flying && std::rand() % 2) for (int s : {-1, 1}) sparks.push_back({pos + V{std::cos(yaw) * .3f * s, .1f, -std::sin(yaw) * .3f * s}, {rnd(-1, 1), rnd(-7, -3), rnd(-1, 1)}, .35f, CYAN});

        V chest = pos + V{0, 1.8f, 0};
        if (stage == PARTS) {
            int count = 0;
            for (int i = 0; i < 3; i++) {
                if (!got[i] && len(parts[i] - chest) < 2.6f) { got[i] = true; burst(parts[i], GOLD, 50); }
                count += got[i];
            }
            if (count == 3) go(RETURN);
        } else if (stage == RETURN && inside < 0 && len(pos) < 3 && in.hit['E']) { go(SUITUP); pos = {0, 0, 0}; vel = {0, 0, 0}; yaw = 0; return; }
        else if (stage == RINGS && inside < 0 && len(rings[ring] - chest) < 4) {
            burst(rings[ring], MINT, 40);
            if (++ring == 6) { go(FIGHT); spawnDrones(6, false); }
        }
        if (in.hit['E'] && !locked) interact();
        if (inside < 0 && (stage == FIGHT || stage == BOSS || (stage == FREE && !drones.empty()))) combat(dt);
    }

    void fire() {
        cool = .18f; aim = .45f;
        float side = works(3) ? 1.f : -1.f;
        V from = pos + V{-std::cos(camYaw) * .85f * side, 2.2f, std::sin(camYaw) * .85f * side};
        V to = pos + V{std::sin(camYaw) * std::cos(camPitch) * 50, 3 - std::sin(camPitch) * 50, std::cos(camYaw) * std::cos(camPitch) * 50};
        float best = .93f; V look = to - from; look = look * (1 / len(look));
        for (auto& d : drones) { V q = d.p - from; float l = len(q); V u = q * (1 / l); float dot = u.x * look.x + u.y * look.y + u.z * look.z; if (dot > best && l < 70) { best = dot; to = d.p; } }
        V v = to - from; shots.push_back({from, v * (80 / len(v)), 1.2f, false});
        burst(from, CYAN, 4, 3);
    }

    void combat(float dt) {
        V chest = pos + V{0, 1.8f, 0}; bool boss = stage == BOSS;
        for (auto& d : drones) {
            d.ph += dt; d.flash -= dt;
            V want = d.home + V{std::sin(d.ph * .8f) * (boss ? 22.f : 7.f), std::sin(d.ph * 1.7f) * 3, std::cos(d.ph * .6f) * (boss ? 10.f : 7.f)};
            d.p = d.p + (want - d.p) * clamp01(dt * 1.5f);
            if ((d.cd -= dt) <= 0) {
                d.cd = boss ? (d.hp < 30 ? .8f : 1.4f) : rnd(2.2f, 4);
                for (int i = boss ? -2 : 0; i <= (boss ? 2 : 0); i++) { V v = chest - d.p + V{i * 3.f, 0, i * 2.f}; shots.push_back({d.p, v * (24 / len(v)), 4, true}); }
            }
        }
        for (auto& s : shots) {
            s.t -= dt; s.p = s.p + s.v * dt;
            if (s.enemy) { if (len(s.p - chest) < 1.3f) { s.t = 0; hp -= anyArmor() ? 7 : 12; damagePart(); hurt = .35f; shake = .3f; burst(s.p, RED, 14); } }
            else for (auto& d : drones) if (s.t > 0 && d.hp > 0 && len(s.p - d.p) < (boss ? 4.f : 1.8f)) { s.t = 0; d.hp--; d.flash = .1f; burst(s.p, GOLD, 8, 5); if (d.hp <= 0) burst(d.p, GOLD, boss ? 220 : 50, boss ? 20.f : 10.f); }
        }
        shots.erase(std::remove_if(shots.begin(), shots.end(), [](const Shot& s) { return s.t <= 0; }), shots.end());
        drones.erase(std::remove_if(drones.begin(), drones.end(), [](const Drone& d) { return d.hp <= 0; }), drones.end());
        if (hp <= 0) { retry = stage; go(LOSE); }
        else if (drones.empty() && stage == FREE) { hp = 100; if (mission == 2) finishMission(L"Все дроны сбиты!"); }
        else if (drones.empty()) { if (boss) { go(WIN); flying = false; pos.y = 0; pos = {0, 0, 6}; yaw = 0; camYaw = PI; camPitch = .2f; } else { hp = 100; go(BOSS); spawnDrones(1, true); } }
    }

    // Сцена переодевания: подъём, сборка деталей, вспышка, поза героя
    void suitScene(float dt) {
        camYaw = PI + std::min(0.f, st - 6.8f) * .9f; camPitch = .12f;
        pos.y = st < 5.2f ? smooth(st / 1.2f) * 2.2f : 2.2f * (1 - smooth((st - 5.2f) / .35f));
        Pose p;
        if (st < 5.2f) { p.spreadL = p.spreadR = 55 * smooth(st); p.head = -12; p.legL = -6; p.legR = 6; }
        else if (st < 6.3f) p = heroLanding();
        else { p.armR = -165; p.spreadL = 25; p.wings = 1; p.head = -8; }
        pose = mix(pose, p, clamp01(dt * 9));
        if (st < 4.6f && std::rand() % 3 == 0) { float a = st * 9; sparks.push_back({{std::cos(a) * 3, 0, std::sin(a) * 3}, {0, rnd(5, 11), 0}, .8f, CYAN}); }
        if (st >= 4.6f && st - dt < 4.6f) burst({0, 4, 0}, CYAN, 160, 14);
        if (st >= 5.5f && st - dt < 5.5f) { shake = .8f; burst({0, .2f, 0}, MINT, 120, 15); }
        if (st > 8) { equipAll(); go(RINGS); camYaw = PI; camPitch = .15f; yaw = PI; }
    }

    // speed < 0 значит персонаж в воздухе, height это высота над полом
    void animate(float dt, float speed, float height = 0) {
        Pose p; float rate = 12;
        if (charge > 0) { p.bob = -.5f; p.lean = 22; p.legL = p.legR = -75; p.kneeL = p.kneeR = 105; p.armL = p.armR = 25; p.spreadL = p.spreadR = 30; p.head = -30; p.wings = 1; }
        else if (boost > 0) { p.armL = p.armR = 8; p.spreadL = p.spreadR = 14; p.head = -20; p.wings = 1; p.kneeR = 12; rate = 20; }
        else if (flying) {
            float fast = clamp01(std::sqrt(vel.x * vel.x + vel.z * vel.z) / 30);
            p.lean = fast * 75; p.armL = p.armR = 25 * fast; p.spreadL = p.spreadR = 20 - 10 * fast;
            p.legL = 4 + std::sin(time * 3) * 4; p.legR = -4 - std::sin(time * 3) * 4; p.kneeL = 18 * (1 - fast); p.kneeR = 8; p.head = -fast * 55; p.wings = 1; p.bob = std::sin(time * 2.5f) * .15f * (1 - fast);
        } else if (climbing) {
            float a = std::sin(time * 11);
            p.armL = -150 + a * 30; p.armR = -150 - a * 30; p.legL = -40 - a * 30; p.legR = -40 + a * 30; p.kneeL = 55 + a * 30; p.kneeR = 55 - a * 30; p.head = -20;
        } else if (speed < 0 && vel.y < -9 && height > 1.5f) {          // пикирование: наклон, руки и ноги назад
            float flutter = std::sin(time * 14) * 3;
            p.lean = 68; p.armL = 28 + flutter; p.armR = 28 - flutter; p.spreadL = p.spreadR = 16; p.legL = 12 - flutter; p.legR = 12 + flutter; p.kneeL = p.kneeR = 16; p.head = -55; rate = 9;
        } else if (speed < 0 && vel.y > 0) { p.armL = -150; p.armR = -40; p.spreadL = p.spreadR = 14; p.legL = -60; p.kneeL = 85; p.legR = 12; p.kneeR = 30; p.lean = 8; p.head = -10; }
        else if (speed < 0) { p.armL = p.armR = -25; p.spreadL = p.spreadR = 45; p.legL = -18; p.legR = -4; p.kneeL = 35; p.kneeR = 20; }
        else if (speed > .6f) {
            float run = clamp01((speed - 7) / 5), sw = std::sin(walk), c = std::cos(walk);
            float step = std::min(1.f, speed / 6) * (30 + 22 * run), bend = 48 + 40 * run;
            p.legL = -sw * step - 4 * run; p.legR = sw * step - 4 * run;                       // колено сгибается, пока нога идёт вперёд
            p.kneeL = 5 + std::pow(std::max(0.f, c), 1.4f) * bend; p.kneeR = 5 + std::pow(std::max(0.f, -c), 1.4f) * bend;
            p.armL = sw * step * (.7f + .4f * run); p.armR = -p.armL; p.spreadL = p.spreadR = 5;
            p.elbowL = -(12 + 60 * run + std::max(0.f, -sw) * 22); p.elbowR = -(12 + 60 * run + std::max(0.f, sw) * 22);
            p.twist = sw * (5 + 5 * run); p.roll = c * 2.2f * (1 - run); p.lean = 3 + 14 * run; p.head = -2 - 9 * run;
            p.bob = (std::fabs(c) - .6f) * (.1f + .1f * run); rate = 16;
        } else { float s = std::sin(time * 2); p.spreadL = p.spreadR = 4 + s * 2; p.bob = s * .025f; p.head = std::sin(time * .7f) * 4; p.elbowL = p.elbowR = -8 - s * 3; p.twist = std::sin(time * .45f) * 3; p.roll = std::sin(time * .6f) * 1.2f; }
        if (callT >= 0) { p = Pose(); p.spreadL = p.spreadR = 40; p.legL = -5; p.legR = 5; p.head = callT < 1.5f ? -18.f : 0.f; p.wings = 1; }
        if (stage == WIN) { p.armR = -165 + std::sin(time * 6) * 12; p.spreadL = 30; p.wings = 1; p.bob = std::fabs(std::sin(time * 3)) * .25f; }
        if (landT > 0 && heroLand) { if (landT > .25f) { p = heroLanding(); rate = 28; } else rate = 9; }
        else if (landT > 0 && speed >= 0) { p.bob = -.16f; p.legL = p.legR = -30; p.kneeL = p.kneeR = 55; p.lean = 8; rate = 22; }
        if (aim > 0 && !(heroLand && landT > 0)) { if (works(3)) { p.armR = -90 + camPitch * 50; p.elbowR = 0; } else { p.armL = -90 + camPitch * 50; p.elbowL = 0; } p.head = camPitch * 25; p.twist = 0; }
        pose = mix(pose, p, clamp01(dt * rate));
    }

    // ---------- Рисование ----------
    // Деталь костюма: part 0 шлем, 1 корпус, 2-3 руки, 4-5 ноги
    void armor(int part, float x, float y, float z, float w, float h, float d, Col c, bool glow = false) {
        const Part& g = gear[part];
        float t = 1; V off{0, 0, 0}; float spin = 0; bool bright = false;
        if (stage == SUITUP) {                       // первая сборка: детали прилетают по спирали
            const int order[6] = {5, 3, 4, 4, 0, 1};
            t = smooth((st - 1.0f - order[part] * .65f) / .8f); if (t <= 0) return;
            float e = 1 - t; spin = e * 540; off = {e * (part % 2 ? 7.f : -7.f), e * 3, e * 4}; bright = t < 1;
        } else if (callT >= 0) {                     // вызов: весь костюм прилетает, зависает и надевается
            V hover{0, .35f, -2.8f}, from{14, 24, -34};
            float fly = smooth(callT / 1.5f), put = smooth((callT - 1.9f - part * .18f) / .5f);
            V open{part == 2 || part == 4 ? .5f : part == 3 || part == 5 ? -.5f : 0, part == 0 ? .6f : 0, part == 1 ? -.6f : 0};
            float spread = smooth((callT - 1.55f) / .35f);
            off = (from + (hover - from) * fly + open * spread) * (1 - put); bright = put > 0 && put < 1;
        } else {
            if (g.t <= 0 || !owned) return;
            t = smooth(g.t); float e = 1 - t; V from{part % 2 ? 9.f : -9.f, 16, -18};
            off = from * e; spin = e * 720; bright = t < 1;
        }
        Col col = c;
        if (g.hp <= 0) col = lerpC(c, {.8f, .1f, .1f}, .6f + .3f * std::sin(time * 8));
        else if (g.hp < 50) col = lerpC(c, {.5f, .2f, .15f}, .45f);
        glPushMatrix(); glTranslatef(off.x, off.y, off.z); glTranslatef(x, y, z);
        if (spin != 0) glRotatef(spin, .3f, 1, .2f);
        box(0, 0, 0, w, h, d, bright ? CYAN : col, (glow && g.hp > 0) || bright);
        glPopMatrix();
    }
    bool thruster() const { return flying || boost > 0; }
    void hero() {
        glPushMatrix(); glTranslatef(pos.x, pos.y + pose.bob, pos.z); glRotatef(yaw * 180 / PI, 0, 1, 0);
        glTranslatef(0, 1.2f, 0); glRotatef(pose.lean, 1, 0, 0); glRotatef(pose.roll, 0, 0, 1); glTranslatef(0, -1.2f, 0);
        for (int s : {-1, 1}) {          // ноги: бедро и голень
            glPushMatrix(); glTranslatef(s * .29f, 1.2f, 0); glRotatef(s < 0 ? pose.legR : pose.legL, 1, 0, 0);
            int o = s < 0 ? 5 : 4;
            box(0, -.3f, 0, .48f, .66f, .48f, JEANS); armor(o, 0, -.3f, 0, .6f, .58f, .6f, STEEL);
            glTranslatef(0, -.6f, 0); glRotatef(s < 0 ? pose.kneeR : pose.kneeL, 1, 0, 0);
            box(0, -.28f, 0, .46f, .6f, .46f, JEANS); box(0, -.5f, .06f, .5f, .2f, .6f, DARK);
            armor(o, 0, -.32f, .03f, .66f, .62f, .68f, WHITE); armor(o, 0, -.22f, .39f, .3f, .22f, .05f, MINT, true);
            if (thruster() && works(o)) { float l = rnd(.4f, .9f) + std::min(2.f, len(vel) * .03f); box(0, -.65f - l / 2, 0, .3f, l, .3f, CYAN, true); box(0, -.65f - l * .3f, 0, .16f, l * .6f, .16f, {1, 1, 1}, true); }
            glPopMatrix();
        }
        glPushMatrix(); glRotatef(pose.twist, 0, 1, 0);
        box(0, 1.82f, 0, 1.1f, 1.25f, .58f, HOODIE);
        armor(1, 0, 1.98f, 0, 1.28f, .92f, .76f, WHITE); armor(1, 0, 1.34f, 0, 1.16f, .34f, .68f, STEEL);
        armor(1, -.28f, 2.14f, .41f, .46f, .12f, .06f, MINT, true); armor(1, .28f, 2.14f, .41f, .46f, .12f, .06f, MINT, true);
        armor(1, 0, 1.95f, -.54f, .8f, 1.0f, .34f, STEEL);
        for (int s : {-1, 1}) {          // крылья раскрываются в полёте
            float open = stage == SUITUP ? smooth((st - 5.2f) / .6f) : pose.wings;
            glPushMatrix(); glTranslatef(s * .35f, 2.25f, -.72f); glRotatef(s * (-70 + 90 * open), 0, 0, 1); glRotatef(s * 22 * open, 0, 1, 0);
            armor(1, s * .85f, 0, 0, 1.7f, .26f, .1f, MINT); armor(1, s * .7f, -.28f, 0, 1.25f, .2f, .08f, WHITE); armor(1, s * .5f, -.52f, 0, .85f, .16f, .06f, STEEL);
            armor(1, s * 1.76f, 0, 0, .14f, .26f, .12f, CYAN, true);
            glPopMatrix();
        }
        for (int s : {-1, 1}) {          // руки: плечо и предплечье (s=-1 правая)
            glPushMatrix(); glTranslatef(s * .8f, 2.35f, 0); glRotatef(s * (s < 0 ? pose.spreadR : pose.spreadL), 0, 0, 1); glRotatef(s < 0 ? pose.armR : pose.armL, 1, 0, 0);
            int o = s < 0 ? 3 : 2;
            box(0, -.24f, 0, .43f, .62f, .43f, HOODIE); armor(o, s * .04f, -.02f, 0, .72f, .46f, .72f, MINT);
            glTranslatef(0, -.52f, 0); glRotatef(s < 0 ? pose.elbowR : pose.elbowL, 1, 0, 0);
            box(0, -.26f, 0, .41f, .56f, .41f, HOODIE); box(0, -.65f, 0, .38f, .24f, .38f, SKIN);
            armor(o, 0, -.33f, 0, .6f, .68f, .6f, WHITE); armor(o, 0, -.03f, 0, .62f, .08f, .62f, CYAN, true);
            if (aim > .35f && works(o) && (s < 0 || !works(3))) box(0, -.98f, 0, .34f, .34f, .34f, CYAN, true);
            glPopMatrix();
        }
        glPushMatrix(); glTranslatef(0, 2.5f, 0); glRotatef(pose.head, 1, 0, 0);
        box(0, .43f, 0, .8f, .8f, .8f, SKIN); box(0, .87f, -.04f, .86f, .18f, .86f, HAIR); box(0, .55f, -.4f, .86f, .5f, .1f, HAIR);
        for (int s : {-1, 1}) box(s * .18f, .48f, .41f, .12f, std::fmod(time, 3.5f) < .12f ? .03f : .15f, .03f, DARK);
        box(0, .23f, .41f, .3f, .06f, .03f, {.55f, .23f, .23f});
        armor(0, 0, .46f, 0, .98f, .98f, .98f, WHITE); armor(0, 0, .99f, -.05f, .2f, .12f, .8f, MINT);
        armor(0, 0, .49f, .5f, .76f, .26f, .06f, DARK); armor(0, 0, .5f, .535f, .62f, .07f, .02f, CYAN, true);
        armor(0, -.53f, .45f, 0, .1f, .3f, .3f, MINT); armor(0, .53f, .45f, 0, .1f, .3f, .3f, MINT);
        glPopMatrix(); glPopMatrix(); glPopMatrix();
    }

    // Простой житель с гуляющими руками и ногами
    void person(V p, float face, float w, Col shirt, bool umbrella = false) {
        glPushMatrix(); glTranslatef(p.x, p.y, p.z); glRotatef(face * 180 / PI, 0, 1, 0);
        float a = w != 0 ? std::sin(w) * 32 : 0;
        for (int s : {-1, 1}) {
            glPushMatrix(); glTranslatef(s * .26f, 1.15f, 0); glRotatef(a * s, 1, 0, 0); box(0, -.57f, 0, .44f, 1.15f, .44f, JEANS); glPopMatrix();
            glPushMatrix(); glTranslatef(s * .72f, 2.2f, 0); glRotatef(umbrella && s < 0 ? -150.f : -a * s, 1, 0, 0); box(0, -.5f, 0, .36f, 1.05f, .36f, shirt);
            if (umbrella && s < 0) { box(0, -1.4f, 0, .07f, 1.1f, .07f, DARK); box(0, -1.95f, 0, 1.9f, .16f, 1.9f, {.8f, .2f, .3f}); }
            glPopMatrix();
        }
        box(0, 1.7f, 0, 1.02f, 1.15f, .54f, shirt); box(0, 2.67f, 0, .74f, .74f, .74f, SKIN); box(0, 3.07f, -.03f, .8f, .16f, .8f, HAIR);
        for (int s : {-1, 1}) box(s * .16f, 2.72f, .38f, .1f, .12f, .03f, DARK);
        glPopMatrix();
    }
    void beam(float x, float y, float z, Col c) { for (int j = 0; j < 14; j++) box(x, y + 2 + j * 2.5f + std::fmod(time * 2, 2.5f), z, .25f, 1.2f, .25f, c, true); }

    void room() {
        const Building& b = city[inside]; int n = inside;
        ambient() = {.95f, .9f, .82f};
        Col wallC = b.hq ? Col{.55f, .65f, .78f} : lerpC(b.c, {1, 1, 1}, .35f);
        box(0, -.25f, 0, 14, .5f, 14, b.hq ? Col{.25f, .3f, .38f} : Col{.55f, .38f, .24f});
        for (int i = -3; i <= 3; i++) box(i * 2.f, .01f, 0, .06f, .02f, 14, DARK);
        float ex = camEye.x, ez = camEye.z;           // стену перед камерой не рисуем
        if (ex > -7) box(-7.1f, 2.5f, 0, .2f, 5, 14, wallC);
        if (ex < 7) box(7.1f, 2.5f, 0, .2f, 5, 14, wallC);
        if (ez < 7) box(0, 2.5f, 7.1f, 14, 5, .2f, wallC);
        if (ez > -7) { box(0, 2.5f, -7.1f, 14, 5, .2f, wallC); box(0, 1.8f, -6.95f, 2.4f, 3.6f, .1f, {.35f, .22f, .14f}); box(.8f, 1.7f, -6.85f, .2f, .2f, .1f, GOLD, true); }
        if (b.hq) {
            if (ez < 7) { box(0, 3.2f, 6.9f, 7, 2.4f, .1f, DARK); for (int i = 0; i < 14; i++) box(-3 + (i * 37 % 60) / 10.f, 2.3f + (i * 23 % 18) / 10.f, 6.82f, .25f, .25f, .05f, i % 4 ? MINT : RED, true); }
            box(1.5f, .6f, 4.6f, 4, 1.2f, 1, STEEL); box(1.5f, 1.25f, 4.6f, 3.6f, .1f, .8f, CYAN, true);
            for (int s : {-1, 1}) { box(s * 5.2f, .2f, 3, 1.8f, .4f, 1.8f, MINT, true); box(s * 5.2f, 1.6f, 3, 1, 2, .6f, WHITE); box(s * 5.2f, 3.1f, 3, .8f, .8f, .8f, WHITE); box(s * 5.2f, 3.15f, 2.57f, .6f, .15f, .05f, CYAN, true); }
            person({1.5f, 0, 3}, std::atan2(pos.x - 1.5f, pos.z - 3), 0, {.15f, .25f, .55f});
            box(1.5f, 3.2f, 3, .85f, .2f, .85f, GOLD);
            if (owned && stage == FREE && !mission) box(1.5f, 4.2f + std::sin(time * 4) * .2f, 3, .35f, .8f, .35f, GOLD, true);
        } else {
            Col soft = n % 2 ? Col{.75f, .25f, .3f} : Col{.2f, .5f, .6f};
            box(-5.2f, .5f, 2, 2, .7f, 4.5f, soft); box(-6.2f, 1.3f, 2, .5f, 1.4f, 4.5f, soft);            // диван
            box(-1.5f, 1.1f, 1.5f, 2.4f, .2f, 1.6f, {.5f, .33f, .2f}); for (int s : {-1, 1}) box(-1.5f + s, .5f, 1.5f, .2f, 1, .2f, DARK);   // стол
            box(-1.5f, 1.4f, 1.5f, .4f, .4f, .4f, n % 3 ? GOLD : RED);
            box(5, .45f, -2 + (n % 3), 2.6f, .6f, 4, WHITE); box(5, .85f, -3.4f + (n % 3), 2, .3f, .9f, soft);   // кровать
            box(5.8f, 1.8f, 5.8f, 2, 3.6f, .8f, {.4f, .26f, .16f}); for (int i = 0; i < 12; i++) box(5.1f + (i % 4) * .45f, .8f + (i / 4) * 1.1f, 5.38f, .3f, .7f, .1f, i % 3 ? MINT : GOLD);
            box(-5.8f, 1.5f, -5, .15f, 3, .15f, DARK); box(-5.8f, 3.2f, -5, 1, .7f, 1, GOLD, true);
            if (ez < 7) { box(-1.5f, 3, 6.95f, 3.4f, 2, .08f, {.2f, .1f, .05f}); box(-1.5f, 3, 6.88f, 3, 1.6f, .08f, skyColor, true); }
            person({1.5f, 0, 3}, std::atan2(pos.x - 1.5f, pos.z - 3), 0, npcs[n % npcs.size()].shirt);
            if (mission == 1 && n == target) box(1.5f, 4.2f + std::sin(time * 4) * .2f, 3, .35f, .8f, .35f, GOLD, true);
        }
        for (auto& s : sparks) { float q = .08f + s.t * .22f; box(s.p.x, s.p.y, s.p.z, q, q, q, s.c, true); }
    }
    void weatherDraw() {
        if (weather != 1 && weather != 2) return;
        bool rain = weather == 1;
        for (int i = 0; i < 700; i++) {
            float x = std::fmod(i * 17.31f, 60.f) - 30, z = std::fmod(i * 29.77f, 60.f) - 30;
            float y = 30 - std::fmod(time * (rain ? 34 : 4) + i * 7.13f, 30.f);
            if (!rain) { x += std::sin(time + i) * 1.2f; }
            float wx = pos.x + x, wz = pos.z + z, wy = pos.y - 6 + y; if (wy < 0) continue;
            const Building* b = inside_(wx, wz); if (b && wy < b->h) continue;
            if (rain) box(wx, wy, wz, .04f, .8f, .04f, {.55f, .7f, 1}, true); else box(wx, wy, wz, .14f, .14f, .14f, {.95f, .97f, 1}, true);
        }
    }

    void world() {
        float night = 1 - daylight();
        box(0, -.5f, 0, 200, 1, 200, weather == 2 ? Col{.8f, .84f, .9f} : Col{.22f, .45f, .32f});
        for (int i = -4; i <= 4; i++) { box(i * 18.f + 9, .02f, 0, 4, .02f, 180, {.16f, .18f, .26f}); box(0, .04f, i * 18.f + 9, 180, .02f, 4, {.16f, .18f, .26f}); }
        int id = 0;
        for (auto& b : city) {
            box(b.x, b.h / 2, b.z, b.w, b.h, b.d, b.c); box(b.x, b.h + .15f, b.z, b.w + .4f, .3f, b.d + .4f, weather == 2 ? WHITE : DARK);
            int floorN = 0;
            for (float y = 4.8f; y < b.h - 1; y += 3, floorN++) for (int side = 0; side < 4; side++) for (int k : {-1, 1}) {
                // у каждого окна своё расписание: свет то горит, то гаснет
                int hash = (id * 131 + floorN * 37 + side * 11 + (k + 1) * 5 + (int)(time / 25 + (id + floorN + side) * .37f) * 53) % 100;
                bool lit = night > .45f && hash < 55;
                Col glass = lit ? Col{1, .82f, .45f} : lerpC({.12f, .16f, .26f}, {.55f, .75f, .9f}, daylight());
                float wx = side < 2 ? k * b.w * .22f : (side == 2 ? 1 : -1) * (b.w / 2 + .03f), wz = side < 2 ? (side == 0 ? 1 : -1) * (b.d / 2 + .03f) : k * b.d * .22f;
                box(b.x + wx, y, b.z + wz, side < 2 ? b.w * .28f : .08f, 1.2f, side < 2 ? .08f : b.d * .28f, glass, lit);
            }
            V d = doorOf(b); float fz = b.z - b.d / 2;
            box(d.x, 1.4f, fz - .08f, 2, 2.8f, .15f, {.35f, .22f, .14f}); box(d.x + .6f, 1.35f, fz - .2f, .18f, .18f, .1f, GOLD, true);
            box(d.x, 3.1f, fz - .5f, 2.8f, .22f, 1.1f, b.hq ? MINT : DARK, b.hq);
            if (night > .4f) box(d.x, 2.9f, fz - .8f, .5f, .15f, .3f, GOLD, true);
            if (b.hq) {                                           // штаб: антенна и знак звезды
                box(b.x, b.h + 3, b.z, .3f, 6, .3f, STEEL); box(b.x, b.h + 6.2f, b.z, .7f, .7f, .7f, std::sin(time * 4) > 0 ? RED : DARK, true);
                box(b.x, 9, fz - .15f, 3.2f, .6f, .1f, MINT, true); box(b.x, 9, fz - .16f, .6f, 3.2f, .1f, MINT, true); box(b.x, 9, fz - .2f, 1.3f, 1.3f, .1f, GOLD, true);
                for (int s : {-1, 1}) box(b.x + s * 4.5f, 5, fz - .1f, .35f, 10, .15f, CYAN, true);
            }
            id++;
        }
        for (auto& n : npcs) person(n.p, n.yaw, n.walk, n.shirt, weather == 1);
        if (mission == 1) beam(city[target].x, city[target].h, city[target].z, GOLD);
        if (mission == 3) {
            beam(catPos.x, catPos.y + 1, catPos.z, GOLD); Col cat{.95f, .55f, .2f};
            box(catPos.x, catPos.y + .4f, catPos.z, .6f, .5f, 1, cat); box(catPos.x, catPos.y + .85f, catPos.z + .55f, .55f, .5f, .5f, cat);
            for (int s : {-1, 1}) box(catPos.x + s * .18f, catPos.y + 1.18f, catPos.z + .55f, .14f, .2f, .14f, cat);
            box(catPos.x, catPos.y + .75f + std::sin(time * 3) * .15f, catPos.z - .6f, .14f, .6f, .14f, cat);
        }
        box(0, .08f, 0, 5, .1f, 5, STEEL);       // площадка мастерской
        float glow = stage == RETURN || stage == SUITUP ? .7f + .3f * std::sin(time * 6) : .4f;
        for (int s : {-1, 1}) { box(s * 2.5f, .16f, 0, .2f, .1f, 5.2f, {MINT.r * glow, MINT.g * glow, MINT.b * glow}, true); box(0, .16f, s * 2.5f, 5.2f, .1f, .2f, {MINT.r * glow, MINT.g * glow, MINT.b * glow}, true); }
        if (stage == RETURN) for (int i = 0; i < 12; i++) box(0, 3 + i * 3.f + std::fmod(time * 3, 3.f), 0, .3f, 1.4f, .3f, MINT, true);
        if (stage == PARTS) for (int i = 0; i < 3; i++) if (!got[i]) {
            glPushMatrix(); glTranslatef(parts[i].x, 1.6f + std::sin(time * 3 + i) * .3f, parts[i].z); glRotatef(time * 90, 0, 1, 0);
            if (i == 0) { box(0, 0, 0, .8f, .8f, .8f, CYAN, true); box(0, 0, 0, 1.2f, .2f, 1.2f, STEEL); }
            if (i == 1) { box(.7f, 0, 0, 1.2f, .25f, .1f, MINT); box(-.7f, 0, 0, 1.2f, .25f, .1f, MINT); }
            if (i == 2) { box(0, 0, 0, .9f, .9f, .9f, WHITE); box(0, 0, .47f, .7f, .22f, .06f, CYAN, true); }
            glPopMatrix();
            for (int j = 0; j < 14; j++) box(parts[i].x, 4 + j * 2.5f, parts[i].z, .25f, 1.2f, .25f, GOLD, true);
        }
        if (stage == RINGS) for (int i = ring; i < 6; i++) {
            glPushMatrix(); glTranslatef(rings[i].x, rings[i].y, rings[i].z); glRotatef(time * 30, 0, 1, 0);
            for (int j = 0; j < 16; j++) { float a = j * PI / 8; box(std::cos(a) * 3.2f, std::sin(a) * 3.2f, 0, .7f, .7f, .5f, i == ring ? GOLD : STEEL, i == ring); }
            glPopMatrix();
        }
        for (auto& d : drones) {
            float s = stage == BOSS ? 3.2f : 1;
            glPushMatrix(); glTranslatef(d.p.x, d.p.y, d.p.z); glRotatef(std::atan2(pos.x - d.p.x, pos.z - d.p.z) * 180 / PI, 0, 1, 0); glScalef(s, s, s);
            Col c = d.flash > 0 ? Col{1, 1, 1} : stage == BOSS ? Col{.45f, .25f, .72f} : RED;
            box(0, 0, 0, 1.6f, .8f, 1.5f, c, d.flash > 0); box(0, 0, .77f, .55f, .3f, .05f, GOLD, true);
            for (int a : {-1, 1}) { box(a * 1.2f, .15f, 0, .8f, .15f, .25f, STEEL); glPushMatrix(); glTranslatef(a * 1.6f, .35f, 0); glRotatef(time * 900, 0, 1, 0); box(0, 0, 0, 1.4f, .05f, .14f, WHITE); glPopMatrix(); }
            glPopMatrix();
        }
        for (auto& s : shots) box(s.p.x, s.p.y, s.p.z, .45f, .45f, .45f, s.enemy ? RED : CYAN, true);
        if (ringT > 0) { float rr = (.6f - ringT) * 18 + 1; for (int j = 0; j < 36; j++) { float a = j * PI / 18; box(ringPos.x + std::cos(a) * rr, ringPos.y + .2f, ringPos.z + std::sin(a) * rr, ringT * 1.2f, ringT * .6f, ringT * 1.2f, CYAN, true); } }
        for (auto& s : sparks) { float q = .08f + s.t * .22f; box(s.p.x, s.p.y, s.p.z, q, q, q, s.c, true); }
        if (night > .5f && weather == 0) for (int i = 0; i < 150; i++) { float a = i * 2.4f, y = 25 + (i * 37 % 80); box(std::cos(a) * 130, y, std::sin(a) * 130, .5f, .5f, .5f, WHITE, true); }
        float sun = (day - .25f) * 2 * PI;                       // солнце и луна ходят по небу
        if (weather != 3) { box(pos.x + std::cos(sun) * 120, std::sin(sun) * 90, pos.z - 60, 8, 8, 8, {1, .9f, .5f}, true); box(pos.x - std::cos(sun) * 120, -std::sin(sun) * 90, pos.z - 60, 5, 5, 5, {.85f, .88f, 1}, true); }
        if (weather) for (int i = 0; i < 14; i++) { float x = std::fmod(i * 47.f + time * 2, 240.f) - 120, z = std::fmod(i * 83.f, 200.f) - 100; box(x, 75 + i % 3 * 4, z, 22, 3, 14, lerpC({.45f, .48f, .56f}, {.8f, .82f, .86f}, weather == 2)); }
        weatherDraw();
    }

    float daylight() const { return clamp01(std::sin((day - .25f) * 2 * PI) * 1.6f + .45f); }
    void updateSky() {
        float d = daylight();
        Col sky = lerpC({.05f, .08f, .18f}, {.48f, .72f, .95f}, d);
        float dusk = clamp01(1 - std::fabs(d - .4f) * 3);
        sky = lerpC(sky, {.95f, .5f, .35f}, dusk * .6f);
        if (weather) sky = lerpC(sky, lerpC({.1f, .11f, .15f}, {.62f, .66f, .72f}, d), weather == 2 ? .75f : .85f);
        Col light = lerpC({.5f, .56f, .8f}, {1.08f, 1.05f, 1}, d);
        light = lerpC(light, {1.1f, .75f, .6f}, dusk * .35f);
        if (weather == 1) light = {light.r * .75f, light.g * .78f, light.b * .85f};
        if (flash > 0) { sky = lerpC(sky, {.9f, .92f, 1}, flash); light = {1.3f, 1.3f, 1.4f}; }
        skyColor = sky; ambient() = light;
    }
    void center(int w, float y, const wchar_t* s) { drawText((w - textWidth(s)) / 2, y, s); }
    void rect(float x, float y, float w, float h, float r, float g, float b, float a) {
        glColor4f(r, g, b, a); glBegin(GL_QUADS); glVertex2f(x, y); glVertex2f(x + w, y); glVertex2f(x + w, y + h); glVertex2f(x, y + h); glEnd();
    }

    void render(int w, int h) {
        screenW = w; screenH = h; updateSky(); Col bg = inside >= 0 ? Col{.04f, .05f, .08f} : skyColor;
        glViewport(0, 0, w, h); glClearColor(bg.r, bg.g, bg.b, 1); glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        glEnable(GL_DEPTH_TEST); glDisable(GL_BLEND);
        glMatrixMode(GL_PROJECTION); glLoadIdentity();
        double n = .3, t = n * .55, a = (double)w / h;
        glFrustum(-t * a, t * a, -t, t, n, 500);
        glMatrixMode(GL_MODELVIEW); glLoadIdentity();
        float dist = camDist * zoomNow;
        float look = pos.y + (stage == TITLE ? 2.9f : 2.6f);
        float pitch = inside >= 0 ? std::max(.22f, camPitch) : camPitch;
        float cy = std::max(.5f, look + std::sin(pitch) * dist), hz = std::cos(pitch) * dist;
        float ex = pos.x - std::sin(camYaw) * hz, ez = pos.z - std::cos(camYaw) * hz;
        camEye = {ex, cy, ez};
        float sx = rnd(-1, 1) * shake * .35f, sy = rnd(-1, 1) * shake * .35f;
        glTranslatef(sx, sy, 0);
        glRotatef(std::atan2(cy - look, hz) * 180 / PI, 1, 0, 0); glRotatef(180 - camYaw * 180 / PI, 0, 1, 0); glTranslatef(-ex, -cy, -ez);
        GLfloat fog[] = {bg.r, bg.g, bg.b, 1};
        glEnable(GL_FOG); glFogi(GL_FOG_MODE, GL_LINEAR); glFogfv(GL_FOG_COLOR, fog); glFogf(GL_FOG_START, weather == 3 ? 8.f : weather ? 30.f : 60.f); glFogf(GL_FOG_END, weather == 3 ? 65.f : weather ? 140.f : 220.f);
        if (inside >= 0) { glDisable(GL_FOG); room(); } else world();
        hero();

        // Интерфейс поверх 3D
        glDisable(GL_DEPTH_TEST); glDisable(GL_FOG); glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glMatrixMode(GL_PROJECTION); glLoadIdentity(); glOrtho(0, w, h, 0, -1, 1); glMatrixMode(GL_MODELVIEW); glLoadIdentity();
        if (hurt > 0) rect(0, 0, w, h, .9f, .1f, .2f, hurt);
        if (stage == SUITUP) {
            rect(0, 0, w, h * .1f, 0, 0, 0, 1); rect(0, h * .9f, w, h * .1f, 0, 0, 0, 1);
            if (st > 4.5f && st < 5.3f) rect(0, 0, w, h, .8f, 1, 1, 1 - std::fabs(st - 4.7f) / .6f);
            glColor3f(.3f, .91f, .76f); center(w, h * .96f, st < 4.6f ? L"СБОРКА КОСТЮМА..." : L"КОСТЮМ «КОМЕТА» АКТИВИРОВАН");
        }
        if (stage == TITLE) {
            rect(0, h * .72f, w, h * .22f, 0, 0, 0, .65f);
            glColor3f(.3f, .91f, .76f); center(w, h * .78f, L"КОМЕТА-7");
            glColor3f(1, 1, 1); center(w, h * .84f, L"Глава 1: Первый костюм"); center(w, h * .90f, L"Enter: сюжет      G: свободный режим с костюмом");
        }
        auto lines = talk();
        if (line < (int)lines.size()) {
            rect(w * .08f, h * .74f, w * .84f, h * .2f, 0, 0, 0, .75f);
            glColor3f(1, .83f, .36f); drawText(w * .11f, h * .80f, lines[line].first);
            glColor3f(1, 1, 1); drawText(w * .11f, h * .86f, lines[line].second);
            glColor3f(.6f, .7f, .8f); drawText(w * .11f, h * .91f, L"Enter: дальше");
        }
        const wchar_t* goal = nullptr; std::wstring s;
        if (stage == PARTS) s = L"Найди детали костюма: " + std::to_wstring(got[0] + got[1] + got[2]) + L" из 3. Иди к золотым лучам.";
        if (stage == RETURN) s = len(pos) < 3 ? L"Нажми E, чтобы надеть костюм" : L"Вернись на площадку с зелёным лучом";
        if (stage == RINGS) s = L"Нажми F и пролети сквозь кольца: " + std::to_wstring(ring) + L" из 6";
        if (stage == FIGHT) s = L"Сбей дронов. Осталось: " + std::to_wstring(drones.size());
        if (stage == BOSS) s = L"Уничтожь матку роя!";
        if (stage == FREE) {
            s = L"Монеты: " + std::to_wstring(coins) + L"   ";
            if (mission == 1) s += L"Задание: отнеси посылку (дом под лучом, E у жильца)";
            else if (mission == 2) s += L"Задание: сбей дронов, осталось " + std::to_wstring(drones.size());
            else if (mission == 3) s += L"Задание: спаси кота на крыше (E рядом с ним)";
            else s += L"Задания дают в штабе";
        }
        if (!s.empty()) goal = s.c_str();
        if (goal) {
            rect(16, 16, textWidth(goal) + 24, 40, 0, 0, 0, .65f); glColor3f(1, 1, 1); drawText(28, 43, goal);
            const wchar_t* a = flying ? L"Пробел/C: выше и ниже   Shift: быстрее   F: приземлиться   Клик или J: огонь" : L"WASD: идти   Shift: бег   Пробел: прыжок, у стены лезть   E: дверь и разговор";
            const wchar_t* b = owned ? L"Q: вызвать костюм   N: снять   Tab: схема   F: полёт   R: сверхвзлёт   T: чинить на базе" : L"Тачпад: камера   Два пальца или Z/X: ближе и дальше   V: погода   Esc: пауза";
            rect(12, h - 66.f, std::max(textWidth(a), textWidth(b)) + 20, 56, 0, 0, 0, .45f);
            glColor3f(.9f, .94f, 1); drawText(20, h - 44.f, a); drawText(20, h - 18.f, b);
        }
        if (msgT > 0 && !msg.empty() && stage != LOSE) { float tw = textWidth(msg.c_str()); rect((w - tw) / 2 - 14, h - 122.f, tw + 28, 40, 0, 0, 0, .7f); glColor3f(1, .85f, .4f); drawText((w - tw) / 2, h - 95.f, msg.c_str()); }
        if (owned && stage != TITLE && stage != SUITUP && stage != INTRO) {      // прозрачная схема костюма
            rect(14, panelY() - 40, 190, 262, 0, .05f, .1f, ui ? .65f : .3f);
            glColor3f(.8f, .9f, 1); drawText(24, panelY() - 14, ui ? L"Нажми деталь" : L"Tab / 1-6");
            for (int i = 0; i < 6; i++) {
                float x, y, rw, rh; partRect(i, x, y, rw, rh); const Part& g = gear[i];
                if (!g.want) rect(x, y, rw, rh, .6f, .7f, .8f, .14f);
                else if (g.hp <= 0) rect(x, y, rw, rh, 1, .05f, .1f, .55f + .35f * std::sin(time * 8));
                else if (g.hp < 50) rect(x, y, rw, rh, 1, .25f, .2f, .6f);
                else if (g.hp < 80) rect(x, y, rw, rh, 1, .8f, .2f, .5f);
                else rect(x, y, rw, rh, .3f, .95f, .9f, .45f);
                bool over = ui && curX >= x && curX <= x + rw && curY >= y && curY <= y + rh;
                if (over) { rect(x, y, rw, rh, 1, 1, 1, .3f); glColor3f(1, 1, 1); std::wstring t = std::wstring(PART_NAME[i]) + L": " + std::to_wstring((int)g.hp) + L"%"; drawText(24, panelY() + 244, t.c_str()); }
                glColor3f(1, 1, 1); std::wstring num = std::to_wstring(i + 1); drawText(x + rw / 2 - 6, y + rh / 2 + 7, num.c_str());
            }
        }
        if (stage == FIGHT || stage == BOSS || (stage == FREE && !drones.empty())) {
            rect(16, 68, 304, 20, 0, 0, 0, .65f); rect(18, 70, 3.f * std::max(0, hp), 16, .3f, .91f, .76f, 1);
            if (stage == BOSS && !drones.empty()) { rect(w * .25f, 100, w * .5f, 18, 0, 0, 0, .65f); rect(w * .25f, 100, w * .5f * drones[0].hp / 60.f, 18, .91f, .27f, .43f, 1); }
            if (canShoot() && inside < 0) { rect(w / 2.f - 10, h / 2.f - 1, 20, 2, 1, 1, 1, .8f); rect(w / 2.f - 1, h / 2.f - 10, 2, 20, 1, 1, 1, .8f); }
        }
        if (stage == LOSE) { rect(0, 0, w, h, 0, 0, 0, .7f); glColor3f(1, .4f, .5f); center(w, h * .45f, L"Костюм повреждён"); glColor3f(1, 1, 1); center(w, h * .55f, L"Enter: попробовать снова"); }
        if (paused) { rect(0, 0, w, h, 0, 0, 0, .7f); glColor3f(1, 1, 1); center(w, h * .45f, L"ПАУЗА"); center(w, h * .55f, L"Esc: продолжить      Q: выйти"); }
    }
};
