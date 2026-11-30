#include "App.h"
#include <cstdio>
#include <exception>

int main()
{
    try
    {
        lc::App app;
        return app.Run();
    }
    catch(const std::exception& error)
    {
        std::fprintf(stderr, "LC: %s\n", error.what());
        return 1;
    }
}
