#include "Engine.h"
#include <cstdlib>
#include <exception>
#include <iostream>
#include <stdexcept>


int main(void) {
    try{
        Engine engine = Engine();
        engine.Init();
    } catch(const std::exception& e){
        std::cerr << "Critical error: " << e.what() << std::endl;
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}
