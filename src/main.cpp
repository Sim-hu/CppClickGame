#include <raylib.h>
#include <raymath.h>
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>
#include <cstdio>
#include <cstdlib>
#include <ctime>

// --- データ構造 ---

struct Upgrade {
    const char* name;
    const char* description;
    double baseCost;
    double costMultiplier;
    double clickBonus;    // クリックあたりの追加収入
    double autoPerSecond; // 毎秒の自動収入
    int count;
    Color color;

    // 現在のコストを計算
    double currentCost() const {
        return baseCost * std::pow(costMultiplier, count);
    }
};

struct FloatingText {
    Vector2 pos;
    float alpha;
    float lifetime;
    double amount;
};

struct Particle {
    Vector2 pos;
    Vector2 vel;
    float alpha;
    float lifetime;
    float size;
    Color color;
};

struct GameState {
    double money = 0.0;
    double clickPower = 1.0;
    double autoIncome = 0.0;
    double totalClicks = 0;
    double totalEarned = 0.0;

    std::vector<Upgrade> upgrades;
    std::vector<FloatingText> floatingTexts;
    std::vector<Particle> particles;

    // クリックボタンのパルスアニメーション
    float buttonScale = 1.0f;
    float buttonPulse = 0.0f; // パルス残り時間
};

// --- 定数 ---
static const int SCREEN_W = 900;
static const int SCREEN_H = 600;
static const int HEADER_H = 80;
static const int FOOTER_H = 30;
static const int SHOP_W = 300;
static const int GAME_W = SCREEN_W - SHOP_W;

static const Color BG_COLOR = {30, 30, 46, 255};
static const Color PANEL_COLOR = {25, 25, 40, 255};
static const Color GOLD_COLOR = {255, 215, 0, 255};
static const Color GOLD_DARK = {200, 170, 0, 255};
static const Color TEXT_COLOR = {220, 220, 240, 255};
static const Color TEXT_DIM = {140, 140, 170, 255};
static const Color HEADER_BG = {20, 20, 35, 255};

// --- ユーティリティ ---

// 金額を読みやすくフォーマット
static std::string formatMoney(double val) {
    if (val >= 1e12) {
        char buf[64];
        std::snprintf(buf, sizeof(buf), "%.2fT", val / 1e12);
        return buf;
    }
    if (val >= 1e9) {
        char buf[64];
        std::snprintf(buf, sizeof(buf), "%.2fB", val / 1e9);
        return buf;
    }
    if (val >= 1e6) {
        char buf[64];
        std::snprintf(buf, sizeof(buf), "%.2fM", val / 1e6);
        return buf;
    }
    if (val >= 1e4) {
        char buf[64];
        std::snprintf(buf, sizeof(buf), "%.1fK", val / 1e3);
        return buf;
    }
    char buf[64];
    std::snprintf(buf, sizeof(buf), "%.0f", val);
    return buf;
}

// --- 初期化 ---

static void initUpgrades(GameState& gs) {
    gs.upgrades = {
        {"Better Mouse",  "+1/click",     15.0,  1.15, 1.0,  0.0,  0, {100, 200, 255, 255}},
        {"Gold Finger",   "+5/click",    100.0,  1.20, 5.0,  0.0,  0, {255, 200, 50,  255}},
        {"Auto Clicker",  "+1/sec auto",  50.0,  1.18, 0.0,  1.0,  0, {100, 255, 100, 255}},
        {"Money Machine", "+10/sec auto",500.0,  1.25, 0.0, 10.0,  0, {255, 100, 200, 255}},
    };
}

// パーティクルを生成
static void spawnParticles(GameState& gs, Vector2 center, int count) {
    for (int i = 0; i < count; i++) {
        float angle = (float)(std::rand() % 360) * DEG2RAD;
        float speed = 100.0f + (float)(std::rand() % 200);
        Particle p;
        p.pos = center;
        p.vel = {std::cos(angle) * speed, std::sin(angle) * speed - 80.0f};
        p.alpha = 1.0f;
        p.lifetime = 0.6f + (float)(std::rand() % 40) / 100.0f;
        p.size = 3.0f + (float)(std::rand() % 4);
        // 金色のバリエーション
        p.color = {
            (unsigned char)(200 + std::rand() % 55),
            (unsigned char)(170 + std::rand() % 60),
            (unsigned char)(std::rand() % 50),
            255
        };
        gs.particles.push_back(p);
    }
}

// フローティングテキストを生成
static void spawnFloatingText(GameState& gs, Vector2 pos, double amount) {
    FloatingText ft;
    ft.pos = pos;
    ft.alpha = 1.0f;
    ft.lifetime = 1.0f;
    ft.amount = amount;
    // 少しランダムにずらす
    ft.pos.x += (float)(std::rand() % 40 - 20);
    ft.pos.y -= 20.0f;
    gs.floatingTexts.push_back(ft);
}

// --- 更新 ---

