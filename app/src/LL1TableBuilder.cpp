#include "Translator.h"
#include <functional>
#include <iostream>
#include <set>
#include <map>
#include <vector>
#include <algorithm>

LL1TableBuilder::LL1TableBuilder(const GrammarDef &grammar) : grammar_(grammar) {}

void LL1TableBuilder::build()
{
    computeFirstSets();
    computeFollowSets();
    buildParseTable();
}

void LL1TableBuilder::computeFirstSets()
{
    for (const auto &rule : grammar_.rules)
    {
        firstSets_[rule.name] = {};
    }

    bool changed = true;
    while (changed)
    {
        changed = false;
        for (const auto &rule : grammar_.rules)
        {
            for (const auto &alt : rule.alternatives)
            {
                std::set<std::string> first = computeFirstOfSequence(alt.elements);
                for (const auto &f : first)
                {
                    if (firstSets_[rule.name].insert(f).second)
                    {
                        changed = true;
                    }
                }
            }
        }
    }
}

std::set<std::string> LL1TableBuilder::computeFirstOfSequence(const std::vector<RuleElement> &elements) const
{
    std::set<std::string> result;
    bool allDeriveEpsilon = true;

    for (const auto &elem : elements)
    {
        std::set<std::string> elemFirst;

        if (elem.isSubRule)
        {
            bool subEpsilon = false;
            for (const auto &alt : *elem.subAlternatives)
            {
                std::set<std::string> altFirst = computeFirstOfSequence(alt.elements);
                for (const auto &f : altFirst)
                {
                    if (f == "EPSILON")
                        subEpsilon = true;
                    else
                        elemFirst.insert(f);
                }
            }
            if (subEpsilon)
                elemFirst.insert("EPSILON");
        }
        else if (elem.isTerminal)
        {
            elemFirst.insert(elem.symbol);
        }
        else
        {
            elemFirst = firstSets_.at(elem.symbol);
        }

        if (elem.quantifier == "*" || elem.quantifier == "?")
        {
            elemFirst.insert("EPSILON");
        }

        bool derivesEpsilon = false;
        for (const auto &f : elemFirst)
        {
            if (f == "EPSILON")
            {
                derivesEpsilon = true;
            }
            else
            {
                result.insert(f);
            }
        }

        if (!derivesEpsilon)
        {
            allDeriveEpsilon = false;
            break;
        }
    }

    if (allDeriveEpsilon)
    {
        result.insert("EPSILON");
    }

    return result;
}

void LL1TableBuilder::computeFollowSets()
{
    followSets_[grammar_.startRule].insert("EOF");

    bool changed = true;
    while (changed)
    {
        changed = false;

        std::function<void(const std::set<std::string> &, const std::vector<RuleElement> &)> processSeq =
            [&](const std::set<std::string> &followOfSeq, const std::vector<RuleElement> &elements)
        {
            for (size_t i = 0; i < elements.size(); ++i)
            {
                const auto &elem = elements[i];

                std::vector<RuleElement> beta;
                for (size_t j = i + 1; j < elements.size(); ++j)
                {
                    beta.push_back(elements[j]);
                }
                std::set<std::string> firstBeta = computeFirstOfSequence(beta);

                std::set<std::string> effectiveFollow;
                for (const auto &f : firstBeta)
                {
                    if (f != "EPSILON")
                        effectiveFollow.insert(f);
                }
                if (firstBeta.count("EPSILON"))
                {
                    effectiveFollow.insert(followOfSeq.begin(), followOfSeq.end());
                }

                if (elem.isSubRule)
                {
                    std::set<std::string> innerFollow = effectiveFollow;
                    if (elem.quantifier == "*" || elem.quantifier == "+")
                    {
                        for (const auto &alt : *elem.subAlternatives)
                        {
                            std::set<std::string> altFirst = computeFirstOfSequence(alt.elements);
                            for (const auto &f : altFirst)
                            {
                                if (f != "EPSILON")
                                    innerFollow.insert(f);
                            }
                        }
                    }

                    for (const auto &alt : *elem.subAlternatives)
                    {
                        processSeq(innerFollow, alt.elements);
                    }
                }
                else if (!elem.isTerminal)
                {
                    size_t oldSize = followSets_[elem.symbol].size();
                    followSets_[elem.symbol].insert(effectiveFollow.begin(), effectiveFollow.end());
                    if (followSets_[elem.symbol].size() > oldSize)
                        changed = true;
                }
            }
        };

        for (const auto &rule : grammar_.rules)
        {
            for (const auto &alt : rule.alternatives)
            {
                processSeq(followSets_[rule.name], alt.elements);
            }
        }
    }
}

void LL1TableBuilder::buildParseTable()
{
    for (const auto &rule : grammar_.rules)
    {
        for (size_t i = 0; i < rule.alternatives.size(); ++i)
        {
            const auto &alt = rule.alternatives[i];
            std::set<std::string> first = computeFirstOfSequence(alt.elements);

            for (const auto &f : first)
            {
                if (f != "EPSILON")
                {
                    if (parseTable_[rule.name].count(f))
                    {
                        isLL1_ = false;
                        conflictInfo_ = "Conflict in rule " + rule.name + " for terminal " + f;
                    }
                    parseTable_[rule.name][f] = i;
                }
            }

            if (first.count("EPSILON"))
            {
                for (const auto &f : followSets_[rule.name])
                {
                    if (parseTable_[rule.name].count(f))
                    {
                        if (parseTable_[rule.name][f] != i)
                        {
                            isLL1_ = false;
                            conflictInfo_ = "Conflict in rule " + rule.name + " for terminal " + f + " (FIRST/FOLLOW)";
                        }
                    }
                    parseTable_[rule.name][f] = i;
                }
            }
        }
    }
}

std::set<std::string> LL1TableBuilder::getFirst(const std::string &symbol) const
{
    if (firstSets_.count(symbol))
        return firstSets_.at(symbol);
    return {};
}

std::set<std::string> LL1TableBuilder::getFollow(const std::string &nonTerminal) const
{
    if (followSets_.count(nonTerminal))
        return followSets_.at(nonTerminal);
    return {};
}

std::optional<size_t> LL1TableBuilder::getTableEntry(const std::string &nonTerminal, const std::string &terminal) const
{
    if (parseTable_.count(nonTerminal) && parseTable_.at(nonTerminal).count(terminal))
    {
        return parseTable_.at(nonTerminal).at(terminal);
    }
    return std::nullopt;
}
