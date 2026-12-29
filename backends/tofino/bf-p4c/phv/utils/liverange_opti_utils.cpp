/**
 * Copyright (C) 2024 Intel Corporation
 *
 * Licensed under the Apache License, Version 2.0 (the "License"); you may not
 * use this file except in compliance with the License.  You may obtain a copy
 * of the License at
 *
 * http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software distributed
 * under the License is distributed on an "AS IS" BASIS, WITHOUT WARRANTIES OR
 * CONDITIONS OF ANY KIND, either express or implied.  See the License for the
 * specific language governing permissions and limitations under the License.
 *
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include "backends/tofino/bf-p4c/phv/utils/liverange_opti_utils.h"

#include "backends/tofino/bf-p4c/phv/utils/utils.h"
#include "ir/ir.h"

/// @returns true if any of the dominator units in @doms is a parser node.
bool hasParserUse(const PHV::UnitSet &doms) {
    for (const auto *u : doms)
        if (u->is<IR::BFN::Parser>() || u->is<IR::BFN::ParserState>() ||
            u->is<IR::BFN::GhostParser>())
            return true;
    return false;
}

namespace {
bool canReach(const FlowGraph &fg, const IR::MAU::Table *from, const IR::MAU::Table *to,
              const PHV::Transaction *alloc) {
    if (fg.can_reach(from, to)) return true;
    if (!alloc) return false;
    const auto &edges = alloc->getARAedges();
    const auto it = edges.find(from->thread());
    if (it == edges.end()) return false;

    // A path can alternate between the original graph and ARA edges. Use the cached
    // reachability of the original graph between successive ARA edges.
    // ordered_set visits newly appended tables once, even if an edge closes a cycle.
    ordered_set<const IR::MAU::Table *> worklist{from};
    for (const auto *table : worklist) {
        for (const auto &[src, destinations] : it->second) {
            if (table != src && !fg.can_reach(table, src)) continue;
            for (const auto *dst : destinations) {
                if (dst == to || fg.can_reach(dst, to)) return true;
                worklist.insert(dst);
            }
        }
    }
    return false;
}
}  // namespace

ordered_set<std::pair<const IR::BFN::Unit *, const IR::BFN::Unit *>> canFUnitsReachGUnits(
    const PHV::UnitSet &f_units, const PHV::UnitSet &g_units,
    const ordered_map<gress_t, FlowGraph> &flowGraph, const PHV::Transaction *alloc) {
    ordered_set<std::pair<const IR::BFN::Unit *, const IR::BFN::Unit *>> rv;
    std::optional<gress_t> gress = std::nullopt;
    for (const auto *u1 : f_units) {
        bool deparser1 = u1->is<IR::BFN::Deparser>();
        bool table1 = u1->is<IR::MAU::Table>();
        if (!gress) gress = u1->thread();
        if (hasParserUse({u1})) {
            LOG4("\t\t\tParser defuse " << DBPrint::Brief << u1 << " can reach all g units.");
            for (const auto *u2 : g_units) rv.insert(std::make_pair(u1, u2));
            continue;
        }
        const auto *t1 = table1 ? u1->to<IR::MAU::Table>() : nullptr;
        BUG_CHECK(flowGraph.count(*gress), "Flow graph not found for %1%", *gress);
        const FlowGraph &fg = flowGraph.at(*gress);
        for (const auto *u2 : g_units) {
            // Units of different gresses cannot reach each other.
            if (gress)
                if (u2->thread() != *gress) return rv;
            bool deparser2 = u2->is<IR::BFN::Deparser>();
            // If f was used in a deparser and g was not in the deparser, then f cannot reach g.
            if (deparser1) {
                if (deparser2) {
                    LOG4("\t\t\tBoth units are deparser. Can reach.");
                    rv.insert(std::make_pair(u1, u2));
                } else {
                    LOG4("\t\t\t" << DBPrint::Brief << u1 << " cannot reach " << DBPrint::Brief
                                  << u2);
                }
                continue;
            }
            // Deparser/table use for f_unit cannot reach parser use for g_unit.
            if (table1 && hasParserUse({u2})) {
                LOG4("\t\t\t" << DBPrint::Brief << u1 << " cannot reach " << DBPrint::Brief << u2);
                continue;
            }
            // Deparser use for g can be reached by every unit's use in f.
            if (deparser2) {
                rv.insert(std::make_pair(u1, u2));
                LOG4("\t\t\t" << DBPrint::Brief << u1 << " can reach " << DBPrint::Brief << u2);
                continue;
            }

            if (!u2->is<IR::MAU::Table>())
                BUG("Non-parser, non-deparser, non-table defuse unit found.");
            const auto *t2 = u2->to<IR::MAU::Table>();
            // t2 cannot be nullptr due it being a bug if it is
            // Check if t1 exists
            if (t1 != nullptr) {
                if (canReach(fg, t1, t2, alloc)) {
                    LOG4("\t\t\t" << t1->name << " can reach " << t2->name);
                    rv.insert(std::make_pair(u1, u2));
                } else {
                    LOG4("\t\t\t" << t1->name << " cannot reach " << t2->name);
                }
                // t1 does not exist (u1 is not a table)
            } else {
                LOG4("\t\t\t" << DBPrint::Brief << u1 << "is not a table and cannot reach "
                              << t2->name);
            }
        }
    }
    return rv;
}

/// Trim the set of dominators by removing nodes that are dominated by other dominator nodes
/// already in the set.
void getTrimmedDominators(PHV::UnitSet &candidates, const BuildDominatorTree &domTree) {
    // By definition of dominators, all candidates are tables.
    std::unordered_set<const IR::BFN::Unit *> dominatedNodes;
    for (const auto *u1 : candidates) {
        if (hasParserUse({u1})) continue;
        bool table1 = u1->is<IR::MAU::Table>();
        const auto *t1 = table1 ? u1->to<IR::MAU::Table>() : nullptr;
        for (const auto *u2 : candidates) {
            if (u1 == u2) continue;
            LOG5("\t\t\tDoes " << DBPrint::Brief << u1 << " dominate " << DBPrint::Brief << u2
                               << " ?");
            if (hasParserUse({u2})) continue;
            bool table2 = u2->is<IR::MAU::Table>();
            const auto *t2 = table2 ? u2->to<IR::MAU::Table>() : nullptr;
            // If u1 dominates u2, only consider u1. So, mark u2 for deletion.
            if (domTree.strictlyDominates(t1, t2)) {
                dominatedNodes.insert(u2);
                LOG5("\t\t\t   YES!");
            } else {
                LOG5("\t\t\t   NO!");
            }
        }
    }
    for (const auto *u : dominatedNodes) {
        candidates.erase(u);
    }
}

void addARAEdges(const PHV::UnitSet &g_units, const PHV::UnitSet &f_units,
                 const PHV::Transaction &transact, bool &canUseAra) {
    // Set of table pairs that will be connected through new control flow edges
    ordered_set<std::pair<const IR::BFN::Unit *, const IR::BFN::Unit *>> new_edges;
    gress_t grs = INGRESS;

    // Collect unit pairs for new control flow edges
    for (auto *g_u : g_units) {
        if (!g_u->is<IR::MAU::Table>()) continue;

        for (auto *f_u : f_units) {
            if (!f_u->is<IR::MAU::Table>()) continue;
            // If fields used in the same unit init should not be done with ARA
            if (f_u == g_u) {
                canUseAra = false;
                LOG5("\t  turn-off canUseAra");
                break;
            }

            BUG_CHECK(g_u->thread() == f_u->thread(),
                      "Attempting to overlay fields of different gress");

            grs = f_u->thread();
            new_edges.insert(std::make_pair(g_u, f_u));
        }

        if (!canUseAra) {
            new_edges.clear();
            break;
        }
    }

    // Update Transaction's ARA control-flow edges
    for (const auto &u_pair : new_edges) {
        const IR::MAU::Table *g_t = u_pair.first->to<IR::MAU::Table>();
        const IR::MAU::Table *f_t = u_pair.second->to<IR::MAU::Table>();

        // Adding new ARA flow edges
        // *TODO*  Identify dominated tables to skip addition of control flow edges
        transact.addARAedge(grs, g_t, f_t);
        LOG5("\tAdding ARA edge to transaction ( " << grs << "): " << g_t->name << " --> "
                                                   << f_t->name);
    }
}
