#pragma once

#include <string>
#include <vector>
#include <memory>

struct LexerTokenDef
{
    std::string name;
    std::string pattern;
    bool skip = false;
    int priority = 0;
};

struct RuleAlternative;

struct RuleElement
{
    std::string symbol;
    bool isTerminal;
    std::string alias;
    std::string quantifier;

    bool isSubRule = false;
    std::shared_ptr<std::vector<RuleAlternative>> subAlternatives;
};

struct RuleAlternative
{
    std::vector<RuleElement> elements;
    std::string action;
};

struct ParserRuleDef
{
    std::string name;
    std::string returnType;
    std::string returnName;
    std::vector<RuleAlternative> alternatives;
};

struct GrammarDef
{
    std::string name;
    std::string header;
    std::vector<LexerTokenDef> tokens;
    std::vector<ParserRuleDef> rules;
    std::string startRule;
};

struct Token
{
    std::string type;
    std::string value;
    size_t line;
    size_t column;
};
