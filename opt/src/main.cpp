#include <iostream>

#include "params.h"
#include "runner.h"


int main()
{
    const auto params = get_params();
    if (!params)
    {
        return 0;
    }

    return run_optimization(*params) ? 0 : 1;
}
