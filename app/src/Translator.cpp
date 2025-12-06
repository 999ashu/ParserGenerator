#include "Translator.h"
#include <iostream>
#include <fstream>
#include <filesystem>

#include "antlr4-runtime.h"
#include "GrammarLexer.h"
#include "GrammarParser.h"

using namespace antlr4;

bool Translator::translate(const std::string &grammarFile, const std::string &outputDir, bool showValue)
{
    if (!parseGrammarFile(grammarFile))
        return false;
    if (!validateGrammar())
        return false;
    if (!generateCode(outputDir, showValue))
        return false;
    return true;
}

bool Translator::parseGrammarFile(const std::string &grammarFile)
{
    std::ifstream stream(grammarFile);
    if (!stream)
    {
        error_ = "Could not open file: " + grammarFile;
        return false;
    }

    ANTLRInputStream input(stream);
    GrammarLexer lexer(&input);
    CommonTokenStream tokens(&lexer);
    GrammarParser parser(&tokens);

    GrammarParser::GrammarFileContext *tree = parser.grammarFile();

    GrammarFileVisitor visitor;
    visitor.visitGrammarFile(tree);
    grammar_ = visitor.grammar;

    return true;
}

bool Translator::validateGrammar()
{
    return true;
}

bool Translator::generateCode(const std::string &outputDir, bool showValue)
{
    LL1TableBuilder tableBuilder(grammar_);
    tableBuilder.build();
    if (!tableBuilder.isLL1())
    {
        std::cerr << "Warning: Grammar is not LL(1): " << tableBuilder.getConflictInfo() << std::endl;
    }

    CodeGenerator generator(grammar_, tableBuilder);

    std::filesystem::create_directories(outputDir);

    std::ofstream lexerHeader(outputDir + "/Lexer.h");
    lexerHeader << "#pragma once\n"
                << generator.generateLexerCode();

    std::ofstream parserHeader(outputDir + "/Parser.h");
    parserHeader << "#pragma once\n"
                 << generator.generateParserCode();

    std::string startRuleReturnType = "void";
    for (const auto &rule : grammar_.rules)
    {
        if (rule.name == grammar_.startRule)
        {
            startRuleReturnType = rule.returnType;
            break;
        }
    }

    std::ofstream mainFile(outputDir + "/main.cpp");
    mainFile << "#include \"Parser.h\"\n"
             << "#include <iostream>\n"
             << "#include <fstream>\n"
             << "#include <sstream>\n\n"
             << "int main() {\n"
             << "    std::ifstream file(\"input.txt\");\n"
             << "    if (!file.is_open()) {\n"
             << "        std::cerr << \"Error: input.txt not found.\" << std::endl;\n"
             << "        return 1;\n"
             << "    }\n"
             << "    std::ofstream outFile(\"output.txt\");\n"
             << "    std::stringstream buffer;\n"
             << "    buffer << file.rdbuf();\n"
             << "    Lexer lexer(buffer.str());\n"
             << "    Parser parser(lexer);\n"
             << "    try {\n";

    if (showValue)
    {
        if (startRuleReturnType == "void" || startRuleReturnType.empty())
        {
            mainFile << "        parser." << grammar_.startRule << "();\n"
                     << "        outFile << \"Parsed successfully.\" << std::endl;\n";
        }
        else
        {
            mainFile << "        auto result = parser." << grammar_.startRule << "();\n"
                     << "        outFile << result << std::endl;\n";
        }
    }
    else
    {
        mainFile << "        parser." << grammar_.startRule << "();\n"
                 << "        outFile << \"Parsed.\" << std::endl;\n";
    }

    mainFile << "    } catch (const std::exception& e) {\n";

    if (showValue)
    {
        mainFile << "        std::cerr << \"Error: \" << e.what() << std::endl;\n"
                 << "        return 1;\n";
    }
    else
    {
        mainFile << "        outFile << \"Not parsed.\" << std::endl;\n";
    }

    mainFile << "    }\n"
             << "    return 0;\n"
             << "}\n";

    return true;
}
