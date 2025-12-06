#pragma once

#include <string>
#include "GrammarDef.h"
#include "GrammarFileVisitor.h"
#include "LL1TableBuilder.h"
#include "CodeGenerator.h"

class Translator
{
public:
    Translator() = default;

    bool translate(const std::string &grammarFile, const std::string &outputDir, bool showValue = true);

    std::string getError() const { return error_; }

    const GrammarDef &getGrammar() const { return grammar_; }

private:
    GrammarDef grammar_;
    std::string error_;

    bool parseGrammarFile(const std::string &grammarFile);
    bool validateGrammar();
    bool generateCode(const std::string &outputDir, bool showValue);
};
