#pragma once

#include "GrammarDef.h"
#include "GrammarBaseVisitor.h"
#include "GrammarParser.h"
#include <any>
#include <string>

class GrammarFileVisitor : public GrammarBaseVisitor
{
public:
    GrammarDef grammar;

    std::any visitGrammarFile(GrammarParser::GrammarFileContext *ctx) override;
    std::any visitGrammarDecl(GrammarParser::GrammarDeclContext *ctx) override;
    std::any visitLexerDef(GrammarParser::LexerDefContext *ctx) override;
    std::any visitParserDef(GrammarParser::ParserDefContext *ctx) override;
    std::any visitAlternative(GrammarParser::AlternativeContext *ctx) override;

private:
    std::string extractLexerPattern(GrammarParser::LexerAltContext *ctx);
    std::string extractLexerElementPattern(GrammarParser::LexerElementContext *ctx);
    std::string extractLexerAtomPattern(GrammarParser::LexerAtomContext *ctx);
    std::string extractQuantifier(GrammarParser::QuantifierContext *ctx);
    RuleElement extractElement(GrammarParser::ElementContext *ctx);
    RuleElement extractAtom(GrammarParser::AtomContext *ctx);
    int tokenPriority = 0;
};
