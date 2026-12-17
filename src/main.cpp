#include "app/TradingApp.h"
#include "app/InputHelper.h"
#include <filesystem>
#include <iostream>

int main()
{
    try
    {
        std::filesystem::create_directories("data/users");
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
