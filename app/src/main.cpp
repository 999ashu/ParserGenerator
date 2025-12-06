#include "Translator.h"
#include <iostream>
#include <fstream>
#include <string>
#include <algorithm>

std::string parseValue(const std::string &line)
{
    size_t eqPos = line.find('=');
    if (eqPos == std::string::npos)
    {
        return "";
    }
    std::string val = line.substr(eqPos + 1);
    val.erase(0, val.find_first_not_of(" \t\r\n"));
    val.erase(val.find_last_not_of(" \t\r\n") + 1);
    if (val.size() >= 2 && val.front() == '"' && val.back() == '"')
    {
        val = val.substr(1, val.size() - 2);
    }
    return val;
}

int main()
{
    std::ifstream configFile("grammar.in");
    if (!configFile.is_open())
    {
        std::cerr << "Error: grammar.in not found." << std::endl;
        return 1;
    }

    std::string line;
    std::string grammarFile;
    std::string outputDir;
    bool showValue = true;

    while (std::getline(configFile, line))
    {
        if (line.find("grammar_file") != std::string::npos)
        {
            grammarFile = parseValue(line);
        }
        else if (line.find("output_dir") != std::string::npos)
        {
            outputDir = parseValue(line);
        }
        else if (line.find("show_value") != std::string::npos)
        {
            std::string val = parseValue(line);
            if (val == "false")
                showValue = false;
        }
    }

    if (grammarFile.empty() || outputDir.empty())
    {
        std::cerr << "Error: Invalid grammar.in format." << std::endl;
        return 1;
    }

    Translator translator;
    if (translator.translate(grammarFile, outputDir, showValue))
    {
        std::cout << "Translation successful." << std::endl;
        return 0;
    }
    else
    {
        std::cerr << "Translation failed: " << translator.getError() << std::endl;
        return 1;
    }
}
