#include <iostream>
#include <ncurses.h>
#include <unistd.h>
#include <cstdlib>
#include <ctime>
#include <vector>
#include <algorithm> // Для использования remove_if

using namespace std;

bool gameOver;
const int width = 20;
const int height = 20;
int x, y, fruitX, fruitY, bonusFruitX, bonusFruitY, score;
int tailX[100], tailY[100];
int nTail;
enum eDirection { STOP = 0, LEFT, RIGHT, UP, DOWN };
eDirection dir;

bool bonusFruitActive;
time_t bonusFruitSpawnTime;

// Цветовые пары
#define COLOR_SNAKE 1
#define COLOR_FRUIT 2
#define COLOR_BONUS_FRUIT 3
#define COLOR_WALL 4
#define COLOR_BORDER 5

// Стена
struct Wall {
    int startX, startY; // Начальная позиция стены
    int length;         // Длина стены
    bool isHorizontal;  // Горизонтальная или вертикальная
    bool active;        // Активна ли стена
    time_t spawnTime;   // Время появления стены
};
vector<Wall> walls; // Вектор для хранения стен

// Функция для проверки, перекрывается ли позиция стеной
bool isPositionCovered(int posX, int posY) {
    for (const auto& wall : walls) {
        if (wall.active) {
            if (wall.isHorizontal) {
                if (posY == wall.startY && posX >= wall.startX && posX < wall.startX + wall.length) {
                    return true;
                }
            } else {
                if (posX == wall.startX && posY >= wall.startY && posY < wall.startY + wall.length) {
                    return true;
                }
            }
        }
    }
    return false;
}

// Функция для генерации нового фрукта F
void generateFruit() {
    do {
        fruitX = rand() % width;
        fruitY = rand() % height;
    } while (isPositionCovered(fruitX, fruitY)); // Повторяем, пока не найдем свободное место
}

void Setup() {
    initscr(); // Инициализация ncurses
    clear();   // Очистка экрана
    noecho();  // Отключение отображения вводимых символов
    cbreak();  // Отключение буферизации ввода
    curs_set(0); // Скрытие курсора
    start_color(); // Включение поддержки цветов

    // Инициализация цветовых пар
    init_pair(COLOR_SNAKE, COLOR_GREEN, COLOR_BLACK);      // Змейка
    init_pair(COLOR_FRUIT, COLOR_RED, COLOR_BLACK);        // Фрукт F
    init_pair(COLOR_BONUS_FRUIT, COLOR_YELLOW, COLOR_BLACK); // Бонусный фрукт
    init_pair(COLOR_WALL, COLOR_BLUE, COLOR_BLACK);        // Стены
    init_pair(COLOR_BORDER, COLOR_WHITE, COLOR_BLACK);     // Границы

    gameOver = false;
    dir = STOP;
    x = width / 2;
    y = height / 2;
    generateFruit(); // Генерация фрукта F
    bonusFruitActive = false;
    score = 0;
    nTail = 0;

    // Инициализация стен
    walls.clear();
}

void Draw() {
    clear(); // Очистка экрана

    // Рисуем границы
    attron(COLOR_PAIR(COLOR_BORDER));
    for (int i = 0; i < width + 2; i++) {
        mvprintw(0, i, "#");
        mvprintw(height + 1, i, "#");
    }
    for (int i = 0; i < height; i++) {
        mvprintw(i + 1, 0, "#");
        mvprintw(i + 1, width + 1, "#");
    }
    attroff(COLOR_PAIR(COLOR_BORDER));

    // Рисуем змейку
    attron(COLOR_PAIR(COLOR_SNAKE));
    mvprintw(y + 1, x + 1, "O");
    for (int i = 0; i < nTail; i++) {
        mvprintw(tailY[i] + 1, tailX[i] + 1, "o");
    }
    attroff(COLOR_PAIR(COLOR_SNAKE));

    // Рисуем фрукт F
    attron(COLOR_PAIR(COLOR_FRUIT));
    mvprintw(fruitY + 1, fruitX + 1, "F");
    attroff(COLOR_PAIR(COLOR_FRUIT));

    // Рисуем бонусный фрукт
    if (bonusFruitActive) {
        attron(COLOR_PAIR(COLOR_BONUS_FRUIT));
        mvprintw(bonusFruitY + 1, bonusFruitX + 1, "B");
        attroff(COLOR_PAIR(COLOR_BONUS_FRUIT));
    }

    // Рисуем стены
    attron(COLOR_PAIR(COLOR_WALL));
    for (const auto& wall : walls) {
        if (wall.active) {
            if (wall.isHorizontal) {
                for (int i = 0; i < wall.length; i++) {
                    mvprintw(wall.startY + 1, wall.startX + i + 1, "#");
                }
            } else {
                for (int i = 0; i < wall.length; i++) {
                    mvprintw(wall.startY + i + 1, wall.startX + 1, "#");
                }
            }
        }
    }
    attroff(COLOR_PAIR(COLOR_WALL));

    // Отображение счета
    mvprintw(height + 2, 0, "Score: %d", score);

    // Отображение таймера бонусного фрукта
    if (bonusFruitActive) {
        int timeLeft = 5 - (time(nullptr) - bonusFruitSpawnTime);
        mvprintw(height + 3, 0, "Bonus Fruit Time: %d", timeLeft);
    } else {
        mvprintw(height + 3, 0, "Bonus Fruit Time: 0");
    }

    // Отображение таймеров стен
    for (size_t i = 0; i < walls.size(); i++) {
        if (walls[i].active) {
            int wallTimeLeft = 10 - (time(nullptr) - walls[i].spawnTime);
            mvprintw(height + 4 + i, 0, "Wall %zu Time: %d", i + 1, wallTimeLeft);
        } else {
            mvprintw(height + 4 + i, 0, "Wall %zu Time: 0", i + 1);
        }
    }

    refresh(); // Обновление экрана
}

