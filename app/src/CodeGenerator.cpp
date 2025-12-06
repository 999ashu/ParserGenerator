#include "Translator.h"
#include "Utils.h"
#include <sstream>
#include <iostream>
#include <vector>
#include <string>
#include <regex>

CodeGenerator::CodeGenerator(const GrammarDef &grammar, const LL1TableBuilder &tableBuilder)
    : grammar_(grammar), tableBuilder_(tableBuilder) {}

std::string CodeGenerator::generateLexerCode() const
{
    std::stringstream ss;
    ss << R"(#include <string>
#include <regex>
#include <vector>
#include <stdexcept>

)";

    ss << generateTokenEnum();

    ss << R"(struct Token {
    TokenType type;
    std::string text;
};

class Lexer {
public:
    Lexer(const std::string& input) : input_(input), pos_(0) {}

    Token nextToken() {
        skipWhitespace();
        if (pos_ >= input_.length()) return {TokenType::EOF_TOKEN, ""};

        for (const auto& rule : rules_) {
            std::smatch match;
            if (std::regex_search(input_.cbegin() + pos_, input_.cend(), match, rule.regex, std::regex_constants::match_continuous)) {
                std::string text = match.str();
                pos_ += text.length();
                return {rule.type, text};
            }
        }
        throw std::runtime_error("Unexpected character at " + std::to_string(pos_));
    }

private:
    std::string input_;
    size_t pos_;
    struct LexerRule {
        TokenType type;
        std::regex regex;
    };
    std::vector<LexerRule> rules_ = {
)";

    for (const auto &token : grammar_.tokens)
    {
        if (!token.skip)
        {
            ss << "        {TokenType::" << token.name << ", std::regex(\"" << utils::escapeString(token.pattern) << "\")},\n";
        }
    }
    ss << "    };\n\n";

    ss << R"(    void skipWhitespace() {
        while (pos_ < input_.length()) {
            bool skipped = false;
)";

    for (const auto &token : grammar_.tokens)
    {
        if (token.skip)
        {
            ss << "            {\n";
            ss << "                std::smatch match;\n";
            ss << "                if (std::regex_search(input_.cbegin() + pos_, input_.cend(), match, std::regex(\"" << utils::escapeString(token.pattern) << "\"), std::regex_constants::match_continuous)) {\n";
            ss << "                    pos_ += match.length();\n";
            ss << "                    skipped = true;\n";
            ss << "                }\n";
            ss << "            }\n";
        }
    }
    ss << R"(            if (!skipped) break;
        }
    }
};
)";

    return ss.str();
}

std::string CodeGenerator::generateTokenEnum() const
{
    std::stringstream ss;
    ss << "enum class TokenType {\n";
    for (const auto &token : grammar_.tokens)
    {
        if (!token.skip)
        {
            ss << "    " << token.name << ",\n";
        }
    }
    ss << "    EOF_TOKEN\n";
    ss << "};\n\n";
    return ss.str();
}

std::string CodeGenerator::generateParserCode() const
{
    std::stringstream ss;
    ss << R"(#include "Lexer.h"
#include <vector>
#include <string>
#include <iostream>
#include <stdexcept>
#include <memory>

)";

    ss << grammar_.header << "\n\n";

    ss << R"(class Parser {
