#ifndef UTILS_HPP
# define UTILS_HPP

# include <string>
# include <vector>

std::vector<std::string> split(const std::string &str, char sep);
std::string              ircToLower(const std::string &str);
std::string              toString(long n);
bool                     toInt(const std::string &str, int &out);

#endif
