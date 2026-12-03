#include <iostream>
#include <vector>
#include <algorithm>

int factorial(int n) {
    int ans = 1;
    for (int i = 2; i <= n; i++){
        ans *= i;
    }
    return ans;
}

std::vector<int> populate_vector_n(int n){
    std::vector<int> nums;
    for (int i = 1; i <= n; i++) {
        nums.push_back(i);
    }
    return nums;
}

void print_vector(const std::vector<int>& vec){
    for (int num : vec) {
        std::cout << num << " ";
    }
}

void print_permutations(std::vector<int> nums){
    do {
        print_vector(nums);
        std::cout << "\n";
    } while (std::next_permutation(nums.begin(), nums.end()));
}

int main(){
    int n = 4;
    std::vector<int> numbers_under = populate_vector_n(n);

    std::cout << "There are " 
    << factorial(n) 
    << " ways to arrange the digits: ";
    print_vector(numbers_under);
    std::cout << "\n\n";

    print_permutations(numbers_under);

    return 0;
}