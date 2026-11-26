#include "game_controller.hpp"
#include <mutex>
#include <chrono>
#include <iostream>

GameController::GameController(GameState *game) : game(game) {};

void GameController::gameControllerThread()
{
    while (game->running)
    {
        std::unique_lock<std::mutex> lock(game->gameMutex);

        // Vent til bullet- eller enemy-tråden signalerer, at noget har flyttet sig
        game->cv.wait(lock, [&]
                      { return game->updated || !game->running; });
        if (!game->running)
            break;
        game->updated = false;

        // Collision detection
        for (auto b = game->bullets.begin(); b != game->bullets.end();)
        {
            bool hit = false;
            for (auto e = game->enemies.begin(); e != game->enemies.end();)
            {
                if ((b->x + bulletWidth > e->x) && (b->x < e->x + enemyWidth) && (b->y >= e->y) && (b->y < e->y + enemyHeight))
                {
                    e = game->enemies.erase(e);
                    game->score++;
                    hit = true;
                }
                else
                {
                    ++e;
                }
            }
            if (hit)
            {
                b = game->bullets.erase(b);
            }
            else
            {
                ++b;
            }
        }

        // Game over condition
        for (auto &e : game->enemies)
        {
            if (e.x <= 0)
            {
                game->running = false;
                game->shootButton_cv.notify_all(); // vækker bulletInputThread
                break;                             // ingen grund til at tjekke flere fjender
            }
        }
    }
}