public:
    Parser(Lexer& lexer) : lexer_(lexer) {
        currentToken_ = lexer_.nextToken();
    }

)";

    for (const auto &rule : grammar_.rules)
    {
        std::string retType = (rule.returnType.empty() || rule.returnType == "void") ? "void" : rule.returnType;
        ss << "    " << retType << " " << rule.name << "() {\n";

        if (retType != "void" && !rule.returnName.empty())
        {
            ss << "        " << retType << " " << rule.returnName << ";\n";
        }

        std::map<std::string, std::string> labelTypes;
        std::map<std::string, bool> labelIsVector;

        std::function<void(const std::vector<RuleElement> &, bool)> collectLabels =
            [&](const std::vector<RuleElement> &elements, bool inLoop)
        {
            for (const auto &elem : elements)
            {
                bool loop = inLoop || (elem.quantifier == "*" || elem.quantifier == "+");

                if (elem.isSubRule)
                {
                    for (const auto &alt : *elem.subAlternatives)
                    {
                        collectLabels(alt.elements, loop);
                    }
                }
                else
                {
                    if (!elem.alias.empty())
                    {
                        labelIsVector[elem.alias] = loop;
                        if (elem.isTerminal)
                        {
                            labelTypes[elem.alias] = "Token";
                        }
                        else
                        {
                            std::string type = "void";
                            for (const auto &r : grammar_.rules)
                            {
                                if (r.name == elem.symbol)
                                {
                                    type = (r.returnType.empty() || r.returnType == "void") ? "void" : r.returnType;
                                    break;
                                }
                            }
                            labelTypes[elem.alias] = type;
                        }
                    }
                }
            }
        };

        for (const auto &alt : rule.alternatives)
        {
            collectLabels(alt.elements, false);
        }

        for (const auto &[name, type] : labelTypes)
        {
            if (labelIsVector[name])
            {
                ss << "        std::vector<" << type << "> " << name << ";\n";
            }
            else
            {
                ss << "        " << type << " " << name << ";\n";
            }
        }

        if (rule.alternatives.size() > 1)
        {
            ss << "        if (false) {}\n";
            for (size_t i = 0; i < rule.alternatives.size(); ++i)
            {
                const auto &alt = rule.alternatives[i];
                std::set<std::string> first = tableBuilder_.computeFirstOfSequence(alt.elements);

                ss << "        else if (";
                bool check = true;
                for (const auto &f : first)
                {
                    if (f == "EPSILON")
                        continue;
                    if (!check)
                        ss << " || ";
                    std::string tokenName = (f == "EOF") ? "EOF_TOKEN" : f;
                    ss << "currentToken_.type == TokenType::" << tokenName;
                    check = false;
                }
                if (first.count("EPSILON"))
                {
                    std::set<std::string> follow = tableBuilder_.getFollow(rule.name);
                    for (const auto &f : follow)
                    {
                        if (!check)
                            ss << " || ";
                        std::string tokenName = (f == "EOF") ? "EOF_TOKEN" : f;
                        ss << "currentToken_.type == TokenType::" << tokenName;
                        check = false;
                    }
                }
                if (check)
                    ss << "true";
                ss << ") {\n";
                ss << generateAlternativeCode(alt, rule, false);
                ss << "        }\n";
            }
            ss << "        else {\n";
            ss << "            throw std::runtime_error(\"Unexpected token in " << rule.name << "\");\n";
            ss << "        }\n";
        }
        else
        {
            ss << generateAlternativeCode(rule.alternatives[0], rule, false);
        }

        if (retType != "void" && !rule.returnName.empty())
        {
            ss << "        return " << rule.returnName << ";\n";
        }
        ss << "    }\n\n";
    }

    ss << R"(    Token match(TokenType type) {
        if (currentToken_.type == type) {
            Token t = currentToken_;
            currentToken_ = lexer_.nextToken();
            return t;
        }
        throw std::runtime_error("Expected token " + std::to_string((int)type) + " but got " + std::to_string((int)currentToken_.type));
    }

private:
    Lexer& lexer_;
    Token currentToken_;
};
)";

    return ss.str();
}

