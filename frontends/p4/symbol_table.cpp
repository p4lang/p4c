// SPDX-FileCopyrightText: 2013 Barefoot Networks, Inc.
// Copyright 2013-present Barefoot Networks, Inc.
//
// SPDX-License-Identifier: Apache-2.0

#include "symbol_table.h"

#include <sstream>

#include "frontends/parsers/parserDriver.h"
#include "lib/cstring.h"
#include "lib/error.h"
#include "lib/exceptions.h"
#include "lib/log.h"

namespace P4::Util {

using namespace P4::literals;

class NamedSymbol : public ICastable {
 protected:
    Util::SourceInfo sourceInfo;
    Namespace *parent;
    cstring name;

 public:
    NamedSymbol(cstring name, Util::SourceInfo si) : sourceInfo(si), parent(nullptr), name(name) {}
    virtual ~NamedSymbol() {}

    void setParent(Namespace *ns) {
        BUG_CHECK(parent == nullptr, "Parent already set");
        parent = ns;
    }

    Namespace *getParent() const { return parent; }
    SourceInfo getSourceInfo() const { return sourceInfo; }
    cstring getName() const { return name; }
    virtual cstring toString() const { return getName(); }
    virtual void dump(std::stringstream &into, unsigned indent) const {
        std::string s(indent, ' ');
        into << s << toString() << std::endl;
    }
    virtual bool sameType(const NamedSymbol *other) const {
        return typeid(*this) == typeid(*other);
    }
    virtual const Namespace *symNamespace() const;

    bool template_args = false;  // does the symbol expect template args

    DECLARE_TYPEINFO(NamedSymbol);
};

class Namespace : public NamedSymbol {
 protected:
    std::unordered_map<cstring, NamedSymbol *> contents;
    bool allowDuplicates;

 public:
    Namespace(cstring name, Util::SourceInfo si, bool allowDuplicates)
        : NamedSymbol(name, si), allowDuplicates(allowDuplicates) {}
    void declare(NamedSymbol *symbol) {
        cstring symname = symbol->getName();
        if (symname.isNullOrEmpty()) return;

        auto it = contents.find(symname);
        if (it != contents.end()) {
            // Check that both declarations have the same type
            if (!it->second->sameType(symbol)) {
                ::P4::error(ErrorType::ERR_DUPLICATE,
                            "Re-declaration of %1%%2% with different type: %3%", symbol->getName(),
                            symbol->getSourceInfo(), it->second->getSourceInfo());
                return;
            }

            if (!allowDuplicates) {
                ::P4::error(ErrorType::ERR_DUPLICATE,
                            "Duplicate declaration of %1%%2%; previous at %3%", symbol->getName(),
                            symbol->getSourceInfo(), it->second->getSourceInfo());
                return;
            }
        }
        contents.emplace(symbol->getName(), symbol);
    }
    NamedSymbol *lookup(cstring name) const {
        auto it = contents.find(name);
        if (it == contents.end()) return nullptr;
        return it->second;
    }
    cstring toString() const override { return "Namespace "_cs + getName(); }
    void dump(std::stringstream &into, unsigned indent) const override {
        std::string s(indent, ' ');
        into << s;
        into << toString() << "{" << std::endl;
        for (auto it : contents) it.second->dump(into, indent + 1);
        into << s;
        into << "}" << std::endl;
    }
    void clear() { contents.clear(); }
    static const Namespace empty;

    DECLARE_TYPEINFO(Namespace, NamedSymbol);
};

const Namespace Namespace::empty("<empty>"_cs, Util::SourceInfo(), false);
const Namespace *NamedSymbol::symNamespace() const { return &Namespace::empty; }

class Object : public NamedSymbol {
    const Namespace *typeNamespace = &Namespace::empty;

 public:
    Object(cstring name, Util::SourceInfo si) : NamedSymbol(name, si) {}
    cstring toString() const override { return "Object "_cs + getName(); }
    const Namespace *symNamespace() const override { return typeNamespace; }
    void setNamespace(const Namespace *ns) { typeNamespace = ns; }

