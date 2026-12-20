#include <iostream>
#include <string>

#include "cli.h"
#include "gui.h"
#include "param_utils.h"


int main(int argc, char** argv)
{
    while (true)
    {
        std::cout << "Choose interface:\n"
                  << "  1) CLI\n"
                  << "  2) GUI\n"
                  << "Select [1-2]: ";
        std::cout.flush();

        std::string line;
        if (!std::getline(std::cin, line))
        {
            return 0;
        }

        const std::string choice = param_utils::trim(line);
        if (choice == "1")
        {
            return run_cli();
        }

        if (choice == "2")
        {
            return run_gui(argc, argv);
        }

        std::cout << "Enter 1 or 2.\n";
    }
}
