#include "header/MainWindow.h"
#include <iostream>

int main(int argc, char* argv[]) {
    try {
        MainWindow window;
        
        if (!window.initialize()) {
            std::cerr << "Failed to initialize application" << std::endl;
            return 1;
        }

        window.run();
        
        return 0;
    }
    catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }
    catch (...) {
        std::cerr << "Unknown error occurred" << std::endl;
        return 1;
    }
}