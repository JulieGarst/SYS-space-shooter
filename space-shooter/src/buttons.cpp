#include "buttons.hpp"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <thread>
#include <iostream>

#define BTN_UP 12
#define BTN_DOWN 16
#define BTN_RIGHT 6
#define BTN_LEFT 5
#define BTN_SHOOT_RIGHT 22
#define BTN_SHOOT_LEFT 27

/* Buttons Layout
 *                     0
 * 5  4              3   2
 *                     1
 */

/* GPIOs
 *                     12
 * 27  22            5    6
 *                     16
 */

/* Buttons are ACTIVE LOW */

Buttons::Buttons(GameState *game) : game(game)
{
    // 1) Open gpio device
    chip_fd = open("/dev/gpiochip0", O_RDONLY); // åben gpiochip0 som read only
    if (chip_fd < 0)
    {
        perror("open");
        exit(EXIT_FAILURE);
    }

    // 2) Request inputs (IOCTL)
    // giver kernen adgang til præcis de ben og sætter dem som input.
    memset(&req_in, 0, sizeof(req_in)); // Sætter alle bytes i memory til 0
    req_in.lineoffsets[0] = BTN_UP;     // Ben 6 skal stå på plads 0
    req_in.lineoffsets[1] = BTN_DOWN;
    req_in.lineoffsets[2] = BTN_RIGHT;
    req_in.lineoffsets[3] = BTN_LEFT;
    req_in.lineoffsets[4] = BTN_SHOOT_RIGHT;
    req_in.lineoffsets[5] = BTN_SHOOT_LEFT;
    req_in.lines = 6;
    req_in.flags = GPIOHANDLE_REQUEST_INPUT;
    strcpy(req_in.consumer_label, "buttons");

    if (ioctl(chip_fd, GPIO_GET_LINEHANDLE_IOCTL, &req_in) < 0)
    {
        perror("ioctl");
        close(chip_fd);
        exit(EXIT_FAILURE);
    }

    // flagene har ingen startværdi i GameState, så de sættes her
    game->shootButtonLeft_flag = false;
    game->shootButtonRight_flag = false;

    readGPIOs();
}

Buttons::~Buttons()
{
    // lukker filedescriptors
    close(req_in.fd);
    close(chip_fd);
}

Vec2 Buttons::readMoveButtons()
{

    // 0 = trykket (aktiv lav)
    if (data_in.values[0] == 0)
        return {0, -1}; // README: “To move the ship up, you must decrement the y-position.”
    if (data_in.values[1] == 0)
        return {0, 1}; // ned
    if (data_in.values[3] == 0)
        return {-1, 0}; // venstre
    if (data_in.values[2] == 0)
        return {1, 0}; // højre

    return {0, 0}; // ingen trykket
}

class EdgeDetector
{
private:
    int lastValue = 1;

public:
    EdgeDetector(int initialValue) : lastValue(initialValue) {};
    bool valueChanged(int value)
    {
        bool falling = (value != lastValue && value == 0);
        lastValue = value;
        return falling;
    }
};

void Buttons::buttonsThread()
{
    int lastShootLeft = 1;  // 1 = ikke trykket
    int lastShootRight = 1; // 1 = ikke trykket

    while (game->running) // imens spillet køre sp læser vi gpio's hver 25 ms
    {
        std::this_thread::sleep_for(std::chrono::milliseconds(25));
        readGPIOs();

        int shootLeft = data_in.values[5];  // skud venstre, 0 = trykket
        int shootRight = data_in.values[4]; // skud højre, 0 = trykket

        if (shootLeft != lastShootLeft) // har knappen ændret sig?
        {
            if (shootLeft == 0) // ja, og den er nu trykket
            {
                std::lock_guard<std::mutex> lock(game->gameMutex);
                game->shootButtonLeft_flag = true;
                game->shootButton_cv.notify_one();
            }
            lastShootLeft = shootLeft;
        }

        if (shootRight != lastShootRight) // har knappen ændret sig?
        {
            if (shootRight == 0) // ja, og den er nu trykket
            {
                std::lock_guard<std::mutex> lock(game->gameMutex);
                game->shootButtonRight_flag = true;
                game->shootButton_cv.notify_one();
            }
            lastShootRight = shootRight;
        }
    }
}

void Buttons::readGPIOs()
{
    std::lock_guard<std::mutex> lock(game->gameMutex);
    ioctl(req_in.fd, GPIOHANDLE_GET_LINE_VALUES_IOCTL, &data_in);
}
