#include "Translator.h"
#include "Utils.h"
#include "antlr4-runtime.h"
#include "GrammarLexer.h"
#include "GrammarParser.h"

using namespace antlr4;

std::any GrammarFileVisitor::visitGrammarFile(GrammarParser::GrammarFileContext *ctx)
{
    if (ctx->header())
    {
        std::string action = ctx->header()->ACTION()->getText();
        grammar.header = action.substr(1, action.length() - 2);
    }
    return visitChildren(ctx);
}

std::any GrammarFileVisitor::visitGrammarDecl(GrammarParser::GrammarDeclContext *ctx)
{
    if (ctx->IDENTIFIER())
        grammar.name = ctx->IDENTIFIER()->getText();
    else if (ctx->TOKEN_ID())
        grammar.name = ctx->TOKEN_ID()->getText();
    else if (ctx->RULE_ID())
        grammar.name = ctx->RULE_ID()->getText();
    return nullptr;
}

std::any GrammarFileVisitor::visitLexerDef(GrammarParser::LexerDefContext *ctx)
{
    LexerTokenDef token;
    token.name = ctx->TOKEN_ID()->getText();

    std::vector<std::string> altPatterns;
    for (auto *alt : ctx->lexerAlt())
    {
        altPatterns.push_back(extractLexerPattern(alt));
    }

    if (altPatterns.empty())
    {
        token.pattern = "";
    }
    else if (altPatterns.size() == 1)
    {
        token.pattern = altPatterns[0];
    }
    else
    {
        token.pattern = "(";
        for (size_t i = 0; i < altPatterns.size(); ++i)
        {
            if (i > 0)
                token.pattern += "|";
            token.pattern += altPatterns[i];
        }
        token.pattern += ")";
    }

    for (auto *child : ctx->children)
    {
        if (child->getText() == "skip")
        {
            token.skip = true;
            break;
        }
    }

    token.priority = ++tokenPriority;
    grammar.tokens.push_back(token);
    return nullptr;
}

std::string GrammarFileVisitor::extractLexerPattern(GrammarParser::LexerAltContext *ctx)
{
    std::string pattern;
    for (auto *elem : ctx->lexerElement())
    {
        pattern += extractLexerElementPattern(elem);
    }
    return pattern;
}

std::string GrammarFileVisitor::extractLexerElementPattern(GrammarParser::LexerElementContext *ctx)
{
    std::string atom = extractLexerAtomPattern(ctx->lexerAtom());
    if (ctx->quantifier())
    {
        atom += extractQuantifier(ctx->quantifier());
    }
    return atom;
}

std::string GrammarFileVisitor::extractLexerAtomPattern(GrammarParser::LexerAtomContext *ctx)
{
    if (ctx->STRING_LITERAL())
    {
        std::string s = ctx->STRING_LITERAL()->getText();
        std::string content = s.substr(1, s.length() - 2);
        return utils::escapeRegex(content);
    }
    else if (ctx->RANGE())
    {
        return ctx->RANGE()->getText();
    }
    else if (ctx->DOT())
    {
        return ".";
    }
    else if (ctx->LPAREN())
    {
        std::string sub = "(";
        auto alts = ctx->lexerAlt();
        for (size_t i = 0; i < alts.size(); ++i)
        {
            if (i > 0)
                sub += "|";
            sub += extractLexerPattern(alts[i]);
        }
        sub += ")";
        return sub;
    }
    return "";
}

std::string GrammarFileVisitor::extractQuantifier(GrammarParser::QuantifierContext *ctx)
{
    return ctx->getText();
}

std::any GrammarFileVisitor::visitParserDef(GrammarParser::ParserDefContext *ctx)
{
    ParserRuleDef rule;
    rule.name = ctx->RULE_ID()->getText();

    if (grammar.startRule.empty())
    {
        grammar.startRule = rule.name;
    }

    if (ctx->returnsBlock())
    {
        std::string action = ctx->returnsBlock()->ACTION()->getText();
        std::string content = action.substr(1, action.length() - 2);
        size_t first = content.find_first_not_of(" \t\r\n");
        size_t last = content.find_last_not_of(" \t\r\n");
        if (first != std::string::npos)
        {
            content = content.substr(first, last - first + 1);
            size_t lastSpace = content.find_last_of(" \t\r\n");
            if (lastSpace != std::string::npos)
            {
                rule.returnType = content.substr(0, lastSpace);
                rule.returnName = content.substr(lastSpace + 1);
            }
            else
            {
                rule.returnType = "void";
            }
        }
        else
        {
            rule.returnType = "void";
        }
    }
    else
    {
        rule.returnType = "void";
    }

    for (auto *alt : ctx->alternative())
    {
        RuleAlternative rAlt;
        for (auto *elem : alt->element())
        {
            rAlt.elements.push_back(extractElement(elem));
        }
        if (alt->ACTION())
        {
            std::string a = alt->ACTION()->getText();
            rAlt.action = a.substr(1, a.length() - 2);
        }
        rule.alternatives.push_back(rAlt);
    }

    grammar.rules.push_back(rule);
    return nullptr;
}

RuleElement GrammarFileVisitor::extractElement(GrammarParser::ElementContext *ctx)
{
    RuleElement elem = extractAtom(ctx->atom());
    if (ctx->quantifier())
    {
        elem.quantifier = ctx->quantifier()->getText();
    }
    if (ctx->IDENTIFIER())
    {
        elem.alias = ctx->IDENTIFIER()->getText();
    }
    else if (ctx->RULE_ID())
    {
        elem.alias = ctx->RULE_ID()->getText();
    }
    else if (ctx->TOKEN_ID())
    {
        elem.alias = ctx->TOKEN_ID()->getText();
    }
    return elem;
}

RuleElement GrammarFileVisitor::extractAtom(GrammarParser::AtomContext *ctx)
{
    RuleElement elem;
    if (ctx->RULE_ID())
    {
        elem.symbol = ctx->RULE_ID()->getText();
        elem.isTerminal = false;
    }
    else if (ctx->TOKEN_ID())
    {
        elem.symbol = ctx->TOKEN_ID()->getText();
        elem.isTerminal = true;
    }
    else if (ctx->STRING_LITERAL())
    {
        elem.symbol = ctx->STRING_LITERAL()->getText();
        elem.isTerminal = true;
    }
    else if (ctx->LPAREN())
    {
        elem.isSubRule = true;
        elem.subAlternatives = std::make_shared<std::vector<RuleAlternative>>();

        auto alts = ctx->alternative();
        for (auto *alt : alts)
        {
            RuleAlternative rAlt;
            for (auto *elemCtx : alt->element())
            {
                rAlt.elements.push_back(extractElement(elemCtx));
            }
            if (alt->ACTION())
            {
                std::string a = alt->ACTION()->getText();
                rAlt.action = a.substr(1, a.length() - 2);
            }
            elem.subAlternatives->push_back(rAlt);
        }
    }
    return elem;
}

std::any GrammarFileVisitor::visitAlternative(GrammarParser::AlternativeContext * /*ctx*/)
{
    return nullptr;
}
