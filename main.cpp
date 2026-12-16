#include "TradingApp.h"
#include "InputHelper.h"
#include <iostream>

int main()
{
    try
    {
        TradingApp app;
        app.run();
    }
    catch (const InputStreamClosed&)
    {
        std::cout << "\nInput closed. Goodbye." << std::endl;
    }
    catch (const std::exception& e)
    {
        std::cerr << "Fatal error: " << e.what() << std::endl;
        return 1;
    }
    return 0;
}
