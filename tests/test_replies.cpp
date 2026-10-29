#include "Replies.hpp"
#include <iostream>

int main(void) {
    std::string nick = "bob";
    std::string mask = "bob!bob@localhost";
    std::cout << "[` + " << RPL_WELCOME(nick, mask) << " + `]";
    return 0;
}