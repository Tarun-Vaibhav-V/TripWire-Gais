#include <vector>
#include <iostream>
#include <cpp-sort/sorters/improved_gais_sorter.h>

int main() {
    std::vector<double> v = {5.0, 2.0, 8.0, 1.0, 9.0};
    std::cout << "Before: ";
    for (auto x : v) std::cout << x << " ";
    std::cout << std::endl;
    
    cppsort::improved_gais_sort(v);
    
    std::cout << "After: ";
    for (auto x : v) std::cout << x << " ";
    std::cout << std::endl;
    return 0;
}
