
#include <iostream>
#include <vector>
#include <algorithm>
#include <cstdint>
#include <limits>
#include <stdexcept>

// n! / (n-r)!
uint64_t permutation_count(int n, int r) {
    if (n < 0 || r < 0 || r > n) {
        throw std::invalid_argument("Invalid n or r");
    }

    uint64_t ans = 1;

    for (int i = 0; i < r; i++) {
        uint64_t factor = n - i;

        if (ans > std::numeric_limits<uint64_t>::max() / factor) {
            throw std::overflow_error("Permutation count too large");
        }

        ans *= factor;
    }

    return ans;
}

std::vector<int> populate_vector_n(int n) {
    std::vector<int> nums;

    for (int i = 1; i <= n; i++) {
        nums.push_back(i);
    }

    return nums;
}

void print_vector(const std::vector<int>& vec) {
    for (int num : vec) {
        std::cout << num << " ";
    }
}

// Generate all permutations of length r
void simple_permutation_print(
    const std::vector<int>& nums,
    std::vector<int>& current,
    std::vector<bool>& used,
    int r
) {
    if (current.size() == static_cast<size_t>(r)) {
        print_vector(current);
        std::cout << "\n";
        return;
    }

    for (int i = 0; i < nums.size(); i++) {
        if (!used[i]) {
            used[i] = true;
            current.push_back(nums[i]);

            simple_permutation_print(nums, current, used, r);

            current.pop_back();
            used[i] = false;
        }
    }
}

// Print all permutations when explicitly called
void print_all_permutations(const std::vector<int>& nums, int r) {
    std::vector<int> current;
    std::vector<bool> used(nums.size(), false);

    simple_permutation_print(nums, current, used, r);
}

// Find the kth permutation
std::vector<int> kth_permutation(
    const std::vector<int>& nums,
    int r,
    uint64_t k
) {
    uint64_t total = permutation_count(nums.size(), r);

    if (k < 1 || k > total) {
        throw std::out_of_range("Invalid permutation position");
    }

    std::vector<int> available = nums;
    std::vector<int> result;

    uint64_t rank = k - 1;

    while (result.size() < static_cast<size_t>(r)) {
        int remaining = r - result.size();

        uint64_t block_size =
            permutation_count(available.size() - 1, remaining - 1);

        size_t index = rank / block_size;

        rank %= block_size;

        result.push_back(available[index]);

        available.erase(available.begin() + index);
    }

    return result;
}

int main() {
    // Define values directly in the code
    int n = 19;
    int r = 3;
    uint64_t k = 12;

    try {
        std::vector<int> numbers_under = populate_vector_n(n);

        uint64_t total = permutation_count(n, r);

        std::cout 
        << "\nThere are "
        << total
        << " ways to arrange "
        << r << " elements from "
        << "1-" << numbers_under.back();
        std::cout << "\n\n";

        std::vector<int> result = kth_permutation(numbers_under, r, k);

        std::cout << "Permutation #" << k << ": ";
        print_vector(result);
        std::cout << "\n";

        // print_all_permutations(numbers_under, r);

    }
    catch (const std::exception& e) {
        std::cout << "Error: " << e.what() << "\n";
        return 1;
    }

    return 0;
}
