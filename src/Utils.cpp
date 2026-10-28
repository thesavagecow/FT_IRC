#include "Utils.hpp"
#include <cctype>
#include <sstream>

// split = découpe str à chaque sep (par ex : par ',') et garde les éléments vides.
// une str vide = liste vide.
std::vector<std::string> split(const std::string &str, char sep) {
    std::vector<std::string> str_split;
    size_t start = 0;

    if (str.empty())
        return str_split; // chaine vide alors liste vide
    size_t pos = str.find(sep, start);
    while (pos != std::string::npos) // std::string::npos = retour de find quand il ne trouve plus de separateur
    {
        std::string sub = str.substr(start, pos - start);
        str_split.push_back(sub);
        start = pos + 1;
        pos = str.find(sep, start);
    }
    str_split.push_back(str.substr(start));
    return str_split;
}

// Transforme en minuscule ASCII (A-Z -> a-z)
std::string ircToLower(const std::string &str) {
    std::string result = str;
    for (size_t i = 0; i < result.size(); i++)
        result[i] = std::tolower(static_cast<unsigned char>(result[i]));
    return result;
}

// remplace le std::to_string n'existe pas en c++98
std::string toString(long n) {
    std::ostringstream o;
    o << n;
    std::string str = o.str();
    return str;
}

// transforme la string en int, et renvoie true si str est entièrement un int valide (spaces autour ok)
bool toInt(const std::string &str, int &out) {
    std::istringstream i(str);
    int value;
    i >> value;
    if (i.fail())
        return false;
    char c; // pour vérifier qu'il ne reste rien après le nb (ex : 12abc)
    i >> c;
    if (!i.fail())
        return false;
    out = value;
    return true;
}