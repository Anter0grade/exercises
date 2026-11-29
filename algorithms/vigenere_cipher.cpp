#include <iostream>
#include <string>

/*
encryption formula: E(x) = (x + k) % 26
decryption formula: D(y) = (y - k) % 26

x = original letters position (A=0, b=1...Z=25)
y = encrypted letters position
k = keyword letters position

example:
message = "hello"
keyword = "key"

first, we get it to match lengths
message = h e l l o
keyword = k e y k e

conv to numbers:
message = 7  4 11 11 14
keyword = 10 4 24 10  4

add them & apply mod 26:

(7 + 10) % 26     = 17 =  r
(4 + 4) % 26      = 8  =  i
(11 + 24) % 26    = 9  =  j
(11 + 10) % 26    = 21 =  v
(14 + 4) % 26     = 18 =  s
*/

std::string encrypt(std::string text, std::string key) {
    std::string result = "";
    int key_index = 0;

    for (int i = 0; i < text.length(); i++) {

        char c = text[i];

        if (c >= 'A' && c <= 'Z') {

            int x = c - 'A';
            int k = key[key_index % key.length()] - 'A';

            int encrypted = (x + k) % 26;

            result += char(encrypted + 'A');

            key_index++;
        }
        else if (c >= 'a' && c <= 'z') {

            int x = c - 'a';
            int k = key[key_index % key.length()] - 'A';

            int encrypted = (x + k) % 26;

            result += char(encrypted + 'a');

            key_index++;
        }
        else {
            result += c;
        }
    }

    return result;
}


std::string decrypt(std::string text, std::string key) {
    std::string result = "";
    int key_index = 0;

    for (int i = 0; i < text.length(); i++) {

        char c = text[i];

        if (c >= 'A' && c <= 'Z') {

            int y = c - 'A';
            int k = key[key_index % key.length()] - 'A';

            int decrypted = (y - k + 26) % 26;

            result += char(decrypted + 'A');

            key_index++;
        }
        else if (c >= 'a' && c <= 'z') {

            int y = c - 'a';
            int k = key[key_index % key.length()] - 'A';

            int decrypted = (y - k + 26) % 26;

            result += char(decrypted + 'a');

            key_index++;
        }
        else {
            result += c;
        }
    }

    return result;
}

int main() {

    std::string message, key;

    std::cout << "message: ";
    getline(std::cin, message);

    std::cout << "Enter your keyword: ";
    std::cin >> key;

    // Convert keyword to uppercase
    for (int i = 0; i < key.length(); i++) {
        if (key[i] >= 'a' && key[i] <= 'z') {
            key[i] = key[i] - 'a' + 'A';
        }
        else if (key[i] < 'A' || key[i] > 'Z') {
            std::cout << "Keyword must contain letters only.";
            return 1;
        }
    }

    std::string encrypted = encrypt(message, key);

    std::cout << "\nEncrypted message: " << encrypted << endl;

    std::string decrypted = decrypt(encrypted, key);

    std::cout << "Decrypted message: " << decrypted << endl;

    return 0;
}
