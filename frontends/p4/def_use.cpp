// Copyright 2016 VMware, Inc.
// SPDX-FileCopyrightText: 2016 VMware, Inc.
//
// SPDX-License-Identifier: Apache-2.0

#include "def_use.h"

#include <algorithm>

#include "absl/strings/str_cat.h"
#include "frontends/p4/methodInstance.h"
#include "frontends/p4/tableApply.h"
#include "lib/ordered_set.h"
#include "parserCallGraph.h"

namespace P4 {

using namespace literals;

// internal name for header valid bit; used only locally
const cstring StorageFactory::validFieldName = "$valid"_cs;
const LocationSet *LocationSet::empty = new LocationSet();
ProgramPoint ProgramPoint::beforeStart;

#ifdef DEBUG_LOCATION_IDS
unsigned StorageLocation::crtid = 0;
#endif

template <class T>
T *StorageFactory::construct(const IR::Type *type, cstring name) const {
    return storageLocations.emplace_back(new T(type, name)).get()->template to<T>();
}

BaseLocation *StorageFactory::constructBase(const IR::Type *type, cstring name) const {
    auto *result = construct<BaseLocation>(type, name);
    result->denseIndex = baseLocationCount++;
    return result;
}

StorageLocation *StorageFactory::create(const IR::Type *type, cstring name) const {
    if (type->is<IR::Type_Bits>() || type->is<IR::Type_Boolean>() || type->is<IR::Type_Varbits>() ||
        type->is<IR::Type_Enum>() || type->is<IR::Type_SerEnum>() || type->is<IR::Type_Error>() ||
        // Since we don't have any operations except assignment for a
        // type described by a type variable, we treat is as a base type.
        type->is<IR::Type_Var>() ||
        // Also for newtype
        type->is<IR::Type_Newtype>())
        return constructBase(type, name);

    if (auto bl = type->to<IR::Type_BaseList>()) {
        // A tuple with no fields is treated like a base location.
        // The other tuples are treated as a collection of their
        // fields.  We need to treat the empty tuple specially because
        // otherwise, since there are no fields, assignments like t =
        // {} would be treated as doing nothing.  However, these
        // assignments do something: they intialize the value
        // (although it's not clear what an uninitialized value of
        // type empty tuple could be).
        if (bl->getSize() == 0) return constructBase(type, name);

        // Tuple and List
        auto *result = construct<TupleLocation>(type, name);
        size_t index = 0;
        for (const auto *t : bl->components) {
            cstring fieldName = absl::StrCat(name, "[", index, "]");
            auto *sl = create(t, fieldName);
            result->createElement(index, sl);
            index++;
        }
        return result;
    }

    if (auto st = type->to<IR::Type_StructLike>()) {
        if (st->is<IR::Type_Struct>() && st->fields.size() == 0)
            // See the comment above about empty tuples
            return constructBase(type, name);
        auto *result = construct<StructLocation>(type, name);

        // For header unions we will model all of the valid fields
        // for all components as a single shared field.  The
        // reason is that updating one of may change all of the
        // other ones.
        StorageLocation *globalValid = nullptr;
        if (type->is<IR::Type_HeaderUnion>())
            globalValid = create(IR::Type_Boolean::get(), name + "." + validFieldName);

        for (auto f : st->fields) {
            cstring fieldName = name + "." + f->name;
            auto sl = create(f->type, fieldName);
            if (globalValid != nullptr)
                sl->as<StructLocation>().replaceField(fieldName + "." + validFieldName,
                                                      globalValid);
            result->createField(f->name.name, sl);
        }
        if (st->is<IR::Type_Header>()) {
            auto valid = create(IR::Type_Boolean::get(), name + "." + validFieldName);
            result->createField(validFieldName, valid);
        }
        return result;
    } else if (auto st = type->to<IR::Type_Array>()) {
        auto *result = construct<ArrayLocation>(st, name);
        for (unsigned i = 0; i < st->getSize(); i++) {
            auto *sl = create(st->elementType, absl::StrCat(name, "[", i, "]"));
            result->createElement(i, sl);
        }
        result->setLastIndexField(
            create(IR::Type_Bits::get(32), absl::StrCat(name, ".", indexFieldName)));
        return result;
    }

    return nullptr;
}

LocationSet StorageLocation::removeHeaders() const {
    LocationSet result;
    removeHeaders(&result);
    return result;
}

void BaseLocation::removeHeaders(LocationSet *result) const { result->add(this); }

void IndexedLocation::removeHeaders(LocationSet *result) const {
    for (const auto &f : elements) f->removeHeaders(result);
}

void WithFieldsLocation::removeHeaders(LocationSet *result) const {
    if (!type->is<IR::Type_Struct>()) return;
    for (const auto &f : fieldLocations) f.second->removeHeaders(result);
}

void StructLocation::addValidBits(LocationSet *result) const {
    if (type->is<IR::Type_Header>()) {
        addField(StorageFactory::validFieldName, result);
    } else {
        for (const auto &f : fields()) f->addValidBits(result);
    }
}

void StructLocation::addLastIndexField(LocationSet *result) const {
    for (const auto &f : fields()) f->addLastIndexField(result);
}

void WithFieldsLocation::addField(cstring field, LocationSet *addTo) const {
    const auto *f = ::P4::get(fieldLocations, field);
    CHECK_NULL(f);
    addTo->add(f);
}

void ArrayLocation::addValidBits(LocationSet *result) const {
    for (const auto *e : *this) e->addValidBits(result);
}

void ArrayLocation::addLastIndexField(LocationSet *result) const {
    result->add(getLastIndexField());
}

void IndexedLocation::addElement(unsigned index, LocationSet *result) const {
    BUG_CHECK(index < elements.size(), "%1%: out of bounds index", index);
    result->add(elements.at(index));
}

LocationSet StorageLocation::getValidBits() const {
    LocationSet result;
    addValidBits(&result);
    return result;
}

LocationSet StorageLocation::getLastIndexField() const {
    LocationSet result;
    addLastIndexField(&result);
    return result;
}

const LocationSet *LocationSet::join(const LocationSet *other) const {
    CHECK_NULL(other);
    if (this == LocationSet::empty) return other;
    if (other == LocationSet::empty) return this;
    auto result = new LocationSet(locations);
    for (auto e : other->locations) result->add(e);
    return result;
}

const LocationSet *LocationSet::getArrayLastIndex() const {
    auto *result = new LocationSet();
    for (const auto *l : locations) {
        if (const auto *array = l->to<ArrayLocation>()) {
            result->add(array->getLastIndexField());
        }
    }
    return result;
}

const LocationSet *LocationSet::getField(cstring field) const {
    auto *result = new LocationSet();
    for (const auto *l : locations) {
        if (const auto *strct = l->to<StructLocation>()) {
            if (field == StorageFactory::validFieldName && strct->isHeaderUnion()) {
                // special handling for union.isValid()
                for (const auto *f : strct->fields()) {
                    f->to<StructLocation>()->addField(field, result);
                }
            } else {
                strct->addField(field, result);
            }
        } else if (const auto *array = l->to<ArrayLocation>()) {
            for (const auto *f : *array) {
                if (field == IR::Type_Array::next || field == IR::Type_Array::last) {
                    result->add(f);
                } else {
                    f->to<StructLocation>()->addField(field, result);
                }
            }
        }
    }
    return result;
}

const LocationSet *LocationSet::getValidField() const {
    return getField(StorageFactory::validFieldName);
}

const LocationSet *LocationSet::getIndex(unsigned index) const {
    auto result = new LocationSet();
    for (auto l : locations) {
        auto array = l->to<IndexedLocation>();
        array->addElement(index, result);
    }
    return result;
}

const LocationSet *LocationSet::allElements() const {
    auto result = new LocationSet();
    for (auto l : locations) {
        auto array = l->to<ArrayLocation>();
        for (auto e : *array) result->add(e);
    }
    return result;
}

const LocationSet *LocationSet::canonicalize() const {
    LocationSet *result = new LocationSet();
    for (auto e : locations) result->addCanonical(e);
    return result;
}

void LocationSet::addCanonical(const StorageLocation *location) {
    if (location->is<BaseLocation>()) {
        add(location);
    } else if (auto wfl = location->to<WithFieldsLocation>()) {
        for (auto f : wfl->fields()) addCanonical(f);
    } else if (auto a = location->to<IndexedLocation>()) {
        for (auto e : *a) addCanonical(e);
    } else {
        BUG("unexpected location");
    }
}

bool LocationSet::overlaps(const LocationSet *other) const {
    for (auto s : locations) {
        if (other->locations.find(s) != other->locations.end()) return true;
    }
    return false;
}

bool LocationSet::operator==(const LocationSet &other) const {
    auto it = other.begin();
    for (auto s : locations) {
        if (it == other.end() || *it != s) return false;
        ++it;
    }
    return it == other.end();
}

ProgramPoint::ProgramPoint(const ProgramPoint &context, const IR::Node *node) {
    assign(context, node);
}

void ProgramPoint::assign(const ProgramPoint &context, const IR::Node *node) {
    stack.assign(context.stack.begin(), context.stack.end());
    stack.push_back(node);
}

bool ProgramPoint::operator==(const ProgramPoint &other) const {
    if (stack.size() != other.stack.size()) return false;
    for (unsigned i = 0; i < stack.size(); i++)
        if (stack.at(i) != other.stack.at(i)) return false;
    return true;
}

std::size_t ProgramPoint::hash() const { return Util::hash_range(stack.begin(), stack.end()); }

void ProgramPoints::add(const ProgramPoints *from) {
    points.insert(from->points.begin(), from->points.end());
}

// Take the union of the current object with another.  A new ProgramPoints
// will be allocated if necessary, but in the case where one of the two
// ProgramPoints is a subset of the other, the latter will itself be returned.
const ProgramPoints *ProgramPoints::merge(const ProgramPoints *with) const {
    if (with == this) {
        // Notice the case where the two are identical and exit early to avoid
        // the iteration.
        return this;
    } else {
        // Iterate over the (weakly) smaller of the two.
        ProgramPoints *result = nullptr;
        const ProgramPoints *larger = this, *smaller = with;
        if (size() < with->size()) std::swap(larger, smaller);
        for (auto pp : smaller->points) {
            if (!larger->points.count(pp)) {
                if (!result) result = new ProgramPoints(larger->points);
                result->points.insert(pp);
            }
        }
        return result ? result : larger;
    }
}

bool ProgramPoints::operator==(const ProgramPoints &other) const {
    if (points.size() != other.points.size()) return false;
    for (auto p : points)
        if (other.points.find(p) == other.points.end()) return false;
    return true;
}

const Definitions::Slot *Definitions::findSlot(const BaseLocation *location) const {
    CHECK_NULL(location);
    const Chunk *chunk = chunkAt(chunkIndex(location));
    if (chunk == nullptr) return nullptr;
    const Slot &slot = chunk->slots[slotIndex(location)];
    if (slot.location == nullptr) return nullptr;
    BUG_CHECK(slot.location == location, "%1%: location from another StorageFactory", location);
    return &slot;
}

Definitions::Chunk &Definitions::mutableChunk(const BaseLocation *location) {
    if (!storage)
        storage = std::make_shared<Storage>();
    else if (storage.use_count() > 1)
        storage = std::make_shared<Storage>(*storage);  // copies chunk pointers only

    const size_t index = chunkIndex(location);
    if (index >= storage->chunks.size()) storage->chunks.resize(index + 1);
    auto &chunk = storage->chunks[index];
    if (!chunk)
        chunk = std::make_shared<Chunk>();
    else if (chunk.use_count() > 1)
        chunk = std::make_shared<Chunk>(*chunk);
    return *chunk;
}

void Definitions::setPoints(const BaseLocation *location, const ProgramPoints *points) {
    CHECK_NULL(location);
    CHECK_NULL(points);
    Chunk &chunk = mutableChunk(location);
    Slot &slot = chunk.slots[slotIndex(location)];
    if (slot.location == nullptr) {
        ++chunk.size;
        ++storage->size;
    } else {
        BUG_CHECK(slot.location == location, "%1%: location from another StorageFactory", location);
    }
    slot = {location, points};
}

// Joins two chunks holding the same range of locations.  Returns one of the inputs when the
// result equals it, so that unchanged chunks stay shared.
std::shared_ptr<Definitions::Chunk> Definitions::joinChunks(const std::shared_ptr<Chunk> &left,
                                                            const std::shared_ptr<Chunk> &right) {
    Chunk joined;
    bool sameAsLeft = true;
    bool sameAsRight = true;
    for (unsigned i = 0; i < CHUNK_SIZE; ++i) {
        const Slot &l = left->slots[i];
        const Slot &r = right->slots[i];
        Slot &j = joined.slots[i];
        if (r.location == nullptr) {
            j = l;
        } else if (l.location == nullptr) {
            j = r;
        } else {
            BUG_CHECK(l.location == r.location, "%1%: location from another StorageFactory",
                      l.location);
            j = {l.location, l.points->merge(r.points)};
        }
        if (j.location != nullptr) ++joined.size;
        sameAsLeft &= j.points == l.points;
        sameAsRight &= j.points == r.points;
    }
    if (sameAsLeft) return left;
    if (sameAsRight) return right;
    return std::make_shared<Chunk>(joined);
}

Definitions *Definitions::joinDefinitions(const Definitions *other) const {
    auto *result = new Definitions();
    result->unreachable = unreachable && other->unreachable;
    if (storage == other->storage || other->empty()) {
        result->storage = storage;
        return result;
    }
    if (empty()) {
        result->storage = other->storage;
        return result;
    }

    // The result usually equals one of the inputs (e.g. at a loop fixpoint), so new storage is
    // allocated only once the result is known to differ from both.  Until then, the chunks
    // joined so far are those of an input that is still equal to the result.
    static const std::shared_ptr<Chunk> NO_CHUNK;
    const auto &left = storage->chunks;
    const auto &right = other->storage->chunks;
    const size_t chunks = std::max(left.size(), right.size());
    std::shared_ptr<Storage> joined;
    bool sameAsLeft = true;
    bool sameAsRight = true;
    for (size_t i = 0; i < chunks; ++i) {
        const auto &l = i < left.size() ? left[i] : NO_CHUNK;
        const auto &r = i < right.size() ? right[i] : NO_CHUNK;
        std::shared_ptr<Chunk> j;
        if (l == r || !r)
            j = l;
        else if (!l)
            j = r;
        else
            j = joinChunks(l, r);
        const bool stillLeft = sameAsLeft && j == l;
        const bool stillRight = sameAsRight && j == r;
        if (!joined && !stillLeft && !stillRight) {
            const auto &equal = sameAsLeft ? left : right;  // equals the result before i
            joined = std::make_shared<Storage>();
            joined->chunks.reserve(chunks);
            for (size_t k = 0; k < i; ++k) {
                joined->chunks.push_back(k < equal.size() ? equal[k] : NO_CHUNK);
                if (joined->chunks.back()) joined->size += joined->chunks.back()->size;
            }
        }
        sameAsLeft = stillLeft;
        sameAsRight = stillRight;
        if (joined) {
            if (j) joined->size += j->size;
            joined->chunks.push_back(std::move(j));
        }
    }
    if (sameAsLeft)
        result->storage = storage;
    else if (sameAsRight)
        result->storage = other->storage;
    else
        result->storage = std::move(joined);
    return result;
}

void Definitions::setDefinition(const StorageLocation *location, const ProgramPoints *point) {
    LocationSet locset(location);
    setDefinition(locset, point);
}

void Definitions::setDefinition(const LocationSet &locations, const ProgramPoints *point) {
    for (const auto *sl : locations.canonical()) setPoints(sl->checkedTo<BaseLocation>(), point);
}

void Definitions::removeLocation(const StorageLocation *location) {
    LocationSet locset(location);
    for (const auto *sl : locset.canonical()) {
        const auto *bl = sl->checkedTo<BaseLocation>();
        if (findSlot(bl) == nullptr) continue;
        Chunk &chunk = mutableChunk(bl);
        chunk.slots[slotIndex(bl)] = Slot();
        --storage->size;
        // Keep the invariant that a Storage holds no empty chunks.
        if (--chunk.size == 0) storage->chunks[chunkIndex(bl)].reset();
    }
}

const ProgramPoints *Definitions::getPoints(const LocationSet &locations) const {
    ProgramPoints *result = new ProgramPoints();
    for (const auto *sl : locations.canonical()) {
        const auto *points = getPoints(sl->to<BaseLocation>());
        result->add(points);
    }
    return result;
}

Definitions *Definitions::writes(ProgramPoint point, const LocationSet &locations) const {
    auto *result = new Definitions(*this);
    const ProgramPoints *points = nullptr;  // allocated only if something is written
    for (const auto *location : locations.canonical()) {
        if (points == nullptr) points = new ProgramPoints(point);
        result->setPoints(location->checkedTo<BaseLocation>(), points);
    }
    return result;
}

bool Definitions::operator==(const Definitions &other) const {
    if (storage == other.storage) return true;
    if (size() != other.size()) return false;
    if (empty()) return true;
    const size_t chunks = std::max(storage->chunks.size(), other.storage->chunks.size());
    for (size_t i = 0; i < chunks; ++i) {
        const Chunk *mine = chunkAt(i);
        const Chunk *theirs = other.chunkAt(i);
        if (mine == theirs) continue;
        // Chunks in a Storage are never empty, so a missing chunk means a difference.
        if (mine == nullptr || theirs == nullptr) return false;
        for (unsigned j = 0; j < CHUNK_SIZE; ++j) {
            const Slot &a = mine->slots[j];
            const Slot &b = theirs->slots[j];
            if (a.location != b.location) return false;
            if (a.points != b.points && !(*a.points == *b.points)) return false;
        }
    }
    return true;
}

void Definitions::dbprint(std::ostream &out) const {
    if (unreachable) out << "  Unreachable" << Log::endl;
    if (empty()) {
        out << "  Empty definitions";
        return;
    }
    bool first = true;
    for (const auto &chunk : storage->chunks) {
        if (!chunk) continue;
        for (const Slot &slot : chunk->slots) {
            if (slot.location == nullptr) continue;
            if (!first) out << Log::endl;
            out << "  " << *slot.location << "=>" << *slot.points;
            first = false;
        }
    }
}

//////////////////////////////////////////////////////////////////////////////////////////////
// ComputeWriteSet implementation

int ComputeWriteSet::nest_count = 0;

// This assumes that all variable declarations have been pushed to the top.
// We could remove this constraint if we also scanned variable declaration initializers.
void ComputeWriteSet::enterScope(const IR::ParameterList *parameters,
                                 const IR::IndexedVector<IR::Declaration> *locals,
                                 ProgramPoint entryPoint, bool clear) {
    Definitions *defs = nullptr;
    if (!clear) defs = currentDefinitions;
    if (defs == nullptr) defs = new Definitions();

    auto startPoints = new ProgramPoints(entryPoint);
    auto uninit = new ProgramPoints(ProgramPoint::beforeStart);

    if (parameters != nullptr) {
        for (auto p : parameters->parameters) {
            const StorageLocation *loc = allDefinitions->getOrAddStorage(p);
            if (loc == nullptr) continue;
            if (p->direction == IR::Direction::In || p->direction == IR::Direction::InOut ||
                p->direction == IR::Direction::None)
                defs->setDefinition(loc, startPoints);
            else if (p->direction == IR::Direction::Out)
                defs->setDefinition(loc, uninit);
            defs->setDefinition(loc->getValidBits(), startPoints);
            defs->setDefinition(loc->getLastIndexField(), startPoints);
        }
    }
    if (locals != nullptr) {
        for (auto d : *locals) {
            if (d->is<IR::Declaration_Variable>()) {
                if (const StorageLocation *loc = allDefinitions->getOrAddStorage(d)) {
                    defs->setDefinition(loc, uninit);
                    defs->setDefinition(loc->getValidBits(), startPoints);
                    defs->setDefinition(loc->getLastIndexField(), startPoints);
                }
            }
        }
    }
    allDefinitions->setDefinitionsAt(entryPoint, defs, true);
    currentDefinitions = defs;
    if (LOGGING(5))
        LOG5("CWS Entered scope " << entryPoint << " definitions are " << Log::endl << defs);
    else
        LOG3("CWS Entered scope " << entryPoint << " with " << defs->size() << " definitions");
}

void ComputeWriteSet::exitScope(const IR::ParameterList *parameters,
                                const IR::IndexedVector<IR::Declaration> *locals,
                                ProgramPoint exitPoint) {
    LOG5("CWS Exited scope " << exitPoint);
    currentDefinitions = currentDefinitions->cloneDefinitions();
    if (parameters != nullptr) {
        for (auto p : parameters->parameters) {
            const StorageLocation *loc = allDefinitions->getStorage(p);
            if (loc != nullptr) {
                LOG5("Removing location " << loc);
                currentDefinitions->removeLocation(loc);
            }
        }
    }
    if (locals != nullptr) {
        for (auto d : *locals) {
            if (d->is<IR::Declaration_Variable>()) {
                const StorageLocation *loc = allDefinitions->getStorage(d);
                if (loc != nullptr) {
                    LOG5("Removing location " << loc);
                    currentDefinitions->removeLocation(loc);
                }
            }
        }
    }
}

Definitions *ComputeWriteSet::getDefinitionsAfter(const IR::ParserState *state) {
    ProgramPoint last;
    if (state->components.size() == 0)
        last = ProgramPoint(state);
    else
        last = ProgramPoint(ProgramPoint(state), state->components.back());
    return allDefinitions->getDefinitions(last);
}

// if node is nullptr, use getOriginal().
ProgramPoint ComputeWriteSet::getProgramPoint(const IR::Node *node) const {
    if (node == nullptr) {
        node = getOriginal<IR::Statement>();
        CHECK_NULL(node);
    }
    return ProgramPoint(callingContext, node);
}

// set the currentDefinitions after executing node
bool ComputeWriteSet::setDefinitions(Definitions *defs, const IR::Node *node, bool overwrite) {
    CHECK_NULL(defs);
    currentDefinitions = defs;
    auto point = getProgramPoint(node);
    // Since parsers allow revisiting states multiple times, we allow
    // overwriting always in parser states.  In this case we actually expect
    // that the definitions are monotonically increasing.
    if (isInContext<IR::ParserState>()) overwrite = true;
    // Loop bodies get visited repeatedly until a fixed point, so we likewise
    // expect monotonically increasing write sets.
    if (continueDefinitions != nullptr) overwrite = true;  // in a loop
    allDefinitions->setDefinitionsAt(point, currentDefinitions, overwrite);
    if (LOGGING(5))
        LOG5("CWS Definitions at " << point << " are " << Log::endl << defs);
    else
        LOG3("CWS " << defs->size() << " definitions at " << point);
    return false;  // always returns false
}

////////////////////////////
//// visitor implementation

/// For expressions we maintain the write-set in the writes std::map

bool ComputeWriteSet::preorder(const IR::Expression *expression) {
    expressionWrites(expression, LocationSet::empty);
    return false;
}

bool ComputeWriteSet::preorder(const IR::DefaultExpression *expression) {
    expressionWrites(expression, LocationSet::empty);
    return false;
}

bool ComputeWriteSet::preorder(const IR::InvalidHeader *expression) {
    expressionWrites(expression, LocationSet::empty);
    return false;
}

bool ComputeWriteSet::preorder(const IR::InvalidHeaderUnion *expression) {
    expressionWrites(expression, LocationSet::empty);
    return false;
}

bool ComputeWriteSet::preorder(const IR::StructExpression *expression) {
    expressionWrites(expression, LocationSet::empty);
    return false;
}

bool ComputeWriteSet::preorder(const IR::ArrayExpression *expression) {
    expressionWrites(expression, LocationSet::empty);
    return false;
}

bool ComputeWriteSet::preorder(const IR::P4ListExpression *expression) {
    expressionWrites(expression, LocationSet::empty);
    return false;
}

bool ComputeWriteSet::preorder(const IR::Literal *expression) {
    expressionWrites(expression, LocationSet::empty);
    return false;
}

bool ComputeWriteSet::preorder(const IR::AbstractSlice *expression) {
    visit(expression->e0);
    expressionWrites(expression, lhs ? getWrites(expression->e0) : LocationSet::empty);
    return false;
}

bool ComputeWriteSet::preorder(const IR::TypeNameExpression *expression) {
    expressionWrites(expression, LocationSet::empty);
    return false;
}

bool ComputeWriteSet::preorder(const IR::PathExpression *expression) {
    if (!lhs) {
        expressionWrites(expression, LocationSet::empty);
        return false;
    }
    auto decl = refMap->getDeclaration(expression->path, true);
    auto storage = allDefinitions->getStorage(decl);
    const LocationSet *result = storage ? new LocationSet(storage) : LocationSet::empty;
    expressionWrites(expression, result);
    return false;
}

bool ComputeWriteSet::preorder(const IR::Member *expression) {
    visit(expression->expr);
    if (!lhs) {
        expressionWrites(expression, LocationSet::empty);
        return false;
    }
    auto type = typeMap->getType(expression, true);
    if (type->is<IR::Type_Method>()) return false;
    if (TableApplySolver::isHit(expression, refMap, typeMap) ||
        TableApplySolver::isMiss(expression, refMap, typeMap) ||
        TableApplySolver::isActionRun(expression, refMap, typeMap))
        return false;
    auto storage = getWrites(expression->expr);

    auto basetype = typeMap->getType(expression->expr, true);
    if (basetype->is<IR::Type_Array>()) {
        if (expression->member.name == IR::Type_Array::next ||
            expression->member.name == IR::Type_Array::last) {
            expressionWrites(expression, storage);
            return false;
        } else if (expression->member.name == IR::Type_Array::lastIndex) {
            expressionWrites(expression, LocationSet::empty);
            return false;
        }
    }

    auto fields = storage->getField(expression->member);
    expressionWrites(expression, fields);
    return false;
}

bool ComputeWriteSet::preorder(const IR::ArrayIndex *expression) {
    visit(expression->left);
    auto save = lhs;
    lhs = false;
    visit(expression->right);
    lhs = save;
    auto storage = getWrites(expression->left);
    if (expression->right->is<IR::Constant>()) {
        if (!lhs) {
            expressionWrites(expression, LocationSet::empty);
        } else {
            auto cst = expression->right->to<IR::Constant>();
            auto index = cst->asInt();
            auto result = storage->getIndex(index);
            expressionWrites(expression, result);
        }
    } else {
        expressionWrites(expression, storage->allElements());
    }
    return false;
}

bool ComputeWriteSet::preorder(const IR::Operation_Binary *expression) {
    visit(expression->left);
    visit(expression->right);
    auto l = getWrites(expression->left);
    auto r = getWrites(expression->right);
    auto result = l->join(r);
    expressionWrites(expression, result);
    return false;
}

bool ComputeWriteSet::preorder(const IR::Mux *expression) {
    visit(expression->e0);
    visit(expression->e1);
    visit(expression->e2);
    auto e0 = getWrites(expression->e0);
    auto e1 = getWrites(expression->e1);
    auto e2 = getWrites(expression->e2);
    auto result = e0->join(e1)->join(e2);
    expressionWrites(expression, result);
    return false;
}

bool ComputeWriteSet::preorder(const IR::SelectExpression *expression) {
    BUG_CHECK(!lhs, "%1%: unexpected in lhs", expression);
    visit(expression->select);
    visit(&expression->selectCases);
    auto l = getWrites(expression->select);
    const loc_t *selectCasesLoc = getLoc(&expression->selectCases, getChildContext());
    for (auto *c : expression->selectCases) {
        const loc_t *selectCaseLoc = getLoc(c, selectCasesLoc);
        auto s = getWrites(c->keyset, selectCaseLoc);
        l = l->join(s);
    }
    expressionWrites(expression, l);
    return false;
}

bool ComputeWriteSet::preorder(const IR::ListExpression *expression) {
    visit(expression->components, "components");
    auto l = LocationSet::empty;
    for (auto c : expression->components) {
        auto cl = getWrites(c);
        l = l->join(cl);
    }
    expressionWrites(expression, l);
    return false;
}

bool ComputeWriteSet::preorder(const IR::Operation_Unary *expression) {
    visit(expression->expr);
    auto result = getWrites(expression->expr);
    expressionWrites(expression, result);
    return false;
}

bool ComputeWriteSet::preorder(const IR::MethodCallExpression *expression) {
    LOG3("CWS Visiting " << dbp(expression));
    bool save = lhs;
    lhs = true;
    // The method call may modify the object, which is part of the method
    visit(expression->method);
    lhs = save;
    auto mi = MethodInstance::resolve(expression, refMap, typeMap);
    if (auto bim = mi->to<BuiltInMethod>()) {
        const loc_t *methodLoc = getLoc(expression->method, getChildContext());
        auto base = getWrites(bim->appliedTo, methodLoc);
        cstring name = bim->name.name;
        if (name == IR::Type_Header::setInvalid || name == IR::Type_Header::setValid) {
            // modifies only the valid field.
            // setInvalid may in fact write all fields, but
            // it will not really "define" them.
            auto v = base->getField(StorageFactory::validFieldName);
            expressionWrites(expression, v);
            return false;
        } else if (name == IR::Type_Array::push_front || name == IR::Type_Array::pop_front) {
            expressionWrites(expression, base);
            return false;
        } else {
            BUG_CHECK(name == IR::Type_Header::isValid, "%1%: unexpected method", bim->name);
            expressionWrites(expression, LocationSet::empty);
            return false;
        }
    }

    // Symbolically call some apply methods (actions and tables)
    std::vector<const IR::IDeclaration *> callees;
    if (mi->is<ActionCall>()) {
        auto action = mi->to<ActionCall>()->action;
        callees.push_back(action);
    } else if (mi->isApply()) {
        auto am = mi->to<ApplyMethod>();
        if (am->isTableApply()) {
            auto table = am->object->to<IR::P4Table>();
            callees.push_back(table);
        }
    } else if (auto em = mi->to<ExternMethod>()) {
        // symbolically call all the methods that might be called via this extern method
        callees = em->mayCall();
    }
    if (!callees.empty()) {
        Log::TempIndent indent;
        LOG3("Analyzing callees of " << expression << DBPrint::Brief << callees << DBPrint::Reset
                                     << indent);
        ProgramPoint pt(callingContext, expression);
        ComputeWriteSet cw(this, pt, currentDefinitions, cached_locs);
        cw.setCalledBy(this);
        for (auto c : callees) (void)c->getNode()->apply(cw);
        currentDefinitions = cw.currentDefinitions;
        exitDefinitions = exitDefinitions->joinDefinitions(cw.exitDefinitions);
        if (LOGGING(5))
            LOG5("Definitions after call of " << DBPrint::Brief << expression << ":" << Log::endl
                                              << currentDefinitions << DBPrint::Reset);
        else
            LOG3(currentDefinitions->size() << " definitions after call of " << DBPrint::Brief
                                            << expression << DBPrint::Reset);
    }

    auto result = LocationSet::empty;
    // For all methods out/inout arguments are written
    for (auto p : mi->substitution.getParametersInArgumentOrder()) {
        auto arg = mi->substitution.lookup(p);
        bool save = lhs;
        // pretend we are on the lhs
        lhs = true;
        visit(arg);
        lhs = save;
        if (p->direction == IR::Direction::Out || p->direction == IR::Direction::InOut) {
            const loc_t *argLoc = getLoc(arg, getChildContext());
            auto val = getWrites(arg->expression, argLoc);
            result = result->join(val);
        }
    }
    expressionWrites(expression, result);
    return false;
}

//////////////////////////
/// Statements and other control structures

void ComputeWriteSet::visitVirtualMethods(const IR::IndexedVector<IR::Declaration> &locals) {
    for (auto l : locals) {
        if (auto li = l->to<IR::Declaration_Instance>()) {
            if (li->initializer) {
                virtualMethod = true;
                // This is a blockStatement that contains all abstract method implementations
                visit(li->initializer);
                virtualMethod = false;
            }
        }
    }
}

std::size_t P4::loc_t::hash() const {
    if (!computedHash) {
        if (!parent)
            computedHash = Util::Hash{}(node->id);
        else
            computedHash = Util::Hash{}(node->id, parent->hash());
    }
    return computedHash;
}

// Returns program location of n, given the program location of n's direct parent.
// Use to get loc if n is indirect child (e.g. grandchild) of currently being visited node.
// In this case parentLoc is the loc of n's direct parent.
const P4::loc_t *ComputeWriteSet::getLoc(const IR::Node *n, const loc_t *parentLoc) {
    loc_t tmp{n, parentLoc};
    return &*cached_locs->insert(tmp).first;
}

// Returns program location given the context of the currently being visited node.
// Use to get loc of currently being visited node.
const P4::loc_t *ComputeWriteSet::getLoc(const Visitor::Context *ctxt) {
    if (!ctxt) return nullptr;
    loc_t tmp{ctxt->node, getLoc(ctxt->parent)};
    return &*cached_locs->insert(tmp).first;
}

// Returns program location of a child node n, given the context of the
// currently being visited node.
// Use to get loc if n is direct child of currently being visited node.
const P4::loc_t *ComputeWriteSet::getLoc(const IR::Node *n, const Visitor::Context *ctxt) {
    for (auto *p = ctxt; p; p = p->parent)
        if (p->node == n) return getLoc(p);
    auto rv = getLoc(ctxt);
    loc_t tmp{n, rv};
    return &*cached_locs->insert(tmp).first;
}

// Symbolic execution of the parser
bool ComputeWriteSet::preorder(const IR::P4Parser *parser) {
    LOG3("CWS Visiting " << dbp(parser));
    auto startState = parser->getDeclByName(IR::ParserState::start)->to<IR::ParserState>();
    auto startPoint = ProgramPoint(startState);
    enterScope(parser->getApplyParameters(), &parser->parserLocals, startPoint);
    visitVirtualMethods(parser->parserLocals);

    ParserCallGraph transitions("transitions");
    ComputeParserCG pcg(&transitions);
    pcg.setCalledBy(this);

    (void)parser->apply(pcg, getChildContext());
    ordered_set<const IR::ParserState *> toRun;  // worklist
    toRun.emplace(startState);

    while (!toRun.empty()) {
        auto state = *toRun.begin();
        toRun.erase(state);
        LOG3("Traversing " << dbp(state));

        // We need a new visitor to visit the state,
        // but we use the same data structures
        ProgramPoint pt(state);
        currentDefinitions = allDefinitions->getDefinitions(pt);
        ComputeWriteSet cws(this, pt, currentDefinitions, cached_locs);
        cws.setCalledBy(this);
        (void)state->apply(cws);

        ProgramPoint sp(state);
        auto after = getDefinitionsAfter(state);
        auto next = transitions.getCallees(state);
        for (auto n : *next) {
            ProgramPoint pt(n);
            auto defs = allDefinitions->getDefinitions(pt, true);
            auto newdefs = defs->joinDefinitions(after);
            if (!(*defs == *newdefs)) {
                // Only run once more if there are any changes
                setDefinitions(newdefs, n, true);
                toRun.emplace(n);
            }
        }
    }
    return false;
}

bool ComputeWriteSet::preorder(const IR::P4Control *control) {
    LOG3("CWS Visiting " << dbp(control));
    auto startPoint = ProgramPoint(control);
    enterScope(control->getApplyParameters(), &control->controlLocals, startPoint);
    exitDefinitions = new Definitions();
    returnedDefinitions = new Definitions();
    visitVirtualMethods(control->controlLocals);
    visit(control->body);
    auto returned = currentDefinitions->joinDefinitions(returnedDefinitions);
    auto exited = returned->joinDefinitions(exitDefinitions);
    return setDefinitions(exited, control->body, true);  // overwrite
}

bool ComputeWriteSet::preorder(const IR::IfStatement *statement) {
    LOG3("CWS Visiting " << dbp(statement));
    if (currentDefinitions->isUnreachable()) return setDefinitions(currentDefinitions);
    visit(statement->condition);
    auto cond = getWrites(statement->condition);
    // defs are the definitions after evaluating the condition
    auto defs = currentDefinitions->writes(getProgramPoint(), *cond);
    (void)setDefinitions(defs, statement->condition, false);
    visit(statement->ifTrue);
    auto result = currentDefinitions;
    currentDefinitions = defs;
    if (statement->ifFalse != nullptr) visit(statement->ifFalse);
    result = result->joinDefinitions(currentDefinitions);
    return setDefinitions(result);
}

bool ComputeWriteSet::preorder(const IR::ForStatement *statement) {
    LOG3("CWS Visiting " << dbp(statement));
    if (currentDefinitions->isUnreachable()) return setDefinitions(currentDefinitions);
    visit(statement->init, "init");

    auto saveBreak = breakDefinitions;
    auto saveContinue = continueDefinitions;
    breakDefinitions = new Definitions();
    continueDefinitions = new Definitions();
    Definitions *startDefs = nullptr;
    Definitions *exitDefs = nullptr;

    do {
        startDefs = currentDefinitions;
        visit(statement->condition, "condition");
        auto cond = getWrites(statement->condition);
        // exitDefs are the definitions after evaluating the condition
        exitDefs = currentDefinitions->writes(getProgramPoint(), *cond);
        (void)setDefinitions(exitDefs, statement->condition, true);
        visit(statement->body, "body");
        currentDefinitions = currentDefinitions->joinDefinitions(continueDefinitions);
        visit(statement->updates, "updates");
        currentDefinitions = currentDefinitions->joinDefinitions(startDefs);
    } while (!(*startDefs == *currentDefinitions));

    exitDefs = exitDefs->joinDefinitions(breakDefinitions);
    breakDefinitions = saveBreak;
    continueDefinitions = saveContinue;
    return setDefinitions(exitDefs);
}

bool ComputeWriteSet::preorder(const IR::ForInStatement *statement) {
    LOG3("CWS Visiting " << dbp(statement));
    if (currentDefinitions->isUnreachable()) return setDefinitions(currentDefinitions);
    visit(statement->collection, "collection");

    auto saveBreak = breakDefinitions;
    auto saveContinue = continueDefinitions;
    breakDefinitions = new Definitions();
    continueDefinitions = new Definitions();
    Definitions *startDefs = nullptr;
    Definitions *exitDefs = currentDefinitions;  // in case collection is empty;

    do {
        startDefs = currentDefinitions;
        lhs = true;
        visit(statement->ref, "ref");
        lhs = false;
        auto cond = getWrites(statement->ref);
        auto defs = currentDefinitions->writes(getProgramPoint(), *cond);
        (void)setDefinitions(defs, statement->ref, true);
        visit(statement->body, "body");
        currentDefinitions = currentDefinitions->joinDefinitions(continueDefinitions);
        currentDefinitions = currentDefinitions->joinDefinitions(startDefs);
    } while (!(*startDefs == *currentDefinitions));

    exitDefs = exitDefs->joinDefinitions(currentDefinitions);
    exitDefs = exitDefs->joinDefinitions(breakDefinitions);
    breakDefinitions = saveBreak;
    continueDefinitions = saveContinue;
    return setDefinitions(exitDefs);
}

bool ComputeWriteSet::preorder(const IR::BlockStatement *statement) {
    if (currentDefinitions->isUnreachable()) return setDefinitions(currentDefinitions);
    visit(statement->components, "components");
    return setDefinitions(currentDefinitions);
}

bool ComputeWriteSet::preorder(const IR::ReturnStatement *statement) {
    if (currentDefinitions->isUnreachable()) return setDefinitions(currentDefinitions);
    if (statement->expression != nullptr) visit(statement->expression);
    return handleJump("Return", returnedDefinitions);
}

bool ComputeWriteSet::preorder(const IR::ExitStatement *) {
    if (currentDefinitions->isUnreachable()) return setDefinitions(currentDefinitions);
    return handleJump("Exit", exitDefinitions);
}

bool ComputeWriteSet::preorder(const IR::BreakStatement *) {
    if (currentDefinitions->isUnreachable()) return setDefinitions(currentDefinitions);
    return handleJump("Break", breakDefinitions);
}

bool ComputeWriteSet::preorder(const IR::ContinueStatement *) {
    if (currentDefinitions->isUnreachable()) return setDefinitions(currentDefinitions);
    return handleJump("Continue", continueDefinitions);
}

bool ComputeWriteSet::handleJump(const char *tok, Definitions *&defs) {
    defs = defs->joinDefinitions(currentDefinitions);
    if (LOGGING(5))
        LOG5(tok << " definitions " << defs);
    else
        LOG3(tok << " with " << defs->size() << " definitions");
    auto after = currentDefinitions->cloneDefinitions();
    after->setUnreachable();
    return setDefinitions(after);
}

bool ComputeWriteSet::preorder(const IR::EmptyStatement *) {
    return setDefinitions(currentDefinitions);
}

bool ComputeWriteSet::preorder(const IR::BaseAssignmentStatement *statement) {
    LOG3("CWS Visiting " << dbp(statement) << " " << statement);
    if (currentDefinitions->isUnreachable()) return setDefinitions(currentDefinitions);
    lhs = true;
    visit(statement->left);
    lhs = false;
    visit(statement->right);
    const LocationSet *locs;
    auto l = getWrites(statement->left);
    auto r = getWrites(statement->right);
    locs = l->join(r);
    auto defs = currentDefinitions->writes(getProgramPoint(), *locs);
    return setDefinitions(defs);
}

bool ComputeWriteSet::preorder(const IR::SwitchStatement *statement) {
    LOG3("CWS Visiting " << dbp(statement));
    if (currentDefinitions->isUnreachable()) return setDefinitions(currentDefinitions);
    visit(statement->expression);
    auto locs = getWrites(statement->expression);
    auto defs = currentDefinitions->writes(getProgramPoint(statement->expression), *locs);
    (void)setDefinitions(defs, statement->expression, false);
    auto save = currentDefinitions;
    auto result = new Definitions();
    bool seenDefault = false;
    for (auto s : statement->cases) {
        currentDefinitions = save;
        if (s->label->is<IR::DefaultExpression>()) seenDefault = true;
        visit(s->statement);
        result = result->joinDefinitions(currentDefinitions);
    }
    auto table = TableApplySolver::isActionRun(statement->expression, refMap, typeMap);
    if (table) {
        auto al = table->getActionList();
        bool allCases = statement->cases.size() == al->size();
        if (!seenDefault && !allCases)
            // no case may have been executed
            result = result->joinDefinitions(save);
    } else {
        // TODO: in some cases we can check for exhaustive matches,
        // but this is conservative.
        result = result->joinDefinitions(save);
    }
    return setDefinitions(result);
}

bool ComputeWriteSet::preorder(const IR::P4Action *action) {
    LOG3("CWS Visiting " << dbp(action));
    auto saveReturned = returnedDefinitions;
    returnedDefinitions = new Definitions();

    IR::IndexedVector<IR::Declaration> decls;
    // We assume that there are no declarations in inner scopes
    // inside the action body.
    for (auto s : action->body->components) {
        if (s->is<IR::Declaration>()) decls.push_back(s->to<IR::Declaration>());
    }
    ProgramPoint pt(callingContext, action);
    enterScope(action->parameters, &decls, pt, false);
    visit(action->body);
    currentDefinitions = currentDefinitions->joinDefinitions(returnedDefinitions);
    setDefinitions(currentDefinitions, action->body, true);  // overwrite
    exitScope(action->parameters, &decls, pt);
    returnedDefinitions = saveReturned;
    return false;
}

namespace {
class GetDeclarations : public Inspector {
    IR::IndexedVector<IR::Declaration> declarations;
    bool preorder(const IR::Declaration_Variable *declaration) override {
        declarations.push_back(declaration);
        return true;
    }
    bool preorder(const IR::Declaration_Instance *declaration) override {
        declarations.push_back(declaration);
        return true;
    }

