// SPDX-FileCopyrightText: 2026 The P4 Language Consortium
//
// SPDX-License-Identifier: Apache-2.0

#include <gtest/gtest.h>

#include <map>
#include <random>
#include <set>
#include <string>
#include <vector>

#include "frontends/p4/def_use.h"
#include "helpers.h"
#include "ir/ir.h"

namespace P4::Test {

using namespace P4::literals;

namespace {

/// Reference model of a Definitions: for each location, the last nodes of its program points.
using Model = std::map<const BaseLocation *, std::set<const IR::Node *>>;

class FrontendDefinitions : public P4CTest {
 protected:
    StorageFactory factory;
    std::vector<const BaseLocation *> locations;

    void makeLocations(unsigned count) {
        for (unsigned i = 0; i < count; i++) {
            cstring name = "v" + std::to_string(locations.size());
            locations.push_back(
                factory.create(IR::Type_Bits::get(8), name)->checkedTo<BaseLocation>());
        }
    }

    static ProgramPoint point() { return ProgramPoint(new IR::EmptyStatement()); }

    static std::set<const IR::Node *> lastNodes(const ProgramPoints *points) {
        std::set<const IR::Node *> result;
        for (const auto &p : *points) result.insert(p.last());
        return result;
    }

    /// Checks every observable property of @p defs against @p model.
    void expectMatches(const Definitions *defs, const Model &model) const {
        EXPECT_EQ(defs->size(), model.size());
        for (const auto *loc : locations) {
            auto it = model.find(loc);
            ASSERT_EQ(defs->hasLocation(loc), it != model.end()) << loc->name;
            if (it != model.end()) {
                EXPECT_EQ(lastNodes(defs->getPoints(loc)), it->second) << loc->name;
            }
        }
    }
};

}  // namespace

TEST_F(FrontendDefinitions, WriteLeavesOriginalUnchanged) {
    makeLocations(3);
    const auto *a = locations[0];
    const auto *b = locations[1];
    auto *before = new Definitions();
    auto start = point();
    before->setDefinition(a, new ProgramPoints(start));
    before->setDefinition(b, new ProgramPoints(start));

    auto write = point();
    const auto *after = before->writes(write, LocationSet(a));

    expectMatches(before, {{a, {start.last()}}, {b, {start.last()}}});
    expectMatches(after, {{a, {write.last()}}, {b, {start.last()}}});
    EXPECT_FALSE(*before == *after);
}

TEST_F(FrontendDefinitions, EmptyWriteIsEqualCopy) {
    makeLocations(2);
    auto *before = new Definitions();
    before->setDefinition(locations[0], new ProgramPoints(point()));
    const auto *after = before->writes(point(), *LocationSet::empty);
    EXPECT_NE(before, after);
    EXPECT_TRUE(*before == *after);
    // Writing to the copy must not affect the original.
    auto *copy = after->cloneDefinitions();
    copy->setDefinition(locations[1], new ProgramPoints(point()));
    EXPECT_EQ(before->size(), 1U);
    EXPECT_EQ(after->size(), 1U);
    EXPECT_EQ(copy->size(), 2U);
}

TEST_F(FrontendDefinitions, JoinUnreachable) {
    makeLocations(1);
    auto *reachable = new Definitions();
    reachable->setDefinition(locations[0], new ProgramPoints(point()));
    auto *unreachable = reachable->cloneDefinitions()->setUnreachable();
    auto *empty = new Definitions();

    // Joining with a fresh (reachable) Definitions makes the result reachable, even though it
    // has the same contents as the unreachable input.
    const auto *joined = unreachable->joinDefinitions(empty);
    EXPECT_FALSE(joined->isUnreachable());
    EXPECT_TRUE(*joined == *unreachable);
    EXPECT_TRUE(unreachable->isUnreachable());

    EXPECT_TRUE(unreachable->joinDefinitions(unreachable)->isUnreachable());
    EXPECT_FALSE(reachable->joinDefinitions(unreachable)->isUnreachable());
}

TEST_F(FrontendDefinitions, WritesKeepUnreachable) {
    makeLocations(1);
    auto *defs = (new Definitions())->setUnreachable();
    EXPECT_TRUE(defs->writes(point(), LocationSet(locations[0]))->isUnreachable());
    EXPECT_TRUE(defs->writes(point(), *LocationSet::empty)->isUnreachable());
    EXPECT_TRUE(defs->cloneDefinitions()->isUnreachable());
}

TEST_F(FrontendDefinitions, GrowAfterSharing) {
    // Locations created after a Definitions was copied land in chunks beyond the end of the
    // shared chunk directory; writing them must not affect the copy.
    makeLocations(1);
    auto *small = new Definitions();
    auto p = point();
    small->setDefinition(locations[0], new ProgramPoints(p));
    const auto *copy = small->cloneDefinitions();
    makeLocations(200);
    const auto *grown = copy->writes(p, LocationSet(locations.back()));
    expectMatches(small, {{locations[0], {p.last()}}});
    expectMatches(copy, {{locations[0], {p.last()}}});
    expectMatches(grown, {{locations[0], {p.last()}}, {locations.back(), {p.last()}}});
    EXPECT_TRUE(*small->joinDefinitions(grown) == *grown);
    EXPECT_FALSE(*grown == *small);
}

TEST_F(FrontendDefinitions, JoinMergesPoints) {
    makeLocations(2);
    const auto *a = locations[0];
    const auto *b = locations[1];
    auto p1 = point();
    auto p2 = point();
    auto *left = new Definitions();
    left->setDefinition(a, new ProgramPoints(p1));
    auto *right = new Definitions();
    right->setDefinition(a, new ProgramPoints(p2));
    right->setDefinition(b, new ProgramPoints(p2));

    const auto *joined = left->joinDefinitions(right);
    expectMatches(joined, {{a, {p1.last(), p2.last()}}, {b, {p2.last()}}});
    EXPECT_TRUE(*joined == *right->joinDefinitions(left));
}

TEST_F(FrontendDefinitions, RemoveAndReadd) {
    makeLocations(2);
    auto *defs = new Definitions();
    auto p = point();
    defs->setDefinition(locations[0], new ProgramPoints(p));
    defs->setDefinition(locations[1], new ProgramPoints(p));
    auto *removed = defs->cloneDefinitions();
    removed->removeLocation(locations[0]);
    removed->removeLocation(locations[0]);  // removing an absent location is a no-op
    expectMatches(removed, {{locations[1], {p.last()}}});
    expectMatches(defs, {{locations[0], {p.last()}}, {locations[1], {p.last()}}});

    removed->setDefinition(locations[0], new ProgramPoints(p));
    EXPECT_TRUE(*removed == *defs);
}

TEST_F(FrontendDefinitions, DuplicateCanonicalLocationsCountOnce) {
    // A location set may hold a struct together with one of its fields, so the field appears
    // twice in the canonical expansion; it must be counted once.
    IR::IndexedVector<IR::StructField> fields{new IR::StructField("f", IR::Type_Bits::get(8)),
                                              new IR::StructField("g", IR::Type_Bits::get(8))};
    const auto *type = new IR::Type_Struct("S", fields);
    const auto *s = factory.create(type, "s"_cs)->checkedTo<StructLocation>();
    LocationSet set(s);
    s->addField("f"_cs, &set);

    const auto *defs = (new Definitions())->writes(point(), set);
    EXPECT_EQ(defs->size(), 2U);
    auto *other = new Definitions();
    other->setDefinition(s, new ProgramPoints(point()));
    EXPECT_EQ(other->size(), 2U);
}

TEST_F(FrontendDefinitions, RandomOperationsMatchModel) {
    // Enough locations to span several storage chunks.
    makeLocations(300);
    std::mt19937 rng(5061);
    auto pick = [&](size_t n) { return std::uniform_int_distribution<size_t>(0, n - 1)(rng); };

    std::vector<const Definitions *> history;
    std::vector<Model> models;
    auto *initial = new Definitions();
    Model initialModel;
    auto start = point();
    for (const auto *loc : locations) {
        initial->setDefinition(loc, new ProgramPoints(start));
        initialModel[loc] = {start.last()};
    }
    history.push_back(initial);
    models.push_back(initialModel);

    for (int step = 0; step < 400; step++) {
        size_t from = pick(history.size());
        const Definitions *result = nullptr;
        Model model = models[from];
        switch (pick(3)) {
            case 0: {  // write a few locations, sometimes none
                LocationSet written;
                auto p = point();
                for (size_t n = pick(4); n > 0; n--) {
                    const auto *loc = locations[pick(locations.size())];
                    written.add(loc);
                    model[loc] = {p.last()};
                }
                result = history[from]->writes(p, written);
                break;
            }
            case 1: {  // join with another snapshot
                size_t with = pick(history.size());
                result = history[from]->joinDefinitions(history[with]);
                for (const auto &[loc, nodes] : models[with])
                    model[loc].insert(nodes.begin(), nodes.end());
                break;
            }
            case 2: {  // remove a location from a copy
                auto *copy = history[from]->cloneDefinitions();
                const auto *loc = locations[pick(locations.size())];
                copy->removeLocation(loc);
                model.erase(loc);
                result = copy;
                break;
            }
        }
        history.push_back(result);
        models.push_back(model);
        // No operation may change an earlier snapshot.
        for (size_t i = 0; i < history.size(); i++) expectMatches(history[i], models[i]);
        if (HasFailure()) FAIL() << "mismatch after step " << step;
    }

    for (size_t i = 0; i < history.size(); i++)
        for (size_t j = 0; j < history.size(); j++)
            EXPECT_EQ(*history[i] == *history[j], models[i] == models[j]) << i << " " << j;
}

}  // namespace P4::Test