std::string CodeGenerator::generateAlternativeCode(const RuleAlternative &alt, const ParserRuleDef &rule, bool inLoop) const
{
    std::stringstream ss;
    for (const auto &elem : alt.elements)
    {
        if (elem.quantifier == "*")
        {
            ss << "        while (true) {\n";
            std::vector<RuleElement> tmp = {elem};
            tmp[0].quantifier = "";
            std::set<std::string> first = tableBuilder_.computeFirstOfSequence(tmp);

            ss << "            if (!(";
            bool check = true;
            for (const auto &f : first)
            {
                if (f == "EPSILON")
                    continue;
                if (!check)
                    ss << " || ";
                std::string tokenName = (f == "EOF") ? "EOF_TOKEN" : f;
                ss << "currentToken_.type == TokenType::" << tokenName;
                check = false;
            }
            if (check)
                ss << "false";
            ss << ")) break;\n";

            if (elem.isSubRule)
            {
                if (elem.subAlternatives->size() > 1)
                {
                    ss << "            if (false) {}\n";
                    for (const auto &subAlt : *elem.subAlternatives)
                    {
                        std::set<std::string> subFirst = tableBuilder_.computeFirstOfSequence(subAlt.elements);
                        ss << "            else if (";
                        bool subCheck = true;
                        for (const auto &f : subFirst)
                        {
                            if (f == "EPSILON")
                                continue;
                            if (!subCheck)
                                ss << " || ";
                            std::string tokenName = (f == "EOF") ? "EOF_TOKEN" : f;
                            ss << "currentToken_.type == TokenType::" << tokenName;
                            subCheck = false;
                        }
                        if (subCheck)
                            ss << "true";
                        ss << ") {\n";
                        ss << generateAlternativeCode(subAlt, rule, true);
                        ss << "            }\n";
                    }
                    ss << "            else { break; }\n";
                }
                else
                {
                    ss << generateAlternativeCode((*elem.subAlternatives)[0], rule, true);
                }
            }
            else
            {
                ss << generateElementCode(elem, rule, true);
            }
            ss << "        }\n";
        }
        else if (elem.quantifier == "?")
        {
            std::vector<RuleElement> tmp = {elem};
            tmp[0].quantifier = "";
            std::set<std::string> first = tableBuilder_.computeFirstOfSequence(tmp);
            ss << "        if (";
            bool check = true;
            for (const auto &f : first)
            {
                if (f == "EPSILON")
                    continue;
                if (!check)
                    ss << " || ";
                std::string tokenName = (f == "EOF") ? "EOF_TOKEN" : f;
                ss << "currentToken_.type == TokenType::" << tokenName;
                check = false;
            }
            if (check)
                ss << "false";
            ss << ") {\n";
            if (elem.isSubRule)
            {
                ss << generateAlternativeCode((*elem.subAlternatives)[0], rule, inLoop);
            }
            else
            {
                ss << generateElementCode(elem, rule, inLoop);
            }
            ss << "        }\n";
        }
        else if (elem.quantifier == "+")
        {
            if (elem.isSubRule)
            {
                if (elem.subAlternatives->size() > 1)
                {
                    ss << "            if (false) {}\n";
                    for (const auto &subAlt : *elem.subAlternatives)
                    {
                        std::set<std::string> subFirst = tableBuilder_.computeFirstOfSequence(subAlt.elements);
                        ss << "            else if (";
                        bool subCheck = true;
                        for (const auto &f : subFirst)
                        {
                            if (f == "EPSILON")
                                continue;
                            if (!subCheck)
                                ss << " || ";
                            std::string tokenName = (f == "EOF") ? "EOF_TOKEN" : f;
                            ss << "currentToken_.type == TokenType::" << tokenName;
                            subCheck = false;
                        }
                        if (subCheck)
                            ss << "true";
                        ss << ") {\n";
                        ss << generateAlternativeCode(subAlt, rule, true);
                        ss << "            }\n";
                    }
                    ss << "            else { throw std::runtime_error(\"Unexpected token\"); }\n";
                }
                else
                {
                    ss << generateAlternativeCode((*elem.subAlternatives)[0], rule, true);
                }
            }
            else
            {
                ss << generateElementCode(elem, rule, true);
            }

            ss << "        while (true) {\n";
            std::vector<RuleElement> tmp = {elem};
            tmp[0].quantifier = "";
            std::set<std::string> first = tableBuilder_.computeFirstOfSequence(tmp);

            ss << "            if (!(";
            bool check = true;
            for (const auto &f : first)
            {
                if (f == "EPSILON")
                    continue;
                if (!check)
                    ss << " || ";
                std::string tokenName = (f == "EOF") ? "EOF_TOKEN" : f;
                ss << "currentToken_.type == TokenType::" << tokenName;
                check = false;
            }
            if (check)
                ss << "false";
            ss << ")) break;\n";

            if (elem.isSubRule)
            {
                if (elem.subAlternatives->size() > 1)
                {
                    ss << "            if (false) {}\n";
                    for (const auto &subAlt : *elem.subAlternatives)
                    {
                        std::set<std::string> subFirst = tableBuilder_.computeFirstOfSequence(subAlt.elements);
                        ss << "            else if (";
                        bool subCheck = true;
                        for (const auto &f : subFirst)
                        {
                            if (f == "EPSILON")
                                continue;
                            if (!subCheck)
                                ss << " || ";
                            std::string tokenName = (f == "EOF") ? "EOF_TOKEN" : f;
                            ss << "currentToken_.type == TokenType::" << tokenName;
                            subCheck = false;
                        }
                        if (subCheck)
                            ss << "true";
                        ss << ") {\n";
                        ss << generateAlternativeCode(subAlt, rule, true);
                        ss << "            }\n";
                    }
                    ss << "            else { break; }\n";
                }
                else
                {
                    ss << generateAlternativeCode((*elem.subAlternatives)[0], rule, true);
                }
            }
            else
            {
                ss << generateElementCode(elem, rule, true);
            }
            ss << "        }\n";
        }
        else
        {
            if (elem.isSubRule)
            {
                if (elem.subAlternatives->size() > 1)
                {
                    ss << "            if (false) {}\n";
                    for (const auto &subAlt : *elem.subAlternatives)
                    {
                        std::set<std::string> subFirst = tableBuilder_.computeFirstOfSequence(subAlt.elements);
                        ss << "            else if (";
                        bool subCheck = true;
                        for (const auto &f : subFirst)
                        {
                            if (f == "EPSILON")
                                continue;
                            if (!subCheck)
                                ss << " || ";
                            std::string tokenName = (f == "EOF") ? "EOF_TOKEN" : f;
                            ss << "currentToken_.type == TokenType::" << tokenName;
                            subCheck = false;
                        }
                        if (subCheck)
                            ss << "true";
                        ss << ") {\n";
                        ss << generateAlternativeCode(subAlt, rule, inLoop);
                        ss << "            }\n";
                    }
                    ss << "            else { throw std::runtime_error(\"Unexpected token\"); }\n";
                }
                else
                {
                    ss << generateAlternativeCode((*elem.subAlternatives)[0], rule, inLoop);
                }
            }
            else
            {
                ss << generateElementCode(elem, rule, inLoop);
            }
        }
    }

    if (!alt.action.empty())
    {
        ss << "        " << alt.action << "\n";
    }
    return ss.str();
}

