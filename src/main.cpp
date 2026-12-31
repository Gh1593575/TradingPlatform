#include "app/InputHelper.h"
#include "app/TradingApp.h"
#include <filesystem>
#include <iostream>

// entry point
int main()
{
    try
    {
        // create user data folder
        std::filesystem::create_directories("data/users");
        TradingApp app;
        app.run();
    }
    catch (const InputStreamClosed&)
    {
        // exit cleanly on EOF
        std::cout << "\nInput closed. Goodbye." << std::endl;
    }
    catch (const std::exception& e)
    {
        // print unexpected error
        std::cerr << "Fatal error: " << e.what() << std::endl;
        return 1;
    }
    return 0;
}
