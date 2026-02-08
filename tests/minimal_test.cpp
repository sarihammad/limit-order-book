#include "../include/matching_engine.h"
#include <iostream>

using namespace lob;

int main() {
    std::cout << "Creating engine..." << std::endl;
    
    try {
        MatchingEngine engine;
        std::cout << "Engine created!" << std::endl;
        
        std::cout << "Submitting order..." << std::endl;
        OrderId id = engine.submit_order(1, Side::BUY, 10000, 100);
        std::cout << "Order submitted: " << id << std::endl;
        
    } catch (const std::exception& e) {
        std::cerr << "Exception: " << e.what() << std::endl;
        return 1;
    }
    
    std::cout << "Success!" << std::endl;
    return 0;
}

