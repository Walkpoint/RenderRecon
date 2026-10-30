#include <exception>
#include <iostream>

#include "preview/application.h"

int main(int, char **argv)
{
    try
    {
        return Preview::run(argv[0]);
    }
    catch (const std::exception &error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
