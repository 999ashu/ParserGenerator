#pragma once

#include "GrammarDef.h"
#include "LL1TableBuilder.h"
#include <string>

class CodeGenerator
{
public:
    explicit CodeGenerator(const GrammarDef &grammar, const LL1TableBuilder &tableBuilder);

    std::string generateLexerCode() const;
    std::string generateParserCode() const;
    std::string generateHeaderCode() const;
    std::string generateMainCode() const;

    void generateToDirectory(const std::string &outputDir) const;

private:
    const GrammarDef &grammar_;
    const LL1TableBuilder &tableBuilder_;

    std::string generateTokenEnum() const;
    std::string generateLexerClass() const;
    std::string generateParserClass() const;
    std::string generateRuleMethod(const ParserRuleDef &rule) const;
    std::string generateAlternativeCode(const RuleAlternative &alt,
                                        const ParserRuleDef &rule, bool inLoop) const;

    std::string generateElementCode(const RuleElement &elem, const ParserRuleDef &rule, bool inLoop) const;
};