std::string CodeGenerator::generateElementCode(const RuleElement &elem, const ParserRuleDef & /*rule*/, bool inLoop) const
{
    std::stringstream ss;
    bool isVector = inLoop || (elem.quantifier == "*" || elem.quantifier == "+");

    if (!elem.alias.empty())
    {
        if (isVector)
        {
            ss << "        " << elem.alias << ".push_back(";
        }
        else
        {
            ss << "        " << elem.alias << " = ";
        }
    }
    else
    {
        ss << "        ";
    }

    if (elem.isTerminal)
    {
        std::string tokenName = (elem.symbol == "EOF") ? "EOF_TOKEN" : elem.symbol;
        ss << "match(TokenType::" << tokenName << ")";
    }
    else
    {
        ss << elem.symbol << "()";
    }

    if (!elem.alias.empty())
    {
        if (isVector)
        {
            ss << ");\n";
        }
        else
        {
            ss << ";\n";
        }
    }
    else
    {
        ss << ";\n";
    }

    return ss.str();
}

std::string CodeGenerator::generateMainCode() const
{
    return ""; // Not used, generated in generateCode
}

std::string CodeGenerator::generateRuleMethod(const ParserRuleDef & /*rule*/) const
{
    return ""; // Not used
}

void CodeGenerator::generateToDirectory(const std::string & /*outputDir*/) const
{
    // Not used
}
