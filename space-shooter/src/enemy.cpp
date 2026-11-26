#include "enemy.hpp"
#include <mutex>
#include <chrono>
#include <iostream>

Enemy::Enemy(GameState *game) : game(game) {};

void Enemy::enemyThread()
{
    while (game->running)
    {
        // Fixed speed
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
        {
            // Scope must be locked since gameControllerThread
            // may erase enemies and invalidate iterator
            std::lock_guard<std::mutex> lock(game->gameMutex);

            // Spawn enemies at rightmost column, random row
            if (rand() % 100 == 0)
            {
                game->enemies.push_back({displayWidth, rand() % (displayHeight - enemyHeight + 1)});
            }

            // Move enemies left
            for (auto &e : game->enemies)
            {
                e.x -= 1;
            }

            // Delete enemy when out of screen
            for (auto e = game->enemies.begin(); e != game->enemies.end();)
            {
                if (e->x < -enemyWidth)
                {
                    e = game->enemies.erase(e);
                }
                else
                {
                    ++e;
                }
            }
            game->updated = true; 
        } // låsen slippes her
        game->cv.notify_one(); 
    }
}
