#include "bullet.hpp"
#include <mutex>
#include <condition_variable>
#include <chrono>

Bullet::Bullet(GameState *game, Buttons *buttons) : game(game), buttons(buttons) {};

void Bullet::bulletInputThread()
{
    auto shootBullet = [&]
    { game->bullets.push_back({game->shipPos.x + shipWidth, game->shipPos.y + (shipHeight / 2)}); };

    while (game->running)
    {

        std::unique_lock<std::mutex> lock(game->gameMutex);
        game->shootButton_cv.wait(lock, [&]
                                  { return game->shootButtonLeft_flag || game->shootButtonRight_flag || !game->running; });
        if (!game->running)
            break;

        if (game->shootButtonLeft_flag)
        {
            game->shootButtonLeft_flag = false;
            shootBullet();
        }
        else if (game->shootButtonRight_flag)
        {
            game->shootButtonRight_flag = false;
            shootBullet();
        }
    }
}

void Bullet::bulletUpdateThread()
{
    while (game->running)
    {
        // Running at fixed speed (bullet movement)
        std::this_thread::sleep_for(std::chrono::milliseconds(25));
        {
            std::lock_guard<std::mutex> lock(game->gameMutex);

            for (auto &b : game->bullets)
            {
                b.x += 1;
            }

            // Delete bullet when out of screen
            for (auto b = game->bullets.begin(); b != game->bullets.end();)
            {
                if (b->x >= displayWidth)
                {
                    b = game->bullets.erase(b); // get next valid iterator (original b invalidated by erase)
                }
                else
                {
                    ++b; // normal increment if no erase
                }
            }
            game->updated = true; 
        } // låsen slippes her
        game->cv.notify_one(); 
    }
}
