/*
 * Copyright 2020 MNK Labs & Consulting
 * SPDX-FileCopyrightText: 2020 MNK Labs & Consulting
 *
 * SPDX-License-Identifier: Apache-2.0
 */
#ifndef MIDEND_REPLACESELECTRANGE_H_
#define MIDEND_REPLACESELECTRANGE_H_

#include <vector>

#include "ir/ir.h"

namespace P4 {

/**
  Replace range keysets in parser selects with equivalent mask keysets.
  */
class ReplaceSelectRange : public Transform {
 public:
    // number of new cases generated for ternary operations due to a range
    // Each case is a key set expression.
    const unsigned MAX_CASES;
    explicit ReplaceSelectRange(unsigned max = 100) : MAX_CASES(max) {
        setName("DoReplaceSelectRange");
    }

    const IR::Node *postorder(IR::SelectCase *p) override;

    std::vector<const IR::Mask *> *rangeToMasks(const IR::Range *);
    std::vector<IR::Vector<IR::Expression>> cartesianAppend(
        const std::vector<IR::Vector<IR::Expression>> &vecs,
        const std::vector<const IR::Mask *> &masks);
    std::vector<IR::Vector<IR::Expression>> cartesianAppend(
        const std::vector<IR::Vector<IR::Expression>> &vecs, const IR::Expression *e);
};

}  // namespace P4

#endif /* MIDEND_REPLACESELECTRANGE_H_ */