 public:
    GetDeclarations() { setName("GetDeclarations"); }
    static IR::IndexedVector<IR::Declaration> get(const IR::Node *node, const Visitor *calledBy) {
        GetDeclarations gd;
        gd.setCalledBy(calledBy);
        (void)node->apply(gd);
        return gd.declarations;
    }
};
}  // namespace

bool ComputeWriteSet::preorder(const IR::Function *function) {
    if (virtualMethod) {
        LOG3("Virtual method");
        // We may not know where all virtual methods get called from; when
        // this flag is true we are visiting the method without any context,
        // as if it is a global function.
        callingContext = ProgramPoint::beforeStart;
    }
    LOG3("CWS Visiting " << dbp(function) << " called from " << callingContext);
    auto point = ProgramPoint(callingContext, function);
    auto locals = GetDeclarations::get(function->body, this);
    auto saveReturned = returnedDefinitions;
    enterScope(function->type->parameters, &locals, point, false);

    returnedDefinitions = new Definitions();
    visit(function->body);
    currentDefinitions = currentDefinitions->joinDefinitions(returnedDefinitions);
    if (LOGGING(5))
        LOG5("CWS @" << point.after() << "=" << currentDefinitions);
    else
        LOG3("CWS @" << point.after() << " with " << currentDefinitions->size() << " defs");
    allDefinitions->setDefinitionsAt(point.after(), currentDefinitions, false);
    exitScope(function->type->parameters, &locals, point);

    returnedDefinitions = saveReturned;
    LOG3("Done " << dbp(function));
    return false;
}

bool ComputeWriteSet::preorder(const IR::P4Table *table) {
    LOG3("CWS Visiting " << dbp(table));
    ProgramPoint pt(callingContext, table);
    enterScope(nullptr, nullptr, pt, false);

    // non-deterministic call of one of the actions in the table
    auto after = new Definitions();
    auto beforeTable = currentDefinitions;
    auto actions = table->getActionList();
    for (auto ale : actions->actionList) {
        BUG_CHECK(ale->expression->is<IR::MethodCallExpression>(),
                  "%1%: unexpected entry in action list", ale);
        currentDefinitions = beforeTable;
        visit(ale->expression);
        after = after->joinDefinitions(currentDefinitions);
    }
    exitScope(nullptr, nullptr, pt);
    currentDefinitions = after;
    return false;
}

bool ComputeWriteSet::preorder(const IR::MethodCallStatement *statement) {
    if (currentDefinitions->isUnreachable()) return setDefinitions(currentDefinitions);
    lhs = false;
    visit(statement->methodCall);
    auto locs = getWrites(statement->methodCall);
    auto defs = currentDefinitions->writes(getProgramPoint(), *locs);
    return setDefinitions(defs, statement, true);  // overwrite
}

}  // namespace P4

namespace P4 {

// functions for calling from gdb
void dump(const P4::StorageLocation *s) { std::cout << *s << Log::endl; }
void dump(const P4::StorageMap *s) { std::cout << *s << Log::endl; }
void dump(const P4::LocationSet *s) { std::cout << *s << Log::endl; }
void dump(const P4::ProgramPoint *p) { std::cout << *p << Log::endl; }
void dump(const P4::ProgramPoint &p) { std::cout << p << Log::endl; }
void dump(const P4::ProgramPoints *p) { std::cout << *p << Log::endl; }
void dump(const P4::ProgramPoints &p) { std::cout << p << Log::endl; }
void dump(const P4::Definitions *d) { std::cout << *d << Log::endl; }
void dump(const P4::AllDefinitions *d) { std::cout << *d << Log::endl; }

}  // namespace P4
