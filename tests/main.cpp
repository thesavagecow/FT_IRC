#include "Utils.hpp"
#include <iostream>
#include <sstream>

void printVector(const std::vector<std::string> &v) {
    if (v.empty())
    {
        std::cout << "Empty line\n";
        return ;
    }
    std::cout << v.size() << " [" << "\"";
    for (size_t i = 0; i < v.size() - 1; i++)
        std::cout << v[i] << "\" , \"";
    std::cout << v[v.size() - 1 ] << "\"]\n";
}

void printToLower(const std::string &str) {
    if (str.empty())
        std::cout << "Empty line\n";
    else
        std::cout << str << "\n";
}

void printToString(long n) {
    std::cout << n << " -> " << "\"" << toString(n) << "\"\n";
}

void printToInt(const std::string &str, int &out) {
    std::cout << str << " -> " << "\"";
    if (toInt(str, out))
    {
        std::cout << out << "\"\n";
        return;
    }
    std::cout << "Error.\"\n";
    return;
       
}

int main(void) {
    printVector(split("", ','));
    printVector(split("#a", ','));
    printVector(split("#a,,#b", ','));
    printVector(split("#a,", ','));
    printVector(split(",#a", ','));
    printVector(split(",", ','));

    printToLower(ircToLower(" "));

    printToString(0);
    printToString(42);
    printToString(-7);
    printToString(2147483647);

    int n = 0;
    printToInt("123", n);
    printToInt("", n = 0);
    return 0;
}
