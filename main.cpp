#include "printf.h"
#include <iostream>
#include <string>
#include <vector>

int main() {
    // Test basic functionality
    sjtu::printf("Hello %s!\n", "World");
    sjtu::printf("Number: %d\n", 42);
    sjtu::printf("Unsigned: %u\n", 100u);
    sjtu::printf("Escape: %%\n");
    
    // Test with default format
    sjtu::printf("Default int: %_\n", 123);
    sjtu::printf("Default unsigned: %_\n", 456u);
    sjtu::printf("Default string: %_\n", "test");
    
    // Test with vector
    std::vector<int> vec = {1, 2, 3};
    sjtu::printf("Vector: %_\n", vec);
    
    return 0;
}