    DECLARE_TYPEINFO(Object, NamedSymbol);
};

class SimpleType : public NamedSymbol {
 public:
    SimpleType(cstring name, Util::SourceInfo si) : NamedSymbol(name, si) {}
    cstring toString() const override { return "SimpleType "_cs + getName(); }

    DECLARE_TYPEINFO(SimpleType, NamedSymbol);
};

// A Type that is also a namespace (e.g., a parser)
class ContainerType : public Namespace {
 public:
    ContainerType(cstring name, Util::SourceInfo si, bool allowDuplicates)
        : Namespace(name, si, allowDuplicates) {}
    cstring toString() const override { return "ContainerType "_cs + getName(); }

    DECLARE_TYPEINFO(ContainerType, Namespace);
};

/////////////////////////////////////////////////

ProgramStructure::ProgramStructure()
    : debug(false), debugStream(nullptr), rootNamespace(nullptr), currentNamespace(nullptr) {
    rootNamespace = new Namespace(cstring::empty, Util::SourceInfo(), true);
    currentNamespace = rootNamespace;
    // We use stderr because we want debugging output
    // to be the same as the bison debugging output.
    debugStream = stderr;
}

void ProgramStructure::push(Namespace *ns) {
    CHECK_NULL(ns);
    if (debug) fprintf(debugStream, "ProgramStructure: pushing %s\n", ns->toString().c_str());
    LOG4("ProgramStructure: pushing " << ns->toString());
    BUG_CHECK(currentNamespace != nullptr, "Null currentNamespace");
    currentNamespace->declare(ns);
    ns->setParent(currentNamespace);
    currentNamespace = ns;
}

void ProgramStructure::pushNamespace(SourceInfo si, bool allowDuplicates) {
    // Today we don't have named namespaces
    auto ns = new Util::Namespace(cstring::empty, si, allowDuplicates);
    push(ns);
}

void ProgramStructure::pushContainerType(IR::ID id, bool allowDuplicates) {
    auto ct = new Util::ContainerType(id.name, id.srcInfo, allowDuplicates);
    push(ct);
}

void ProgramStructure::pop(P4::P4ParserDriver &driver, P4Parser::symbol_type &lookahead) {
    Namespace *parent = currentNamespace->getParent();
    BUG_CHECK(parent != nullptr, "Popping root namespace");
    if (debug)
        fprintf(debugStream, "ProgramStructure: popping %s\n",
                currentNamespace->toString().c_str());
    LOG4("ProgramStructure: popping " << currentNamespace->toString());
    currentNamespace = parent;

    // if the lookahead symbol was looked up in the scope just ended, it may have been
    // classified based on a definition in that scope, which might be shadowing a definition
    // in an enclosing scope that should be used for further parsing.  So re-lookup and
    // reclassify if it has changed
    if (lookahead.kind() == P4Parser::symbol_kind::S_IDENTIFIER) {
        auto name = lookahead.value.as<cstring>();
        auto kind = lookupIdentifier(name);
        if (kind == SymbolKind::Type || kind == SymbolKind::TemplateType) {
            auto token = P4Parser::make_TYPE_IDENTIFIER(name, lookahead.location);
            lookahead.clear();
            lookahead.move(token);
            driver.template_args = kind == SymbolKind::TemplateType;
        } else {
            driver.template_args = kind == SymbolKind::TemplateIdentifier;
        }
    } else if (lookahead.kind() == P4Parser::symbol_kind::S_TYPE_IDENTIFIER) {
        auto name = lookahead.value.as<cstring>();
        auto kind = lookupIdentifier(name);
        if (kind == SymbolKind::Identifier || kind == SymbolKind::TemplateIdentifier) {
            auto token = P4Parser::make_IDENTIFIER(name, lookahead.location);
            lookahead.clear();
            lookahead.move(token);
            driver.template_args = kind == SymbolKind::TemplateIdentifier;
        } else {
            driver.template_args = kind == SymbolKind::TemplateType;
        }
    }
}

void ProgramStructure::declareType(IR::ID id) {
    if (debug) fprintf(debugStream, "ProgramStructure: adding type %s\n", id.name.c_str());

    LOG3("ProgramStructure: adding type " << id);
    auto st = new SimpleType(id.name, id.srcInfo);
    currentNamespace->declare(st);
}

void ProgramStructure::declareObject(IR::ID id, cstring type) {
    if (debug) fprintf(debugStream, "ProgramStructure: adding object %s\n", id.name.c_str());

    LOG3("ProgramStructure: adding object " << id << " with type " << type);
    auto type_sym = lookup(type);
    auto o = new Object(id.name, id.srcInfo);
    if (type_sym)
        if (auto tns = type_sym->to<Namespace>()) o->setNamespace(tns);
    currentNamespace->declare(o);
}

void ProgramStructure::markAsTemplate(IR::ID id) {
    LOG3("ProgramStructure: " << id << " has template args");
    lookup(id)->template_args = true;
}

void ProgramStructure::startAbsolutePath() { identifierContext.lookupContext = rootNamespace; }

void ProgramStructure::relativePathFromLastSymbol() {
    if (identifierContext.previousSymbol) {
        identifierContext.lookupContext = identifierContext.previousSymbol->symNamespace();
    } else {
        identifierContext.lookupContext = &Namespace::empty;
    }
}

void ProgramStructure::clearPath() {
    identifierContext.previousSymbol = nullptr;
    identifierContext.lookupContext = nullptr;
}

NamedSymbol *ProgramStructure::lookup(cstring identifier) {
    const Namespace *parent = identifierContext.lookupContext;
    NamedSymbol *rv = nullptr;
    if (parent == nullptr) {
        // We don't have a parent, try lookup up the stack
        parent = currentNamespace;
        while (parent != nullptr) {
            NamedSymbol *symbol = parent->lookup(identifier);
            if (symbol != nullptr) {
                rv = symbol;
                break;
            }
            parent = parent->getParent();
        }
    } else {
        rv = parent->lookup(identifier);
    }
    identifierContext.previousSymbol = rv;
    identifierContext.lookupContext = nullptr;
    return rv;
}

ProgramStructure::SymbolKind ProgramStructure::lookupIdentifier(cstring identifier) {
    NamedSymbol *ns = lookup(identifier);
    if (ns == nullptr || ns->is<Object>()) {
        LOG2("Identifier " << identifier);
        if (ns && ns->template_args) return ProgramStructure::SymbolKind::TemplateIdentifier;
        return ProgramStructure::SymbolKind::Identifier;
    }
    if (ns->is<SimpleType>() || ns->is<ContainerType>()) {
        if (ns && ns->template_args) return ProgramStructure::SymbolKind::TemplateType;
        return ProgramStructure::SymbolKind::Type;
        LOG2("Type " << identifier);
    }
    BUG("Should be unreachable");
}

void ProgramStructure::declareTypes(const IR::IndexedVector<IR::Type_Var> &typeVars) {
    for (auto tv : typeVars) declareType(tv->name);
}

void ProgramStructure::declareParameters(const IR::IndexedVector<IR::Parameter> &params) {
    for (auto param : params) declareObject(param->name, param->type->toString());
}

void ProgramStructure::endParse() {
    BUG_CHECK(currentNamespace == rootNamespace,
              "Namespace stack is not empty at the end of parsing");
}

cstring ProgramStructure::toString() const {
    std::stringstream res;
    rootNamespace->dump(res, 0);
    return cstring(res.str());
}

void ProgramStructure::clear() {
    rootNamespace->clear();
    currentNamespace = rootNamespace;
    debugStream = stderr;
}
}  // namespace P4::Util