static void update(GameState& gs, float dt) {
    // 自動収入
    if (gs.autoIncome > 0.0) {
        double earned = gs.autoIncome * dt;
        gs.money += earned;
        gs.totalEarned += earned;
    }

    // ボタンパルスアニメーション
    if (gs.buttonPulse > 0.0f) {
        gs.buttonPulse -= dt;
        if (gs.buttonPulse < 0.0f) gs.buttonPulse = 0.0f;
        // scale: 1.0 → 1.2 → 1.0
        float t = gs.buttonPulse / 0.15f; // 0.15秒でアニメーション
        gs.buttonScale = 1.0f + 0.2f * std::sin(t * PI);
    } else {
        gs.buttonScale = 1.0f;
    }

    // フローティングテキスト更新
    for (auto& ft : gs.floatingTexts) {
        ft.pos.y -= 60.0f * dt; // 上昇
        ft.lifetime -= dt;
        ft.alpha = ft.lifetime; // フェードアウト
    }
    // 期限切れを削除
    gs.floatingTexts.erase(
        std::remove_if(gs.floatingTexts.begin(), gs.floatingTexts.end(),
            [](const FloatingText& ft) { return ft.lifetime <= 0.0f; }),
        gs.floatingTexts.end()
    );

    // パーティクル更新
    for (auto& p : gs.particles) {
        p.vel.y += 300.0f * dt; // 重力
        p.pos.x += p.vel.x * dt;
        p.pos.y += p.vel.y * dt;
        p.lifetime -= dt;
        p.alpha = p.lifetime / 1.0f;
        if (p.alpha < 0.0f) p.alpha = 0.0f;
    }
    gs.particles.erase(
        std::remove_if(gs.particles.begin(), gs.particles.end(),
            [](const Particle& p) { return p.lifetime <= 0.0f; }),
        gs.particles.end()
    );
}

// --- 描画 ---

static void drawHeader(const GameState& gs) {
    DrawRectangle(0, 0, SCREEN_W, HEADER_H, HEADER_BG);

    // 所持金
    std::string moneyStr = "$" + formatMoney(gs.money);
    int fontSize = 36;
    int textW = MeasureText(moneyStr.c_str(), fontSize);
    DrawText(moneyStr.c_str(), (SCREEN_W - textW) / 2, 8, fontSize, GOLD_COLOR);

    // クリックパワー & 秒収入
    char infoLine[128];
    std::snprintf(infoLine, sizeof(infoLine), "Click: +%s  |  Auto: +%s/sec",
        formatMoney(gs.clickPower).c_str(),
        formatMoney(gs.autoIncome).c_str());
    int infoW = MeasureText(infoLine, 18);
    DrawText(infoLine, (SCREEN_W - infoW) / 2, 50, 18, TEXT_DIM);
}

static void drawClickButton(const GameState& gs, Vector2 center, float radius) {
    float r = radius * gs.buttonScale;

    // 影
    DrawCircleV({center.x + 3, center.y + 3}, r, {0, 0, 0, 60});

    // 外枠グラデーション風
    DrawCircleV(center, r + 4, GOLD_DARK);
    DrawCircleV(center, r, GOLD_COLOR);

    // 内側のハイライト
    DrawCircleV({center.x - r * 0.15f, center.y - r * 0.15f}, r * 0.7f,
        {255, 235, 100, 80});

    // テキスト
    const char* clickLabel = "CLICK!";
    int labelSize = 30;
    int labelW = MeasureText(clickLabel, labelSize);
    DrawText(clickLabel, (int)(center.x - labelW / 2), (int)(center.y - labelSize / 2),
        labelSize, {80, 50, 0, 255});
}

