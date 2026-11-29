#include "heist.h"

int main()
{
    try
    {
        GameEngine::getInstance().run();
    }
    catch (GameException &err)
    {
        cout << err.what() << '\n';
    }
    GameEngine::release();
    return 0;
}
