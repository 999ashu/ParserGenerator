#pragma once

#include "GrammarDef.h"
#include <set>
#include <map>
#include <string>
#include <vector>
#include <optional>

class LL1TableBuilder
{
public:
    explicit LL1TableBuilder(const GrammarDef &grammar);

    void build();

    std::set<std::string> getFirst(const std::string &symbol) const;

    std::set<std::string> getFollow(const std::string &nonTerminal) const;

    std::optional<size_t> getTableEntry(const std::string &nonTerminal,
                                        const std::string &terminal) const;

    bool isLL1() const { return isLL1_; }
    std::string getConflictInfo() const { return conflictInfo_; }

    std::set<std::string> computeFirstOfSequence(const std::vector<RuleElement> &elements) const;

private:
    const GrammarDef &grammar_;
    std::map<std::string, std::set<std::string>> firstSets_;
    std::map<std::string, std::set<std::string>> followSets_;
    std::map<std::string, std::map<std::string, size_t>> parseTable_;
    bool isLL1_ = true;
    std::string conflictInfo_;

    void computeFirstSets();
    void computeFollowSets();
    void buildParseTable();
    bool isNonTerminal(const std::string &symbol) const;
    bool canDeriveEpsilon(const std::string &symbol) const;
};