void Input() {
    keypad(stdscr, TRUE); // Включение обработки специальных клавиш
    timeout(100); // Ожидание ввода в течение 100 мс

    int ch = getch();
    switch (ch) {
    case 'a':
        dir = LEFT;
        break;
    case 'd':
        dir = RIGHT;
        break;
    case 'w':
        dir = UP;
        break;
    case 's':
        dir = DOWN;
        break;
    case 'x':
        gameOver = true;
        break;
    }
}

void Logic() {
    int prevX = tailX[0];
    int prevY = tailY[0];
    int prev2X, prev2Y;
    tailX[0] = x;
    tailY[0] = y;
    for (int i = 1; i < nTail; i++) {
        prev2X = tailX[i];
        prev2Y = tailY[i];
        tailX[i] = prevX;
        tailY[i] = prevY;
        prevX = prev2X;
        prevY = prev2Y;
    }
    switch (dir) {
    case LEFT:
        x--;
        break;
    case RIGHT:
        x++;
        break;
    case UP:
        y--;
        break;
    case DOWN:
        y++;
        break;
    default:
        break;
    }

    // Проверка столкновения с границами
    if (x < 0 || x >= width || y < 0 || y >= height) {
        gameOver = true;
    }

    // Проверка столкновения с хвостом
    for (int i = 0; i < nTail; i++) {
        if (tailX[i] == x && tailY[i] == y) {
            gameOver = true;
        }
    }

    // Проверка столкновения со стенами
    for (const auto& wall : walls) {
        if (wall.active) {
            if (wall.isHorizontal) {
                if (y == wall.startY && x >= wall.startX && x < wall.startX + wall.length) {
                    gameOver = true;
                }
            } else {
                if (x == wall.startX && y >= wall.startY && y < wall.startY + wall.length) {
                    gameOver = true;
                }
            }
        }
    }

    // Съедание фрукта
    if (x == fruitX && y == fruitY) {
        score += 10;
        generateFruit(); // Генерация нового фрукта F
        nTail++;
    }

    // Съедание бонусного фрукта
    if (bonusFruitActive && x == bonusFruitX && y == bonusFruitY) {
        score += 50; // Бонусные очки
        bonusFruitActive = false;
    }

    // Проверка времени существования бонусного фрукта
    if (bonusFruitActive && time(nullptr) - bonusFruitSpawnTime > 5) { // 5 секунд
        bonusFruitActive = false;
    }

    // Случайное появление бонусного фрукта (5% шанс)
    if (!bonusFruitActive && rand() % 20 == 0) { // 5% шанс появления каждый цикл
        bonusFruitX = rand() % width;
        bonusFruitY = rand() % height;
        // Убедимся, что бонусный фрукт не появляется на обычном фрукте
        if (!(bonusFruitX == fruitX && bonusFruitY == fruitY)) {
            bonusFruitActive = true;
            bonusFruitSpawnTime = time(nullptr);
        }
    }

    // Логика стен
    if (walls.size() < 3 && rand() % 20 == 0) { // 5% шанс появления новой стены каждый цикл
        Wall newWall;
        newWall.isHorizontal = rand() % 2 == 0; // Случайная ориентация
        newWall.length = 3 + rand() % 5; // Длина от 3 до 7
        if (newWall.isHorizontal) {
            newWall.startX = rand() % (width - newWall.length + 1);
            newWall.startY = rand() % height;
        } else {
            newWall.startX = rand() % width;
            newWall.startY = rand() % (height - newWall.length + 1);
        }
        // Проверка, чтобы стена не перекрывала фрукты и хвост змейки
        bool overlaps = false;
        for (int i = 0; i < newWall.length; i++) {
            int checkX = newWall.isHorizontal ? newWall.startX + i : newWall.startX;
            int checkY = newWall.isHorizontal ? newWall.startY : newWall.startY + i;
            // Проверка на фрукты
            if ((checkX == fruitX && checkY == fruitY) ||
                (checkX == bonusFruitX && checkY == bonusFruitY && bonusFruitActive)) {
                overlaps = true;
                break;
            }
            // Проверка на хвост змейки
            for (int k = 0; k < nTail; k++) {
                if (checkX == tailX[k] && checkY == tailY[k]) {
                    overlaps = true;
                    break;
                }
            }
        }
        if (!overlaps) {
            newWall.active = true;
            newWall.spawnTime = time(nullptr);
            walls.push_back(newWall);
        }
    }

    // Проверка времени существования стен
    for (auto& wall : walls) {
        if (wall.active && time(nullptr) - wall.spawnTime > 10) { // 10 секунд
            wall.active = false;
        }
    }

    // Удаление неактивных стен
    walls.erase(remove_if(walls.begin(), walls.end(), [](const Wall& wall) {
        return !wall.active;
    }), walls.end());

    // Перегенерация фрукта F, если он перекрыт стеной
    if (isPositionCovered(fruitX, fruitY)) {
        generateFruit();
    }
}

int main() {
    srand(time(nullptr)); // Инициализация генератора случайных чисел
    Setup();
    while (!gameOver) {
        Draw();
        Input();
        Logic();
        usleep(100000); // Замедление игры (100 мс)
    }
    endwin(); // Завершение работы с ncurses
    return 0;
}