static void drawShop(GameState& gs) {
    int shopX = GAME_W;
    // ショップ背景
    DrawRectangle(shopX, HEADER_H, SHOP_W, SCREEN_H - HEADER_H - FOOTER_H, PANEL_COLOR);
    DrawLineEx({(float)shopX, (float)HEADER_H}, {(float)shopX, (float)(SCREEN_H - FOOTER_H)}, 2, {60, 60, 80, 255});

    // タイトル
    const char* shopTitle = "UPGRADES";
    int titleW = MeasureText(shopTitle, 22);
    DrawText(shopTitle, shopX + (SHOP_W - titleW) / 2, HEADER_H + 10, 22, TEXT_COLOR);

    int itemY = HEADER_H + 45;
    int itemH = 115;
    int padding = 10;

    for (size_t i = 0; i < gs.upgrades.size(); i++) {
        auto& upg = gs.upgrades[i];
        double cost = upg.currentCost();
        bool canBuy = gs.money >= cost;

        Rectangle rect = {
            (float)(shopX + padding),
            (float)itemY,
            (float)(SHOP_W - padding * 2),
            (float)(itemH - 5)
        };

        // 背景色 (購入可否で変化)
        Color bgColor = canBuy ? Color{40, 50, 40, 255} : Color{40, 35, 50, 255};

        // マウスホバー判定
        Vector2 mouse = GetMousePosition();
        bool hovered = CheckCollisionPointRec(mouse, rect);
        if (hovered && canBuy) {
            bgColor = {50, 65, 50, 255};
        }

        DrawRectangleRec(rect, bgColor);
        DrawRectangleLinesEx(rect, 1, canBuy ? upg.color : Color{60, 60, 80, 255});

        // アップグレード名
        DrawText(upg.name, (int)rect.x + 8, (int)rect.y + 6, 18, upg.color);

        // 説明
        DrawText(upg.description, (int)rect.x + 8, (int)rect.y + 28, 14, TEXT_DIM);

        // コスト
        char costStr[64];
        std::snprintf(costStr, sizeof(costStr), "Cost: $%s", formatMoney(cost).c_str());
        DrawText(costStr, (int)rect.x + 8, (int)rect.y + 50, 16,
            canBuy ? GOLD_COLOR : Color{120, 80, 80, 255});

        // 所持数
        char countStr[32];
        std::snprintf(countStr, sizeof(countStr), "Owned: %d", upg.count);
        DrawText(countStr, (int)rect.x + 8, (int)rect.y + 72, 14, TEXT_DIM);

        // 効果表示
        if (upg.clickBonus > 0) {
            char effectStr[64];
            std::snprintf(effectStr, sizeof(effectStr), "Total: +%.0f/click", upg.clickBonus * upg.count);
            DrawText(effectStr, (int)rect.x + 8, (int)rect.y + 90, 12, {180, 180, 200, 200});
        } else if (upg.autoPerSecond > 0) {
            char effectStr[64];
            std::snprintf(effectStr, sizeof(effectStr), "Total: +%.0f/sec", upg.autoPerSecond * upg.count);
            DrawText(effectStr, (int)rect.x + 8, (int)rect.y + 90, 12, {180, 180, 200, 200});
        }

        // クリック判定
        if (hovered && canBuy && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            gs.money -= cost;
            upg.count++;
            gs.clickPower += upg.clickBonus;
            gs.autoIncome += upg.autoPerSecond;
        }

        itemY += itemH;
    }
}

static void drawFooter(const GameState& gs) {
    int footerY = SCREEN_H - FOOTER_H;
    DrawRectangle(0, footerY, SCREEN_W, FOOTER_H, HEADER_BG);

    char stats[128];
    std::snprintf(stats, sizeof(stats), "Total Clicks: %s  |  Total Earned: $%s",
        formatMoney(gs.totalClicks).c_str(),
        formatMoney(gs.totalEarned).c_str());
    int statsW = MeasureText(stats, 14);
    DrawText(stats, (SCREEN_W - statsW) / 2, footerY + 8, 14, TEXT_DIM);
}

static void drawEffects(const GameState& gs) {
    // パーティクル
    for (const auto& p : gs.particles) {
        Color c = p.color;
        c.a = (unsigned char)(p.alpha * 255);
        DrawCircleV(p.pos, p.size, c);
    }

    // フローティングテキスト
    for (const auto& ft : gs.floatingTexts) {
        char buf[32];
        std::snprintf(buf, sizeof(buf), "+%s", formatMoney(ft.amount).c_str());
        int fontSize = 24;
        int textW = MeasureText(buf, fontSize);
        Color c = GOLD_COLOR;
        c.a = (unsigned char)(ft.alpha * 255);
        DrawText(buf, (int)(ft.pos.x - textW / 2), (int)ft.pos.y, fontSize, c);
    }
}

// --- メイン ---

int main() {
    std::srand((unsigned int)std::time(nullptr));

    SetConfigFlags(FLAG_MSAA_4X_HINT);
    InitWindow(SCREEN_W, SCREEN_H, "CppClickGame - Click to Earn!");
    SetTargetFPS(60);

    GameState gs;
    initUpgrades(gs);

    // クリックボタンの位置とサイズ
    Vector2 buttonCenter = {GAME_W / 2.0f, HEADER_H + (SCREEN_H - HEADER_H - FOOTER_H) / 2.0f};
    float buttonRadius = 100.0f;

    while (!WindowShouldClose()) {
        float dt = GetFrameTime();

        // --- 入力処理 ---
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            Vector2 mouse = GetMousePosition();
            float dist = Vector2Distance(mouse, buttonCenter);
            if (dist <= buttonRadius * gs.buttonScale) {
                // クリック成功
                gs.money += gs.clickPower;
                gs.totalClicks += 1;
                gs.totalEarned += gs.clickPower;
                gs.buttonPulse = 0.15f;

                // エフェクト生成
                spawnFloatingText(gs, buttonCenter, gs.clickPower);
                int particleCount = 8 + std::rand() % 5; // 8-12個
                spawnParticles(gs, mouse, particleCount);
            }
        }

        update(gs, dt);

        // --- 描画 ---
        BeginDrawing();
        ClearBackground(BG_COLOR);

        drawHeader(gs);
        drawClickButton(gs, buttonCenter, buttonRadius);
        drawEffects(gs);
        drawShop(gs);
        drawFooter(gs);

        EndDrawing();
    }

    CloseWindow();
    return 0;
}
