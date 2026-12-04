// g++ -std=c++20 pointers_101.cpp -o pointer_inspector
#include <iostream>
#include <iomanip>
#include <typeinfo>
#include <type_traits>
#include <limits>

/*
>create a function template & verify if its null

>use c++ reflection tools, sizeof(T) gives us exact byte size,
typeid(T).name() gives us the compilers type name 
& dereferencing (*ptr) gives you the stored value
Print the address by casting ptr to const void*

>inspect raw memory bytes, cast to unisgned char* to read underlying bytes
use reinterpret_cast<const unsigned char*>(ptr) 
to treat the variable's memory location as a sequence of raw bytes
Loop from 0 to sizeof(T) & format each byte in two-digit, zero-padded 
hexadecimal using <iomanip> (std::hex, std::setw(2), std::setfill('0'))

>add conditional binary output, use if constexpr and type traits
Because bitwise operations only work on integers, 
use if constexpr (std::is_integral_v<T>) to safely isolate binary printing 
Cast the value to an unsigned equivalent and use right-shifts (>>) 
with bitwise AND (& 1) to print out every individual bit.
*/

/*
templates in c++ let you use different data types 
without writing seperate functions, for example:

int add_integers(int a, int b){return a + b};

float add_floats(float a, float b){return a + b};

int main(){
    std::cout << add_integers(5, 3);
    std::cout << add_floats(4.3, 2.7);
}

we can just do:

template <typename T>
T add(T a, T b){
    return a + b;
}

int main(){
    std::cout << add(7, 3);
    std::cout << add(2.3, 3.5);
}


*/


// verify ptr
template <typename T>
bool check_null(T* ptr){
    return ptr == nullptr;
}

// print type info
template <typename T>
void print_info(T* ptr){
    std::cout << "type: " << typeid(T).name() << "\n";
    std::cout << "size: " << sizeof(T) << " bytes" << "\n";
    std::cout << "address: " << static_cast<const void*>(ptr) << "\n";
    /* ptr: pointer variable
       static cast: converts it to another type
       const void*: ptr to an object of an 
            unspecified type that cannot be modified through that ptr
        
        why cant we just std::cout << &ptr; ?
        we do this because c++ treats char* like a c-style string
        so we ensure that c++ knows to treat it like an addr
    */
    std::cout << "value: " << *ptr << std::endl;
}

template <typename T>
void print_memory(T* ptr){
    
    const unsigned char* bytes = 
        reinterpret_cast<const unsigned char*>(ptr);
    /*
    const unsigned char* bytes: declares a ptr named bytes
    unsigned char: a small integer type that can hold a byte
    * = ptr
    const: cannot modify

    reinterpret_cast: reinterpret ptr as a different ptr type

    const unsigned char*>(ptr):
        convert "ptr" into a pointer to a constant unsigned characters
    
    for example, if ptr originally points to a constant integer
    
    int number = 1000;

    const unsigned char* bytes =
        reinterpret_cast<const unsigned char*>(&number);

    now "bytes" points to the first byte of the integers memory representation
    you could access individual bytes

    std::cout << (int)bytes[0];
    std::cout << (int)bytes[1];
    */
    std::cout << "memory (hex): ";

    for (size_t i = 0; i < sizeof(T); i++) {
        std::cout 
        << std::hex 
        << std::setw(2) 
        << std::setfill('0')
        << static_cast<unsigned int>(bytes[i]) << " ";
    }

    std::cout << std::dec << std::endl;
}

/* 
print binary, integral types only:
an integral type is any whole number value
*/
template <typename T>
void print_binary(T* ptr){
    if constexpr( std::is_same_v<T, bool>){
        std::cout << "binary: " << *ptr << std::endl;
    }
    
    else if constexpr (std::is_integral_v<T>) {
        using U = std::make_unsigned_t<T>;

        U value = static_cast<U>(*ptr);

        std::cout << "binary: ";

        for (int i = std::numeric_limits<U>::digits - 1; i >= 0; i--) {
            std::cout << ((value >> i) & U{1});
        }

        std::cout << std::endl;
    }
    else {std::cout << "Not an integral type" << std::endl;}
}

template <typename T>
void inspect_ptr(T* ptr){

    if (check_null(ptr)) {
        std::cout << "Pointer is NULL!" << std::endl;
        return;
    }

    std::cout << "\n--- ptr info ---\n";

    print_info(ptr);
    print_memory(ptr);
    print_binary(ptr);
}

int main() {
    int number = 42;
    double decimal = 3.14;
    char letter = 'A';

    int* int_ptr = &number;
    double* double_ptr = &decimal;
    char* char_ptr = &letter;

    inspect_ptr(int_ptr);
    inspect_ptr(double_ptr);
    inspect_ptr(char_ptr);

    inspect_ptr<int>(nullptr);

    return 0;
}