#include "Utils.h"

namespace utils
{

    std::string escapeRegex(const std::string &s)
    {
        static const std::set<char> special = {'.', '*', '+', '?', '^', '$', '{', '}', '(', ')', '|', '[', ']', '\\'};
        std::string res;
        for (char c : s)
        {
            if (special.count(c))
                res += '\\';
            res += c;
        }
        return res;
    }

    std::string escapeString(const std::string &s)
    {
        std::string res;
        for (char c : s)
        {
            if (c == '"')
                res += "\\\"";
            else if (c == '\\')
                res += "\\\\";
            else
                res += c;
        }
        return res;
    }

} // namespace utils
