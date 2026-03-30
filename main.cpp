#define SDL_MAIN_USE_CALLBACKS 1
#include <iostream>
#include <algorithm>
#include <cmath>
#include <vector>
#include <deque>
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

void MyRenderLine(SDL_Renderer* renderer, SDL_FPoint start, SDL_FPoint end) {
    SDL_RenderLine(renderer, start.x, start.y, end.x, end.y);
}
float dist_point(SDL_FPoint& p1, SDL_FPoint& p2) {
    return SDL_sqrtf(SDL_powf(p2.x - p1.x, 2) + SDL_powf(p2.y - p1.y, 2));
}
// Функция для поиска ближайшей точки на отрезке к центру круга
SDL_FPoint get_closest_point_on_segment(SDL_FPoint p1, SDL_FPoint p2, SDL_FPoint c) {
    float vx = p2.x - p1.x;
    float vy = p2.y - p1.y;
    float wx = c.x - p1.x;
    float wy = c.y - p1.y;

    float c1 = wx * vx + wy * vy;
    if (c1 <= 0.0f) return p1;

    float c2 = vx * vx + vy * vy;
    if (c2 <= c1) return p2;

    float b = c1 / c2;
    return {p1.x + b * vx, p1.y + b * vy};
}

struct Circle {
    public:
        float x, y, radius;

        Circle(float x, float y, float r) : x(x), y(y), radius(r) {}

        void draw(SDL_Renderer* renderer) {
            const int segments = 314;
            const float step = 2.0f * 3.1415926535 / segments;

            SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);

            for(int i = 0; i <= segments; i++) {
                float angle1 = i * step;
                float angle2 = (i + 1) * step;

                float x1 = x + radius * SDL_cosf(angle1);
                float y1 = y + radius * SDL_sinf(angle1);
                float x2 = x + radius * SDL_cosf(angle2);
                float y2 = y + radius * SDL_sinf(angle2);

                SDL_RenderLine(renderer, x1, y1, x2, y2);
            }
        }
};

struct MovingPoint{
    SDL_FPoint pos;
    float dx, dy;
};
// Структура для хранения "снимка"
struct LineSnapshot {
    SDL_FPoint p1;
    SDL_FPoint p2;
};

