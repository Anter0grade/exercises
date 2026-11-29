
#include <iostream>
#include <string>

std::string rot47(std::string text) {
    for (char &c : text) {
        if (c >= '!' && c <= '~') {
            c = '!' + (c - '!' + 47) % 94;
        }
    }
    /*
    we use ! because it's the first printable ascii
    c - '!' converts characters into a zero based position (0-93)
    + 47 shifts it forward
    % 94 wraps it to 94
    + '!' converts the position back into ascii
    
    */

    return text;
}

int main() {
    std::string text;

    std::cout << "Enter text: ";
    getline(cin, text);

    std::string encoded = rot47(text);

    std::cout << "rot47: " << encoded << endl;
    std::cout << "decoded: " << rot47(encoded) << endl;

    // did you guys know that printing std::cout << '!' + 1; prints 34 ?
    return 0;
}
