#include "Engine.h"
#include <cstdlib>
#include <exception>
#include <iostream>
#include <stdexcept>


int main(void) {
    try{
        Engine engine = Engine();
        engine.Init();
        ResourceManager* resManager = engine.GetResourceManager();


        while(engine.isRunning()){
            engine.BeginFrame();




            engine.EndFrame();
        }

    } catch(const std::exception& e){
        std::cerr << "Critical error: " << e.what() << std::endl;
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}