static SDL_Window* window; //окно
static SDL_Renderer* renderer; //рендер
static SDL_FPoint static_point = {420, 320};
std::vector<MovingPoint> line_1 = {
    {{30, 70}, 3, 2},
    {{70, 30}, 2, 3},
};
std::vector<MovingPoint> line_2 = {
    {{static_point.x - 30, static_point.y + 70}, 3, 2},
    {{static_point.x + 70, static_point.y - 30}, 1, 4},
};
std::deque<LineSnapshot> history_1;
std::deque<LineSnapshot> history_2;
const int MAX_HISTORY = 70;
//точка входа
SDL_AppResult SDL_AppInit(void** appstate, int argc, char* argv[]) { 
    // инициализация с проверкой на ошибку
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        return SDL_APP_FAILURE;
    }
    
    // создание окна и рендера
    if (!SDL_CreateWindowAndRenderer("SDL3 Circle & Lines", 840, 640, 0, &window, &renderer)) {
        return SDL_APP_FAILURE;
    }
    // Включаем режим смешивания цветов для прозрачности
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);

    return SDL_APP_CONTINUE;
}
//выход
void SDL_AppQuit(void *appstate, SDL_AppResult result) { }
//обработка событий
SDL_AppResult SDL_AppEvent(void *appstate, SDL_Event* event) {
    switch(event->type) {
        //закрытие на крестик в окне
        case SDL_EVENT_QUIT: 
            return SDL_APP_SUCCESS;
            break;
        default:
            break;
    }
    return SDL_APP_CONTINUE;
}
//основаная логика
SDL_AppResult SDL_AppIterate(void* appstate) {
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);

    Circle mainCircle(static_point.x, static_point.y , 200.0f);
    mainCircle.draw(renderer);

    // 1. ОБРАБОТКА ВНЕШНЕЙ ЛИНИИ (line_1)
    // Шаг 1: Двигаем точки и проверяем границы экрана
    for(auto& p : line_1) {
        p.pos.x += p.dx;
        p.pos.y += p.dy;

        if (p.pos.x < 0) { p.pos.x = 0; p.dx = -p.dx; }
        else if (p.pos.x > 840) { p.pos.x = 840; p.dx = -p.dx; }

        if (p.pos.y < 0) { p.pos.y = 0; p.dy = -p.dy; }
        else if (p.pos.y > 640) { p.pos.y = 640; p.dy = -p.dy; }
    }

    // Шаг 2: Проверяем, пересекает ли ОТРЕЗОК круг
    SDL_FPoint closest_pt = get_closest_point_on_segment(line_1[0].pos, line_1[1].pos, static_point);
    float dist_to_center = dist_point(closest_pt, static_point);

    if (dist_to_center < mainCircle.radius) {
        // Отрезок коснулся или пересек круг
        float nx = closest_pt.x - static_point.x;
        float ny = closest_pt.y - static_point.y;
        
        // Защита от деления на 0
        if (dist_to_center == 0.0f) { nx = 1.0f; ny = 0.0f; dist_to_center = 1.0f; }
        
        nx /= dist_to_center;
        ny /= dist_to_center;

        // Выталкиваем всю линию наружу, чтобы она скользила по границе и не пересекала круг
        float overlap = mainCircle.radius - dist_to_center;
        line_1[0].pos.x += nx * overlap;
        line_1[0].pos.y += ny * overlap;
        line_1[1].pos.x += nx * overlap;
        line_1[1].pos.y += ny * overlap;

        // "Наклоняем" точки (меняем векторы скорости), если они летят к центру
        for(auto& p : line_1) {
            float dot = p.dx * nx + p.dy * ny;
            if (dot < 0) {
                p.dx -= 2.0f * dot * nx;
                p.dy -= 2.0f * dot * ny;
            }
        }
    }

    // Сохранение и отрисовка тени для ВНЕШНЕЙ линии
    history_1.push_back({line_1[0].pos, line_1[1].pos});
    if (history_1.size() > MAX_HISTORY) history_1.pop_front();

    for (size_t i = 0; i < history_1.size(); ++i) {
        Uint8 alpha = static_cast<Uint8>((255.0f * i) / history_1.size());
        SDL_SetRenderDrawColor(renderer, 50, 150, 255, alpha); // Голубая тень
        MyRenderLine(renderer, history_1[i].p1, history_1[i].p2);
    }

    // Отрисовка самой внешней линии (ярче)
    SDL_SetRenderDrawColor(renderer, 50, 150, 255, 255);
    MyRenderLine(renderer, line_1[0].pos, line_1[1].pos);
    // 2. ОБРАБОТКА ВНУТРЕННЕЙ ЛИНИИ (line_2)
    SDL_SetRenderDrawColor(renderer, 50, 150, 255, 255);
    MyRenderLine(renderer, line_1[0].pos, line_1[1].pos);

    for(auto& p : line_2) {
        p.pos.x += p.dx;
        p.pos.y += p.dy;
        if(dist_point(p.pos, static_point) >= mainCircle.radius) {
            // Вектор нормали (от центра к точке)
            float nx = p.pos.x - static_point.x;
            float ny = p.pos.y - static_point.y;
            
            // Нормализуем
            float len = SDL_sqrtf(nx * nx + ny * ny);
            nx /= len;
            ny /= len;
            
            // Скалярное произведение
            float dot = p.dx * nx + p.dy * ny;
            
            // Если точка летит наружу из круга (dot > 0), отражаем её
            if (dot > 0) {
                p.dx = p.dx - 2.0f * dot * nx;
                p.dy = p.dy - 2.0f * dot * ny;
            }
        }
    }

    // 1. Сохраняем текущее положение в историю
    history_2.push_back({line_2[0].pos, line_2[1].pos});
    // Если история превысила лимит, удаляем самый старый кадр
    if (history_2.size() > MAX_HISTORY) {
        history_2.pop_front();
    }

    // 2. Отрисовываем тень (историю кадров)
    for (size_t i = 0; i < history_2.size(); ++i) {
        // Рассчитываем альфа-канал: чем старше кадр (i ближе к 0), тем он прозрачнее
        Uint8 alpha = static_cast<Uint8>((255.0f * i) / history_2.size());
        
        // Устанавливаем цвет (такой же зелёный, но с постепенно исчезающей прозрачностью)
        SDL_SetRenderDrawColor(renderer, 30, 200, 30, alpha);
        MyRenderLine(renderer, history_2[i].p1, history_2[i].p2);
        MyRenderLine(renderer, history_2[i].p1, static_point);
        MyRenderLine(renderer, history_2[i].p2, static_point);
    }
    SDL_SetRenderDrawColor(renderer, 30, 200, 30, 255);

    MyRenderLine(renderer, line_2[0].pos, line_2[1].pos);
    for(int i = 0; i < line_2.size(); i++) {
        MyRenderLine(renderer, line_2[i].pos, static_point);
    }

    SDL_RenderPresent(renderer);
    SDL_Delay(16);

    return SDL_APP_CONTINUE;
}